// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "obs/style-filter.hpp"

#include "obs/effects.hpp"
#include "obs/scene-items.hpp"

#include <graphics/matrix4.h>
#include <obs-module.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>

namespace simpletools::stylefilter {

namespace {

using style::Padding;
using style::Params;

// Settings keys. The ones that start with "placed_" are not shown: the room the source's scene
// items were last placed for, saved so a loaded collection does not move them again.
constexpr const char *kPlaced[4] = {"placed_left", "placed_top", "placed_right", "placed_bottom"};

const char *text(const char *key)
{
	return obs_module_text(key);
}

struct Filter {
	obs_source_t *self = nullptr;

	std::mutex lock;
	Params params;  // From the settings.
	Padding wanted; // The room the settings ask for.
	Padding active; // The room get_width adds: changed only on the UI thread, with the items.
	Padding placed; // The room the scene items are placed for.
	std::atomic<bool> adjusting{false};

	// Graphics thread only.
	gs_texrender_t *input = nullptr;
	gs_texrender_t *masked = nullptr;
	gs_texrender_t *output = nullptr;
	gs_texrender_t *field[2] = {nullptr, nullptr};
	gs_texrender_t *inner[2] = {nullptr, nullptr};
	gs_texrender_t *blurSmall = nullptr;
	gs_texrender_t *blurAcross = nullptr;
	gs_texrender_t *blurDown = nullptr;
};

constexpr int kMaxBlurTaps = 32; // As in blur.effect.

Params readParams(obs_data_t *s)
{
	Params p;
	if (obs_data_get_bool(s, "corners_linked")) {
		const float r = (float)obs_data_get_int(s, "corner_radius");
		std::fill(std::begin(p.radius), std::end(p.radius), r);
	} else {
		p.radius[0] = (float)obs_data_get_int(s, "corner_top_left");
		p.radius[1] = (float)obs_data_get_int(s, "corner_top_right");
		p.radius[2] = (float)obs_data_get_int(s, "corner_bottom_right");
		p.radius[3] = (float)obs_data_get_int(s, "corner_bottom_left");
	}
	p.stroke = obs_data_get_bool(s, "stroke");
	p.strokeColor = (unsigned int)obs_data_get_int(s, "stroke_color");
	p.strokeWidth = (float)obs_data_get_int(s, "stroke_width");
	p.strokePosition = (style::StrokePosition)std::clamp((int)obs_data_get_int(s, "stroke_position"), 0, 2);
	p.shadow = obs_data_get_bool(s, "shadow");
	p.shadowColor = (unsigned int)obs_data_get_int(s, "shadow_color");
	p.shadowDistance = (float)obs_data_get_int(s, "shadow_distance");
	p.shadowAngle = (float)obs_data_get_int(s, "shadow_angle");
	p.shadowSoftness = (float)obs_data_get_int(s, "shadow_softness");
	p.shadowSpread = (float)obs_data_get_int(s, "shadow_spread");
	p.glow = obs_data_get_bool(s, "glow");
	p.glowColor = (unsigned int)obs_data_get_int(s, "glow_color");
	p.glowRadius = (float)obs_data_get_int(s, "glow_radius");
	p.glowIntensity = (float)obs_data_get_int(s, "glow_intensity") / 100.0f;
	p.innerGlow = obs_data_get_bool(s, "inner_glow");
	p.innerGlowColor = (unsigned int)obs_data_get_int(s, "inner_glow_color");
	p.innerGlowRadius = (float)obs_data_get_int(s, "inner_glow_radius");
	p.innerGlowIntensity = (float)obs_data_get_int(s, "inner_glow_intensity") / 100.0f;
	p.blur = obs_data_get_bool(s, "blur");
	p.blurRadius = (float)obs_data_get_double(s, "blur_radius");
	p.expand = obs_data_get_bool(s, "expand");
	return p;
}

Padding readPlaced(obs_data_t *s)
{
	return {(int)obs_data_get_int(s, kPlaced[0]), (int)obs_data_get_int(s, kPlaced[1]),
		(int)obs_data_get_int(s, kPlaced[2]), (int)obs_data_get_int(s, kPlaced[3])};
}

void writePlaced(obs_source_t *self, const Padding &placed)
{
	obs_data_t *s = obs_source_get_settings(self);
	obs_data_set_int(s, kPlaced[0], placed.left);
	obs_data_set_int(s, kPlaced[1], placed.top);
	obs_data_set_int(s, kPlaced[2], placed.right);
	obs_data_set_int(s, kPlaced[3], placed.bottom);
	obs_data_release(s);
}

// ---- Keeping the content in place -------------------------------------------------------------
//
// The room the filter adds makes the source bigger, and OBS would draw its content further right
// and lower. The items are moved back, on OBS's UI thread, by the change of room: `placed` is what
// they are placed for. When the filter is off OBS skips it, and its room with it.

// The source's size with the room the items are placed for. `inEffect` is the room the filter adds
// to the size right now.
void placedSize(obs_source_t *parent, const Padding &inEffect, const Padding &placed, uint32_t &width,
		uint32_t &height)
{
	const long long w = (long long)obs_source_get_width(parent) - inEffect.left - inEffect.right + placed.left +
			    placed.right;
	const long long h = (long long)obs_source_get_height(parent) - inEffect.top - inEffect.bottom + placed.top +
			    placed.bottom;
	width = (uint32_t)std::max<long long>(1, w);
	height = (uint32_t)std::max<long long>(1, h);
}

void adjust(void *param)
{
	auto *weak = static_cast<obs_weak_source_t *>(param);
	obs_source_t *self = obs_weak_source_get_source(weak);
	obs_weak_source_release(weak);
	if (!self)
		return;
	auto *f = static_cast<Filter *>(obs_obj_get_data(self));
	obs_source_t *parent = obs_filter_get_parent(self);
	if (f && parent) {
		const bool enabled = obs_source_enabled(self);
		Padding wanted, active, placed;
		{
			std::lock_guard<std::mutex> guard(f->lock);
			wanted = f->wanted;
			active = f->active;
			placed = f->placed;
		}
		const Padding goal = enabled ? wanted : Padding{};
		if (goal != placed) {
			uint32_t width, height;
			placedSize(parent, enabled ? active : Padding{}, placed, width, height);
			sceneitems::keepContentInPlace(parent, width, height, placed, goal);
			writePlaced(self, goal);
		}
		std::lock_guard<std::mutex> guard(f->lock);
		f->active = wanted;
		f->placed = goal;
	}
	if (f)
		f->adjusting = false;
	obs_source_release(self);
}

void requestAdjust(Filter *f)
{
	if (f->adjusting.exchange(true))
		return;
	obs_queue_task(OBS_TASK_UI, adjust, obs_source_get_weak_source(f->self), false);
}

// ---- OBS callbacks ----------------------------------------------------------------------------

const char *getName(void *)
{
	return text("Style.Name");
}

void update(void *data, obs_data_t *settings)
{
	auto *f = static_cast<Filter *>(data);
	const Params params = readParams(settings);
	std::lock_guard<std::mutex> guard(f->lock);
	f->params = params;
	f->wanted = style::padding(params);
}

void *create(obs_data_t *settings, obs_source_t *self)
{
	auto *f = new Filter;
	f->self = self;
	update(f, settings);
	f->placed = readPlaced(settings);
	// Until the items are placed again, the room is what they were placed for: a loaded collection
	// draws as it was saved.
	f->active = f->placed.isZero() ? f->wanted : f->placed;
	return f;
}

void destroy(void *data)
{
	auto *f = static_cast<Filter *>(data);
	obs_enter_graphics();
	for (gs_texrender_t *t : {f->input, f->masked, f->output, f->field[0], f->field[1], f->inner[0], f->inner[1],
				   f->blurSmall, f->blurAcross, f->blurDown})
		gs_texrender_destroy(t);
	obs_leave_graphics();
	delete f;
}

void filterRemove(void *data, obs_source_t *parent)
{
	auto *f = static_cast<Filter *>(data);
	// Also called while a source is destroyed, when no scene item shows it any more, maybe on
	// another thread: there is nothing to move then.
	if (!parent || !obs_in_task_thread(OBS_TASK_UI))
		return;
	Padding placed;
	{
		std::lock_guard<std::mutex> guard(f->lock);
		placed = f->placed;
		f->placed = {};
	}
	if (placed.isZero())
		return;
	// The filter has left the chain: the size no longer has its room.
	uint32_t width, height;
	placedSize(parent, Padding{}, placed, width, height);
	sceneitems::keepContentInPlace(parent, width, height, placed, Padding{});
}

void tick(void *data, float)
{
	auto *f = static_cast<Filter *>(data);
	if (f->adjusting || !obs_filter_get_parent(f->self))
		return;
	const bool enabled = obs_source_enabled(f->self);
	std::lock_guard<std::mutex> guard(f->lock);
	const Padding goal = enabled ? f->wanted : Padding{};
	if (goal != f->placed || f->wanted != f->active)
		requestAdjust(f);
}

uint32_t getWidth(void *data)
{
	auto *f = static_cast<Filter *>(data);
	obs_source_t *target = obs_filter_get_target(f->self);
	const uint32_t base = target ? obs_source_get_base_width(target) : 0;
	if (!base)
		return 0;
	std::lock_guard<std::mutex> guard(f->lock);
	return base + (uint32_t)(f->active.left + f->active.right);
}

uint32_t getHeight(void *data)
{
	auto *f = static_cast<Filter *>(data);
	obs_source_t *target = obs_filter_get_target(f->self);
	const uint32_t base = target ? obs_source_get_base_height(target) : 0;
	if (!base)
		return 0;
	std::lock_guard<std::mutex> guard(f->lock);
	return base + (uint32_t)(f->active.top + f->active.bottom);
}

// ---- Drawing ----------------------------------------------------------------------------------

gs_texrender_t *ensure(gs_texrender_t *&t, gs_color_format format)
{
	if (!t)
		t = gs_texrender_create(format, GS_ZS_NONE);
	return t;
}

void setVec2(gs_effect_t *effect, const char *name, float x, float y)
{
	vec2 v;
	vec2_set(&v, x, y);
	gs_effect_set_vec2(gs_effect_get_param_by_name(effect, name), &v);
}

void setFloat(gs_effect_t *effect, const char *name, float value)
{
	gs_effect_set_float(gs_effect_get_param_by_name(effect, name), value);
}

void setColor(gs_effect_t *effect, const char *name, unsigned int color)
{
	vec4 v;
	vec4_from_rgba(&v, color);
	gs_effect_set_vec4(gs_effect_get_param_by_name(effect, name), &v);
}

void setTexture(gs_effect_t *effect, const char *name, gs_texture_t *texture)
{
	gs_effect_set_texture(gs_effect_get_param_by_name(effect, name), texture);
}

// One pass of the style effect into `target`, the whole frame, with no blending.
template<typename Setup> gs_texture_t *pass(gs_texrender_t *target, gs_effect_t *effect, const char *technique,
					    uint32_t width, uint32_t height, Setup setup)
{
	gs_texrender_reset(target);
	if (!gs_texrender_begin(target, width, height))
		return nullptr;
	vec4 clear;
	vec4_zero(&clear);
	gs_clear(GS_CLEAR_COLOR, &clear, 0.0f, 0);
	gs_ortho(0.0f, (float)width, 0.0f, (float)height, -100.0f, 100.0f);
	gs_blend_state_push();
	gs_blend_function(GS_BLEND_ONE, GS_BLEND_ZERO);
	setVec2(effect, "frame_size", (float)width, (float)height);
	setup();
	while (gs_effect_loop(effect, technique))
		gs_draw_sprite(nullptr, 0, width, height);
	gs_blend_state_pop();
	gs_texrender_end(target);
	return gs_texrender_get_texture(target);
}

// The source under the filter, premultiplied, as obs_source_process_filter_begin draws it.
gs_texture_t *capture(Filter *f, obs_source_t *target, obs_source_t *parent, uint32_t width, uint32_t height)
{
	ensure(f->input, GS_RGBA);
	gs_texrender_reset(f->input);
	if (!gs_texrender_begin_with_color_space(f->input, width, height, GS_CS_SRGB))
		return nullptr;
	gs_blend_state_push();
	gs_blend_function_separate(GS_BLEND_SRCALPHA, GS_BLEND_INVSRCALPHA, GS_BLEND_ONE, GS_BLEND_INVSRCALPHA);
	vec4 clear;
	vec4_zero(&clear);
	gs_clear(GS_CLEAR_COLOR, &clear, 0.0f, 0);
	gs_ortho(0.0f, (float)width, 0.0f, (float)height, -100.0f, 100.0f);
	const uint32_t flags = obs_source_get_output_flags(parent);
	const bool customDraw = (flags & OBS_SOURCE_CUSTOM_DRAW) != 0;
	const bool async = (flags & OBS_SOURCE_ASYNC) != 0;
	if (target == parent && !customDraw && !async)
		obs_source_default_render(target);
	else
		obs_source_video_render(target);
	gs_blend_state_pop();
	gs_texrender_end(f->input);
	return gs_texrender_get_texture(f->input);
}

// Nearest marks by jump flooding, good up to `reach` pixels. Returns the final texture.
gs_texture_t *distances(gs_texrender_t *(&pair)[2], gs_effect_t *effect, gs_texture_t *shape, bool inside,
			float reach, uint32_t width, uint32_t height)
{
	ensure(pair[0], GS_RG32F);
	ensure(pair[1], GS_RG32F);
	gs_texture_t *current = pass(pair[0], effect, "Seed", width, height, [&] {
		setTexture(effect, "image", shape);
		setFloat(effect, "seed_inside", inside ? 1.0f : 0.0f);
	});
	int which = 0;
	int step = 1;
	while (step * 2 <= (int)std::ceil(reach) + 1)
		step *= 2;
	// Halving jumps, then one more of a pixel to correct the few that went wrong (JFA+1).
	for (int jump = step;; jump /= 2) {
		const int jumpNow = std::max(jump, 1);
		which = 1 - which;
		gs_texture_t *in = current;
		current = pass(pair[which], effect, "Jump", width, height, [&] {
			setTexture(effect, "image", in);
			setFloat(effect, "jump", (float)jumpNow);
		});
		if (!current || jump == 0)
			break;
	}
	return current;
}

// ---- Blur ---------------------------------------------------------------------------------------

// Draws a texture stretched over the whole target with OBS's default effect (linear sampling).
void stretch(gs_texture_t *texture, uint32_t width, uint32_t height)
{
	gs_effect_t *effect = obs_get_base_effect(OBS_EFFECT_DEFAULT);
	gs_effect_set_texture(gs_effect_get_param_by_name(effect, "image"), texture);
	while (gs_effect_loop(effect, "Draw"))
		gs_draw_sprite(texture, 0, width, height);
}

bool beginTarget(gs_texrender_t *t, uint32_t width, uint32_t height)
{
	gs_texrender_reset(t);
	if (!gs_texrender_begin(t, width, height))
		return false;
	vec4 clear;
	vec4_zero(&clear);
	gs_clear(GS_CLEAR_COLOR, &clear, 0.0f, 0);
	gs_ortho(0.0f, (float)width, 0.0f, (float)height, -100.0f, 100.0f);
	return true;
}

gs_texture_t *blurPass(gs_texrender_t *t, gs_effect_t *effect, gs_texture_t *in, uint32_t width, uint32_t height,
		       bool horizontal, float radius)
{
	if (!beginTarget(t, width, height))
		return nullptr;
	const int taps = std::clamp((int)std::ceil(radius), 1, kMaxBlurTaps);
	setTexture(effect, "image", in);
	setVec2(effect, "texel", horizontal ? 1.0f / (float)width : 0.0f, horizontal ? 0.0f : 1.0f / (float)height);
	setFloat(effect, "taps", (float)taps);
	setFloat(effect, "spacing", radius / (float)taps);
	// The radius covers about three standard deviations: the tails left out are under 1 %.
	setFloat(effect, "sigma", std::max(radius / 3.0f, 0.5f));
	while (gs_effect_loop(effect, "Draw"))
		gs_draw_sprite(in, 0, width, height);
	gs_texrender_end(t);
	return gs_texrender_get_texture(t);
}

// The source blurred, at its own size or smaller: Mask reads it back smoothly. Past 8 pixels the
// blur is made at half size or smaller, which costs the GPU less and looks the same.
gs_texture_t *blurred(Filter *f, gs_texture_t *input, uint32_t width, uint32_t height, float radius)
{
	gs_effect_t *effect = effects::blur();
	if (!effect)
		return input;
	gs_blend_state_push();
	gs_blend_function(GS_BLEND_ONE, GS_BLEND_ZERO);
	uint32_t divide = 1;
	while (radius / (float)divide > 8.0f && divide < 8)
		divide *= 2;
	const uint32_t sw = std::max(1u, width / divide);
	const uint32_t sh = std::max(1u, height / divide);
	gs_texture_t *texture = input;
	if (divide > 1 && beginTarget(ensure(f->blurSmall, GS_RGBA), sw, sh)) {
		stretch(input, sw, sh);
		gs_texrender_end(f->blurSmall);
		texture = gs_texrender_get_texture(f->blurSmall);
	}
	const float scaled = radius / (float)divide;
	if (texture)
		texture = blurPass(ensure(f->blurAcross, GS_RGBA), effect, texture, sw, sh, true, scaled);
	if (texture)
		texture = blurPass(ensure(f->blurDown, GS_RGBA), effect, texture, sw, sh, false, scaled);
	gs_blend_state_pop();
	return texture ? texture : input;
}

void drawResult(gs_texture_t *texture, uint32_t width, uint32_t height)
{
	// As obs_source_process_filter_end draws a filter's texture.
	const bool previousLinear = gs_set_linear_srgb(true);
	gs_effect_t *effect = obs_get_base_effect(OBS_EFFECT_DEFAULT);
	gs_eparam_t *image = gs_effect_get_param_by_name(effect, "image");
	const bool linear = gs_get_linear_srgb();
	const bool previous = gs_framebuffer_srgb_enabled();
	gs_enable_framebuffer_srgb(linear);
	if (linear)
		gs_effect_set_texture_srgb(image, texture);
	else
		gs_effect_set_texture(image, texture);
	while (gs_effect_loop(effect, "Draw"))
		gs_draw_sprite(texture, 0, width, height);
	gs_enable_framebuffer_srgb(previous);
	gs_set_linear_srgb(previousLinear);
}

// A crop side to the nearest pixel. OBS's crops are whole pixels; a transition that flies an
// element from one crop to another (FlyingLayers) goes through the ones in between.
bool whole(double v, double &out)
{
	out = std::max(0.0, std::round(v));
	return v > -0.01;
}

// The crop of the scene item this draw is for, read from where OBS draws: a cropped item draws
// its source into a texture as big as what is left, scaled up and moved back by the crop
// (obs-scene.c, render_item). Every other draw (a scene in Program, the Multiview, a projector,
// the filter's own preview, an item without crop) gives zero. The filter must come last in the
// source's chain: a filter after it draws it into its own texture, without the item's crop.
// A transition that draws a cropped layer itself gets the same by drawing it the same way.
Padding drawCrop(uint32_t width, uint32_t height)
{
	gs_rect viewport;
	gs_get_viewport(&viewport);
	matrix4 m;
	gs_matrix_get(&m);
	if (viewport.cx <= 0 || viewport.cy <= 0 || (uint32_t)viewport.cx > width || (uint32_t)viewport.cy > height)
		return {};
	if (std::fabs(m.x.y) > 1e-6f || std::fabs(m.y.x) > 1e-6f || m.x.x <= 0.0f || m.y.y <= 0.0f)
		return {};
	const double sx = (double)width / viewport.cx;
	const double sy = (double)height / viewport.cy;
	if (std::fabs(m.x.x - sx) > 1e-4 * sx || std::fabs(m.y.y - sy) > 1e-4 * sy)
		return {};
	double left, top, right, bottom;
	if (!whole(-m.t.x / m.x.x, left) || !whole(-m.t.y / m.y.y, top))
		return {};
	if (!whole((double)width - viewport.cx - left, right) || !whole((double)height - viewport.cy - top, bottom))
		return {};
	return {(int)left, (int)top, (int)right, (int)bottom};
}

void render(void *data, gs_effect_t *)
{
	auto *f = static_cast<Filter *>(data);
	obs_source_t *target = obs_filter_get_target(f->self);
	obs_source_t *parent = obs_filter_get_parent(f->self);
	if (!target || !parent) {
		obs_source_skip_video_filter(f->self);
		return;
	}
	Params p;
	Padding room;
	{
		std::lock_guard<std::mutex> guard(f->lock);
		p = f->params;
		room = f->active;
	}
	const uint32_t cw = obs_source_get_base_width(target);
	const uint32_t ch = obs_source_get_base_height(target);
	gs_effect_t *effect = effects::style();
	if (!cw || !ch || !effect || (style::isIdentity(p) && room.isZero())) {
		obs_source_skip_video_filter(f->self);
		return;
	}
	const uint32_t width = cw + (uint32_t)(room.left + room.right);
	const uint32_t height = ch + (uint32_t)(room.top + room.bottom);
	const Padding crop = drawCrop(width, height);

	gs_texture_t *input = capture(f, target, parent, cw, ch);
	if (!input)
		return;

	const bool previousSrgb = gs_framebuffer_srgb_enabled();
	gs_enable_framebuffer_srgb(false);

	if (const float blur = style::blurAmount(p); blur > 0.0f)
		input = blurred(f, input, cw, ch, blur);

	ensure(f->masked, GS_RGBA);
	gs_texture_t *shape = pass(f->masked, effect, "Mask", width, height, [&] {
		setTexture(effect, "image", input);
		setVec2(effect, "content_offset", (float)room.left, (float)room.top);
		setVec2(effect, "content_size", (float)cw, (float)ch);
		// What the items' crop leaves of the source, at least one pixel.
		const float x0 = std::clamp((float)crop.left, 0.0f, (float)cw - 1.0f);
		const float y0 = std::clamp((float)crop.top, 0.0f, (float)ch - 1.0f);
		const float x1 = std::clamp((float)cw - (float)crop.right, x0 + 1.0f, (float)cw);
		const float y1 = std::clamp((float)ch - (float)crop.bottom, y0 + 1.0f, (float)ch);
		vec4 shape;
		vec4_set(&shape, x0, y0, x1, y1);
		gs_effect_set_vec4(gs_effect_get_param_by_name(effect, "shape_rect"), &shape);
		vec4 radius;
		vec4_set(&radius, p.radius[0], p.radius[1], p.radius[2], p.radius[3]);
		gs_effect_set_vec4(gs_effect_get_param_by_name(effect, "radius"), &radius);
	});

	gs_texture_t *result = shape;
	const float outReach = style::outsideReach(p);
	const float inReach = style::insideReach(p);
	if (shape && (outReach > 0.0f || inReach > 0.0f || (p.shadow && (p.shadowColor >> 24)))) {
		gs_texture_t *fieldOut = nullptr, *fieldIn = nullptr;
		const bool useOut = outReach > 0.0f || (p.shadow && (p.shadowColor >> 24));
		if (useOut)
			fieldOut = distances(f->field, effect, shape, false, std::max(outReach, 1.0f), width, height);
		if (inReach > 0.0f)
			fieldIn = distances(f->inner, effect, shape, true, inReach, width, height);

		float dx = 0, dy = 0;
		style::shadowOffset(p, dx, dy);
		const float strokeOut = style::strokeOutside(p);
		const float strokeIn = style::strokeInside(p);
		ensure(f->output, GS_RGBA);
		result = pass(f->output, effect, "Composite", width, height, [&] {
			setTexture(effect, "image", shape);
			setTexture(effect, "field_out", fieldOut ? fieldOut : shape);
			setTexture(effect, "field_in", fieldIn ? fieldIn : shape);
			setFloat(effect, "use_out", fieldOut ? 1.0f : 0.0f);
			setFloat(effect, "use_in", fieldIn ? 1.0f : 0.0f);
			setColor(effect, "stroke_color", p.strokeColor);
			setFloat(effect, "stroke_outer", strokeOut);
			setFloat(effect, "stroke_inner", strokeIn);
			setColor(effect, "shadow_color", p.shadow && fieldOut ? p.shadowColor : 0u);
			setVec2(effect, "shadow_offset", dx, dy);
			setFloat(effect, "shadow_spread", std::max(0.0f, p.shadowSpread));
			setFloat(effect, "shadow_soft", std::max(0.0f, p.shadowSoftness));
			setColor(effect, "glow_color", p.glowColor);
			setFloat(effect, "glow_radius", p.glow && fieldOut ? p.glowRadius : 0.0f);
			setFloat(effect, "glow_intensity", p.glowIntensity);
			setColor(effect, "inner_glow_color", p.innerGlowColor);
			setFloat(effect, "inner_glow_radius", p.innerGlow && fieldIn ? p.innerGlowRadius : 0.0f);
			setFloat(effect, "inner_glow_intensity", p.innerGlowIntensity);
		});
	}

	gs_enable_framebuffer_srgb(previousSrgb);
	if (result)
		drawResult(result, width, height);
}

// ---- Properties -------------------------------------------------------------------------------

bool cornersLinked(obs_properties_t *props, obs_property_t *, obs_data_t *settings)
{
	const bool linked = obs_data_get_bool(settings, "corners_linked");
	obs_property_set_visible(obs_properties_get(props, "corner_radius"), linked);
	for (const char *key : {"corner_top_left", "corner_top_right", "corner_bottom_right", "corner_bottom_left"})
		obs_property_set_visible(obs_properties_get(props, key), !linked);
	return true;
}

obs_property_t *pixels(obs_properties_t *group, const char *key, const char *label, int max)
{
	obs_property_t *p = obs_properties_add_int_slider(group, key, text(label), 0, max, 1);
	obs_property_int_set_suffix(p, " px");
	return p;
}

// A glow's intensity, 0 to 300 %: 100 is the plain falloff.
obs_property_t *percent(obs_properties_t *group, const char *key)
{
	obs_property_t *p = obs_properties_add_int_slider(group, key, text("Style.Glow.Intensity"), 0, 300, 1);
	obs_property_int_set_suffix(p, " %");
	obs_property_set_long_description(p, text("Style.Glow.Intensity.Tip"));
	return p;
}

obs_properties_t *properties(void *)
{
	obs_properties_t *props = obs_properties_create();

	obs_properties_t *corners = obs_properties_create();
	obs_property_t *linked = obs_properties_add_bool(corners, "corners_linked", text("Style.Corners.Same"));
	obs_property_set_modified_callback(linked, cornersLinked);
	pixels(corners, "corner_radius", "Style.Corners.Radius", 500);
	pixels(corners, "corner_top_left", "Style.Corners.TopLeft", 500);
	pixels(corners, "corner_top_right", "Style.Corners.TopRight", 500);
	pixels(corners, "corner_bottom_right", "Style.Corners.BottomRight", 500);
	pixels(corners, "corner_bottom_left", "Style.Corners.BottomLeft", 500);
	obs_properties_add_group(props, "corners", text("Style.Corners"), OBS_GROUP_NORMAL, corners);

	obs_properties_t *stroke = obs_properties_create();
	obs_properties_add_color_alpha(stroke, "stroke_color", text("Style.Color"));
	pixels(stroke, "stroke_width", "Style.Stroke.Width", 100);
	obs_property_t *position = obs_properties_add_list(stroke, "stroke_position", text("Style.Stroke.Position"),
							   OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_INT);
	obs_property_list_add_int(position, text("Style.Stroke.Outside"), (int)style::StrokePosition::Outside);
	obs_property_list_add_int(position, text("Style.Stroke.Center"), (int)style::StrokePosition::Center);
	obs_property_list_add_int(position, text("Style.Stroke.Inside"), (int)style::StrokePosition::Inside);
	obs_properties_add_group(props, "stroke", text("Style.Stroke"), OBS_GROUP_CHECKABLE, stroke);

	obs_properties_t *shadow = obs_properties_create();
	obs_properties_add_color_alpha(shadow, "shadow_color", text("Style.Color"));
	pixels(shadow, "shadow_distance", "Style.Shadow.Distance", 200);
	obs_property_t *angle =
		obs_properties_add_int_slider(shadow, "shadow_angle", text("Style.Shadow.Angle"), -180, 180, 1);
	obs_property_int_set_suffix(angle, "°");
	obs_property_set_long_description(angle, text("Style.Shadow.Angle.Tip"));
	pixels(shadow, "shadow_softness", "Style.Shadow.Softness", 200);
	pixels(shadow, "shadow_spread", "Style.Shadow.Spread", 100);
	obs_properties_add_group(props, "shadow", text("Style.Shadow"), OBS_GROUP_CHECKABLE, shadow);

	obs_properties_t *glow = obs_properties_create();
	obs_properties_add_color_alpha(glow, "glow_color", text("Style.Color"));
	pixels(glow, "glow_radius", "Style.Glow.Radius", 200);
	percent(glow, "glow_intensity");
	obs_properties_add_group(props, "glow", text("Style.Glow"), OBS_GROUP_CHECKABLE, glow);

	obs_properties_t *innerGlow = obs_properties_create();
	obs_properties_add_color_alpha(innerGlow, "inner_glow_color", text("Style.Color"));
	pixels(innerGlow, "inner_glow_radius", "Style.Glow.Radius", 200);
	percent(innerGlow, "inner_glow_intensity");
	obs_properties_add_group(props, "inner_glow", text("Style.InnerGlow"), OBS_GROUP_CHECKABLE, innerGlow);

	obs_properties_t *blur = obs_properties_create();
	obs_property_t *blurRadius =
		obs_properties_add_float_slider(blur, "blur_radius", text("Style.Blur.Radius"), 0.0, 200.0, 0.5);
	obs_property_float_set_suffix(blurRadius, " px");
	obs_properties_add_group(props, "blur", text("Style.Blur"), OBS_GROUP_CHECKABLE, blur);

	obs_property_t *expand = obs_properties_add_bool(props, "expand", text("Style.Expand"));
	obs_property_set_long_description(expand, text("Style.Expand.Tip"));
	return props;
}

void defaults(obs_data_t *s)
{
	const Params p;
	obs_data_set_default_bool(s, "corners_linked", true);
	obs_data_set_default_int(s, "corner_radius", 0);
	obs_data_set_default_bool(s, "stroke", false);
	obs_data_set_default_int(s, "stroke_color", p.strokeColor);
	obs_data_set_default_int(s, "stroke_width", (int)p.strokeWidth);
	obs_data_set_default_int(s, "stroke_position", (int)p.strokePosition);
	obs_data_set_default_bool(s, "shadow", false);
	obs_data_set_default_int(s, "shadow_color", p.shadowColor);
	obs_data_set_default_int(s, "shadow_distance", (int)p.shadowDistance);
	obs_data_set_default_int(s, "shadow_angle", (int)p.shadowAngle);
	obs_data_set_default_int(s, "shadow_softness", (int)p.shadowSoftness);
	obs_data_set_default_int(s, "shadow_spread", (int)p.shadowSpread);
	obs_data_set_default_bool(s, "glow", false);
	obs_data_set_default_int(s, "glow_color", p.glowColor);
	obs_data_set_default_int(s, "glow_radius", (int)p.glowRadius);
	obs_data_set_default_int(s, "glow_intensity", 100);
	obs_data_set_default_bool(s, "inner_glow", false);
	obs_data_set_default_int(s, "inner_glow_color", p.innerGlowColor);
	obs_data_set_default_int(s, "inner_glow_radius", (int)p.innerGlowRadius);
	obs_data_set_default_int(s, "inner_glow_intensity", 100);
	obs_data_set_default_bool(s, "blur", false);
	obs_data_set_default_double(s, "blur_radius", p.blurRadius);
	obs_data_set_default_bool(s, "expand", true);
}

// The settings a style is made of, and their kinds.
enum class Kind { Bool, Int, Double };
struct Key {
	const char *name;
	Kind kind;
};
constexpr Key kStyleKeys[] = {
	{"corners_linked", Kind::Bool},   {"corner_radius", Kind::Int},       {"corner_top_left", Kind::Int},
	{"corner_top_right", Kind::Int},  {"corner_bottom_right", Kind::Int}, {"corner_bottom_left", Kind::Int},
	{"stroke", Kind::Bool},           {"stroke_color", Kind::Int},        {"stroke_width", Kind::Int},
	{"stroke_position", Kind::Int},   {"shadow", Kind::Bool},             {"shadow_color", Kind::Int},
	{"shadow_distance", Kind::Int},   {"shadow_angle", Kind::Int},        {"shadow_softness", Kind::Int},
	{"shadow_spread", Kind::Int},     {"glow", Kind::Bool},               {"glow_color", Kind::Int},
	{"glow_radius", Kind::Int},       {"inner_glow", Kind::Bool},         {"inner_glow_color", Kind::Int},
	{"inner_glow_radius", Kind::Int}, {"blur", Kind::Bool},               {"blur_radius", Kind::Double},
	{"expand", Kind::Bool},           {"glow_intensity", Kind::Int},      {"inner_glow_intensity", Kind::Int},
};

} // namespace

obs_data_t *styleSettings(obs_data_t *filterSettings)
{
	obs_data_t *out = obs_data_create();
	// A preset made by an older version lacks the newer settings: they take their defaults.
	obs_data_t *in = obs_data_create();
	defaults(in);
	if (filterSettings)
		obs_data_apply(in, filterSettings);
	for (const Key &k : kStyleKeys) {
		switch (k.kind) {
		case Kind::Bool:
			obs_data_set_bool(out, k.name, obs_data_get_bool(in, k.name));
			break;
		case Kind::Int:
			obs_data_set_int(out, k.name, obs_data_get_int(in, k.name));
			break;
		case Kind::Double:
			obs_data_set_double(out, k.name, obs_data_get_double(in, k.name));
			break;
		}
	}
	obs_data_release(in);
	return out;
}

void registerFilter()
{
	obs_source_info info = {};
	info.id = kId;
	info.type = OBS_SOURCE_TYPE_FILTER;
	info.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_SRGB;
	info.get_name = getName;
	info.create = create;
	info.destroy = destroy;
	info.update = update;
	info.get_defaults = defaults;
	info.get_properties = properties;
	info.video_tick = tick;
	info.video_render = render;
	info.get_width = getWidth;
	info.get_height = getHeight;
	info.filter_remove = filterRemove;
	obs_register_source(&info);
}

style::Padding addedRoom(obs_source_t *filter)
{
	if (!filter || !obs_source_enabled(filter))
		return {};
	const char *id = obs_source_get_unversioned_id(filter);
	if (!id || strcmp(id, kId) != 0)
		return {};
	auto *f = static_cast<Filter *>(obs_obj_get_data(filter));
	if (!f)
		return {};
	std::lock_guard<std::mutex> guard(f->lock);
	return f->active;
}

bool followsCrop(obs_source_t *source)
{
	// Filters come from the first applied to the last: the last one on is drawn with the crop.
	obs_source_t *last = nullptr;
	if (source)
		obs_source_enum_filters(
			source,
			[](obs_source_t *, obs_source_t *filter, void *param) {
				if (obs_source_enabled(filter))
					*static_cast<obs_source_t **>(param) = filter;
			},
			&last);
	if (!last)
		return false;
	const char *id = obs_source_get_unversioned_id(last);
	return id && strcmp(id, kId) == 0;
}

style::Padding sourceRoom(obs_source_t *source)
{
	style::Padding total;
	if (!source)
		return total;
	obs_source_enum_filters(
		source,
		[](obs_source_t *, obs_source_t *filter, void *param) {
			auto *sum = static_cast<style::Padding *>(param);
			*sum = *sum + addedRoom(filter);
		},
		&total);
	return total;
}

} // namespace simpletools::stylefilter
