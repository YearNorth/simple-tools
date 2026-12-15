// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// Draws the filters with the libobs of the OBS installed on this Mac, without its window and
// without touching its settings: a test shape, the Style filter on it, the pixels read
// back and checked. Also checks that the scene item keeps the content in place when the Style
// filter adds and removes room. Built with -DSIMPLETOOLS_RENDER_CHECK=ON (macOS only):
//   build-mac/st-render-check /Applications/OBS.app/Contents/Frameworks/libobs-metal.dylib
//   build-mac/st-render-check /Applications/OBS.app/Contents/Frameworks/libobs-opengl.dylib
#include "obs/effects.hpp"
#include "obs/scene-items.hpp"
#include "obs/style-filter.hpp"
#include "obs/style-presets.hpp"

#include <graphics/matrix4.h>
#include <obs-module.h>
#include <obs.h>

#include <QImage>

#include <chrono>
#include <cstdlib>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <deque>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>

using namespace simpletools;

// The plugin's words come from its locale files; here the keys are enough.
const char *obs_module_text(const char *key)
{
	return key;
}
// No module here: the presets file has no folder, and is neither read nor written.
obs_module_t *obs_current_module(void)
{
	return nullptr;
}
bool obs_module_get_string(const char *, const char **)
{
	return false;
}

namespace {

int failures = 0;
void check(bool ok, const char *what)
{
	std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
	if (!ok)
		++failures;
}

// OBS's UI tasks run on this thread, as OBS's own window does with Qt's event loop.
std::mutex tasksLock;
std::deque<std::pair<obs_task_t, void *>> tasks;
void queueTask(obs_task_t task, void *param, bool wait)
{
	if (wait) {
		task(param); // Not used by the plugin.
		return;
	}
	std::lock_guard<std::mutex> guard(tasksLock);
	tasks.emplace_back(task, param);
}

// Lets OBS draw and tick for a while, running the UI tasks it posts.
void settle(int milliseconds = 400)
{
	const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(milliseconds);
	while (std::chrono::steady_clock::now() < end) {
		std::deque<std::pair<obs_task_t, void *>> now;
		{
			std::lock_guard<std::mutex> guard(tasksLock);
			now.swap(tasks);
		}
		for (auto &[task, param] : now)
			task(param);
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
	}
}

// A 200 x 100 source: opaque red.
constexpr uint32_t kShapeW = 200, kShapeH = 100;
const char *shapeName(void *)
{
	return "Test shape";
}
void *shapeCreate(obs_data_t *, obs_source_t *)
{
	return (void *)1;
}
void shapeDestroy(void *) {}
uint32_t shapeWidth(void *)
{
	return kShapeW;
}
uint32_t shapeHeight(void *)
{
	return kShapeH;
}
// The same, red only on its left half: the right half is transparent.
void halfRender(void *, gs_effect_t *)
{
	gs_effect_t *solid = obs_get_base_effect(OBS_EFFECT_SOLID);
	vec4 red;
	vec4_set(&red, 1.0f, 0.0f, 0.0f, 1.0f);
	gs_effect_set_vec4(gs_effect_get_param_by_name(solid, "color"), &red);
	while (gs_effect_loop(solid, "Solid"))
		gs_draw_sprite(nullptr, 0, kShapeW / 2, kShapeH);
}
void shapeRender(void *, gs_effect_t *)
{
	gs_effect_t *solid = obs_get_base_effect(OBS_EFFECT_SOLID);
	vec4 red;
	vec4_set(&red, 1.0f, 0.0f, 0.0f, 1.0f);
	gs_effect_set_vec4(gs_effect_get_param_by_name(solid, "color"), &red);
	while (gs_effect_loop(solid, "Solid"))
		gs_draw_sprite(nullptr, 0, kShapeW, kShapeH);
}

struct Pixels {
	uint32_t width = 0, height = 0;
	std::vector<uint8_t> rgba;
	const uint8_t *at(uint32_t x, uint32_t y) const { return &rgba[(y * width + x) * 4]; }
};

// The source drawn alone, read back.
Pixels draw(obs_source_t *source)
{
	Pixels out;
	obs_enter_graphics();
	out.width = obs_source_get_width(source);
	out.height = obs_source_get_height(source);
	gs_texrender_t *target = gs_texrender_create(GS_RGBA, GS_ZS_NONE);
	gs_stagesurf_t *stage = gs_stagesurface_create(out.width, out.height, GS_RGBA);
	if (gs_texrender_begin(target, out.width, out.height)) {
		vec4 clear;
		vec4_zero(&clear);
		gs_clear(GS_CLEAR_COLOR, &clear, 0.0f, 0);
		gs_ortho(0.0f, (float)out.width, 0.0f, (float)out.height, -100.0f, 100.0f);
		gs_blend_state_push();
		gs_blend_function(GS_BLEND_ONE, GS_BLEND_INVSRCALPHA);
		obs_source_video_render(source);
		gs_blend_state_pop();
		gs_texrender_end(target);
		gs_stage_texture(stage, gs_texrender_get_texture(target));
		uint8_t *data;
		uint32_t linesize;
		if (gs_stagesurface_map(stage, &data, &linesize)) {
			out.rgba.resize((size_t)out.width * out.height * 4);
			for (uint32_t y = 0; y < out.height; y++)
				std::memcpy(&out.rgba[(size_t)y * out.width * 4], data + (size_t)y * linesize, out.width * 4);
			gs_stagesurface_unmap(stage);
		}
	}
	gs_stagesurface_destroy(stage);
	gs_texrender_destroy(target);
	obs_leave_graphics();
	return out;
}

bool pixelIs(const Pixels &p, uint32_t x, uint32_t y, int r, int g, int b, int a, int tolerance = 8)
{
	if (p.rgba.empty() || x >= p.width || y >= p.height)
		return false;
	const uint8_t *c = p.at(x, y);
	const bool ok = std::abs(c[0] - r) <= tolerance && std::abs(c[1] - g) <= tolerance &&
			std::abs(c[2] - b) <= tolerance && std::abs(c[3] - a) <= tolerance;
	if (!ok)
		std::printf("     pixel %u,%u is %d,%d,%d,%d\n", x, y, c[0], c[1], c[2], c[3]);
	return ok;
}

vec2 itemPos(obs_sceneitem_t *item)
{
	vec2 pos;
	obs_sceneitem_get_pos(item, &pos);
	return pos;
}

} // namespace

int main(int argc, char **argv)
{
	if (argc < 2) {
		std::fprintf(stderr, "usage: %s /path/to/libobs-metal.dylib|libobs-opengl.dylib\n", argv[0]);
		return 2;
	}
	if (!obs_startup("en-US", nullptr, nullptr)) {
		std::fprintf(stderr, "obs_startup failed\n");
		return 2;
	}
	obs_set_ui_task_handler(queueTask);
	obs_video_info ovi = {};
	ovi.graphics_module = argv[1];
	ovi.fps_num = 30;
	ovi.fps_den = 1;
	ovi.base_width = ovi.output_width = 1920;
	ovi.base_height = ovi.output_height = 1080;
	ovi.output_format = VIDEO_FORMAT_NV12;
	ovi.colorspace = VIDEO_CS_709;
	ovi.range = VIDEO_RANGE_PARTIAL;
	ovi.scale_type = OBS_SCALE_BICUBIC;
	ovi.gpu_conversion = true;
	if (obs_reset_video(&ovi) != OBS_VIDEO_SUCCESS) {
		std::fprintf(stderr, "obs_reset_video failed with %s\n", argv[1]);
		obs_shutdown();
		return 2;
	}
	std::printf("Graphics: %s\n", argv[1]);

	obs_source_info shape = {};
	shape.id = "simpletools_test_shape";
	shape.type = OBS_SOURCE_TYPE_INPUT;
	// It draws with its own effect, so OBS must not start the default one around it.
	shape.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_CUSTOM_DRAW;
	shape.get_name = shapeName;
	shape.create = shapeCreate;
	shape.destroy = shapeDestroy;
	shape.get_width = shapeWidth;
	shape.get_height = shapeHeight;
	shape.video_render = shapeRender;
	obs_register_source(&shape);
	obs_source_info half = shape;
	half.id = "simpletools_test_half";
	half.video_render = halfRender;
	obs_register_source(&half);
	stylefilter::registerFilter();

	obs_enter_graphics();
	check(effects::style() != nullptr, "style.effect compiles");
	check(effects::blur() != nullptr, "blur.effect compiles");
	obs_leave_graphics();

	obs_source_t *source = obs_source_create("simpletools_test_shape", "Shape", nullptr, nullptr);
	obs_source_t *sceneSource = obs_source_create("scene", "Scene", nullptr, nullptr);
	obs_scene_t *scene = obs_scene_from_source(sceneSource);
	obs_sceneitem_t *item = obs_scene_add(scene, source);
	vec2 pos;
	vec2_set(&pos, 500.0f, 300.0f);
	obs_sceneitem_set_pos(item, &pos);
	obs_sceneitem_t *centred = obs_scene_add(scene, source);
	obs_sceneitem_set_alignment(centred, OBS_ALIGN_CENTER);
	vec2_set(&pos, 960.0f, 540.0f);
	obs_sceneitem_set_pos(centred, &pos);
	vec2 scale;
	vec2_set(&scale, 2.0f, 2.0f);
	obs_sceneitem_set_scale(centred, &scale);
	obs_sceneitem_set_rot(centred, 15.0f);
	settle(200);

	// ---- Style: corners 30, white outside stroke 6, black shadow 10 px down -------------------
	obs_data_t *settings = obs_data_create();
	obs_data_set_int(settings, "corner_radius", 30);
	obs_data_set_bool(settings, "stroke", true);
	obs_data_set_int(settings, "stroke_color", 0xffffffff);
	obs_data_set_int(settings, "stroke_width", 6);
	obs_data_set_bool(settings, "shadow", true);
	obs_data_set_int(settings, "shadow_color", 0xff000000);
	obs_data_set_int(settings, "shadow_distance", 10);
	obs_data_set_int(settings, "shadow_angle", 90);
	obs_data_set_int(settings, "shadow_softness", 0);
	obs_data_set_int(settings, "shadow_spread", 0);
	obs_source_t *style = obs_source_create("yearnorth_simpletools_style", "Style", settings, nullptr);
	obs_data_release(settings);
	obs_source_filter_add(source, style);
	settle();

	// Room: 7 on the left, top and right (stroke 6 + 1), 11 at the bottom (shadow 10 + 1).
	check(obs_source_get_width(source) == kShapeW + 14 && obs_source_get_height(source) == kShapeH + 18,
	      "the source grows by the room the effects need");
	const vec2 moved = itemPos(item);
	check(std::fabs(moved.x - 493.0f) < 0.01f && std::fabs(moved.y - 293.0f) < 0.01f,
	      "top left item moved back by the room: content in place");

	{
		obs_sceneitem_select(item, true);
		obs_sceneitem_select(centred, false);
		auto elements = sceneitems::selected(sceneSource);
		const bool one = elements.size() == 1;
		check(one && std::fabs(elements[0].content.left - 500) < 0.6 && std::fabs(elements[0].content.top - 300) < 0.6 &&
			      std::fabs(elements[0].content.right - 700) < 0.6 && std::fabs(elements[0].content.bottom - 400) < 0.6,
		      "content box is the source without the room");
		check(one && std::fabs(elements[0].visual.left - 493) < 0.6 && std::fabs(elements[0].visual.bottom - 411) < 0.6,
		      "visual box includes the room");
		if (one) {
			sceneitems::move(elements, {{-500, 0}}, QStringLiteral("test"));
			check(std::fabs(itemPos(item).x - (-7.0f)) < 0.01f, "move by the content's left edge to x=0");
		}
		sceneitems::releaseAll(elements);

		// Fitted into a 400 x 400 cell: the content (200 x 100) doubles and is centred in it.
		elements = sceneitems::selected(sceneSource);
		if (elements.size() == 1) {
			const auto change = arrange::fitInto(elements[0].content, {0, 0, 400, 400});
			sceneitems::transform(elements, {change}, true, QStringLiteral("test"));
			sceneitems::releaseAll(elements);
			elements = sceneitems::selected(sceneSource);
			const align::Rect c = elements[0].content;
			check(std::fabs(c.left) < 0.6 && std::fabs(c.top - 100) < 0.6 && std::fabs(c.right - 400) < 0.6 &&
				      std::fabs(c.bottom - 300) < 0.6,
			      "fit into a cell: the content fills it, centred");
			std::printf("     content %.2f %.2f %.2f %.2f\n", c.left, c.top, c.right, c.bottom);
		}
		sceneitems::releaseAll(elements);
		vec2 unit;
		vec2_set(&unit, 1.0f, 1.0f);
		obs_sceneitem_set_scale(item, &unit);
		vec2_set(&pos, 493.0f, 293.0f);
		obs_sceneitem_set_pos(item, &pos);
		obs_sceneitem_force_update_transform(item);

		// Crop to 1:1: the 200 x 100 content keeps its middle 100 x 100, centred where it was; the
		// crop cuts the content, not the room (Style is the last filter).
		elements = sceneitems::selected(sceneSource);
		const int cropped = sceneitems::cropTo(sceneSource, elements, 1.0, QStringLiteral("test"));
		sceneitems::releaseAll(elements);
		obs_sceneitem_crop crop;
		obs_sceneitem_get_crop(item, &crop);
		check(cropped == 1 && crop.left == 50 && crop.right == 50 && crop.top == 0 && crop.bottom == 0,
		      "crop to 1:1: the content's sides are cut");
		elements = sceneitems::selected(sceneSource);
		if (elements.size() == 1) {
			const align::Rect c = elements[0].content;
			check(std::fabs(c.left - 550) < 0.6 && std::fabs(c.top - 300) < 0.6 && std::fabs(c.right - 650) < 0.6 &&
				      std::fabs(c.bottom - 400) < 0.6,
			      "crop to 1:1: the content stays centred where it was, at its scale");
			std::printf("     content %.2f %.2f %.2f %.2f\n", c.left, c.top, c.right, c.bottom);
		}
		sceneitems::releaseAll(elements);
		elements = sceneitems::selected(sceneSource);
		sceneitems::cropTo(sceneSource, elements, 0, QStringLiteral("test"));
		sceneitems::releaseAll(elements);
		obs_sceneitem_get_crop(item, &crop);
		elements = sceneitems::selected(sceneSource);
		check(crop.left == 0 && crop.right == 0 && elements.size() == 1 &&
			      std::fabs(elements[0].content.left - 500) < 0.6 && std::fabs(elements[0].content.right - 700) < 0.6,
		      "crop taken away: the whole content, back in place");
		sceneitems::releaseAll(elements);
		obs_sceneitem_set_pos(item, &pos);
	}

	const Pixels styled = draw(source);
	check(styled.width == 214 && styled.height == 118, "drawn at the grown size");
	check(pixelIs(styled, 107, 57, 255, 0, 0, 255), "inside: the source");
	check(pixelIs(styled, 8, 8, 0, 0, 0, 0), "rounded corner: transparent");
	check(pixelIs(styled, 107, 3, 255, 255, 255, 255), "above the top edge: the stroke");
	check(pixelIs(styled, 107, 115, 0, 0, 0, 255), "below the stroke: the shadow");
	check(pixelIs(styled, 0, 57, 0, 0, 0, 0), "past the stroke on the left: transparent");
	check(pixelIs(styled, 7 + 15, 7 + 1, 255, 255, 255, 255, 40) || pixelIs(styled, 7 + 30, 7 + 1, 255, 0, 0, 255),
	      "the stroke follows the rounded corner");

	// The centred, rotated item's content stayed where it was too.
	{
		matrix4 m;
		obs_sceneitem_get_draw_transform(centred, &m);
		vec3 in, out;
		vec3_set(&in, 7.0f + 100.0f, 7.0f + 50.0f, 0.0f); // The content's centre, in the grown source.
		vec3_transform(&out, &in, &m);
		check(std::fabs(out.x - 960.0f) < 1.5f && std::fabs(out.y - 540.0f) < 1.5f,
		      "centred, scaled and rotated item: content centre in place");
	}

	// ---- The items' crop: each draw follows its own item --------------------------------------
	// The top left item (pos 493,293, scale 1) is cropped by 50 on the left: what is left of the
	// content starts at canvas x 500 (493 + 7 of room), with its corner, stroke and shadow.
	{
		obs_sceneitem_crop crop = {50, 0, 0, 0};
		obs_sceneitem_set_crop(item, &crop);
		settle();
		Pixels scene = draw(sceneSource);
		check(pixelIs(scene, 570, 350, 255, 0, 0, 255), "crop: inside, the source");
		check(pixelIs(scene, 501, 301, 0, 0, 0, 0), "crop: the corner of what is left is rounded");
		check(pixelIs(scene, 497, 350, 255, 255, 255, 255), "crop: the stroke along the cut edge");
		check(pixelIs(scene, 492, 350, 0, 0, 0, 0), "crop: outside the item, nothing");

		// The same source drawn by itself (a projector, the filter's preview, a scene in Program)
		// is not cropped: the whole source, styled as before.
		const Pixels alone = draw(source);
		check(pixelIs(alone, 58, 8, 255, 0, 0, 255), "crop: drawn by itself, the whole source");
		check(pixelIs(alone, 8, 8, 0, 0, 0, 0), "crop: drawn by itself, its own corner");

		// Another item of the same source with another crop: each item gets its own.
		obs_sceneitem_crop other = {20, 0, 0, 0};
		obs_sceneitem_set_crop(centred, &other);
		settle();
		scene = draw(sceneSource);
		check(pixelIs(scene, 501, 301, 0, 0, 0, 0) && pixelIs(scene, 497, 350, 255, 255, 255, 255),
		      "different crops: the first item still follows its own");

		obs_sceneitem_select(item, true);
		obs_sceneitem_select(centred, false);
		auto elements = sceneitems::selected(sceneSource);
		const bool one = elements.size() == 1;
		check(one && std::fabs(elements[0].content.left - 500) < 0.6 && std::fabs(elements[0].content.right - 650) < 0.6 &&
			      std::fabs(elements[0].content.top - 300) < 0.6 && std::fabs(elements[0].content.bottom - 400) < 0.6,
		      "crop: content box is what is left, without the room");
		sceneitems::releaseAll(elements);

		// A scene with a Style, nested cropped in another scene and also drawn by itself.
		obs_source_t *outer = obs_source_create("scene", "Outer", nullptr, nullptr);
		obs_sceneitem_t *nested = obs_scene_add(obs_scene_from_source(outer), sceneSource);
		obs_data_t *ns = obs_data_create();
		obs_data_set_int(ns, "corner_radius", 40);
		obs_source_t *sceneStyle = obs_source_create("yearnorth_simpletools_style", "Scene style", ns, nullptr);
		obs_data_release(ns);
		obs_source_filter_add(sceneSource, sceneStyle);
		obs_sceneitem_crop half = {560, 320, 0, 0}; // The cut goes through the red item.
		obs_sceneitem_set_crop(nested, &half);
		vec2 zero;
		vec2_set(&zero, 0.0f, 0.0f);
		obs_sceneitem_set_pos(nested, &zero);
		settle();
		const Pixels whole = draw(sceneSource);
		check(whole.width == 1920 && pixelIs(whole, 510, 350, 255, 0, 0, 255),
		      "nested scene drawn by itself: not cut by the crop it has elsewhere");
		const Pixels inOuter = draw(outer);
		check(pixelIs(inOuter, 1, 1, 0, 0, 0, 0) && pixelIs(inOuter, 40, 40, 255, 0, 0, 255),
		      "nested scene, cropped: the corner of what is left is rounded");
		obs_source_filter_remove(sceneSource, sceneStyle);
		obs_source_release(sceneStyle);
		obs_sceneitem_remove(nested);
		obs_source_release(outer);

		obs_sceneitem_crop none = {0, 0, 0, 0};
		obs_sceneitem_set_crop(item, &none);
		obs_sceneitem_set_crop(centred, &none);
		settle();
	}

	// ---- Measured right after a move, as the snap while dragging does ------------------------
	{
		obs_sceneitem_select(item, true);
		obs_sceneitem_select(centred, false);
		auto before = sceneitems::selected(sceneSource);
		const double left = before.empty() ? 0.0 : before[0].content.left;
		sceneitems::releaseAll(before);
		vec2 pos = itemPos(item);
		pos.x += 37.0f;
		obs_sceneitem_set_pos(item, &pos); // No frame in between, as during a drag.
		auto stale = sceneitems::selected(sceneSource);
		const bool late = !stale.empty() && std::fabs(stale[0].content.left - left) < 0.6;
		sceneitems::releaseAll(stale);
		sceneitems::refreshTransforms(sceneSource);
		auto now = sceneitems::selected(sceneSource);
		check(!now.empty() && std::fabs(now[0].content.left - (left + 37.0)) < 0.6,
		      "drag: measured where the element is now, not where the last frame drew it");
		std::printf("     (without the refresh it measured the old place: %s)\n", late ? "yes" : "no");
		sceneitems::releaseAll(now);
		pos.x -= 37.0f;
		obs_sceneitem_set_pos(item, &pos);
		obs_sceneitem_select(item, false);
		settle();
	}

	// ---- Bounding boxes: "Crop to bounds" and crop to proportions -----------------------------
	{
		obs_transform_info saved;
		obs_sceneitem_get_info2(item, &saved);
		obs_sceneitem_crop savedCrop;
		obs_sceneitem_get_crop(item, &savedCrop);

		obs_sceneitem_set_bounds_type(item, OBS_BOUNDS_SCALE_OUTER);
		obs_sceneitem_set_bounds_alignment(item, OBS_ALIGN_CENTER);
		vec2 box;
		vec2_set(&box, 100.0f, 100.0f);
		obs_sceneitem_set_bounds(item, &box);
		obs_sceneitem_set_bounds_crop(item, true);
		obs_sceneitem_force_update_transform(item);
		obs_sceneitem_select(item, true);
		obs_sceneitem_select(centred, false);
		auto boxed = sceneitems::selected(sceneSource);
		check(boxed.size() == 1 && std::fabs(boxed[0].visual.width() - 100) < 1.0 &&
			      std::fabs(boxed[0].visual.height() - 100) < 1.0,
		      "crop to bounds: the element measures as its bounding box, not the whole source");
		sceneitems::releaseAll(boxed);

		obs_sceneitem_set_bounds_crop(item, false);
		obs_sceneitem_set_bounds_type(item, OBS_BOUNDS_STRETCH);
		vec2_set(&box, 300.0f, 100.0f);
		obs_sceneitem_set_bounds(item, &box);
		obs_sceneitem_force_update_transform(item);
		auto stretched = sceneitems::selected(sceneSource);
		sceneitems::cropTo(sceneSource, stretched, 1.0, QStringLiteral("test"));
		sceneitems::releaseAll(stretched);
		auto square = sceneitems::selected(sceneSource);
		check(square.size() == 1 && obs_sceneitem_get_bounds_type(item) == OBS_BOUNDS_NONE &&
			      std::fabs(square[0].content.width() - square[0].content.height()) < 1.0,
		      "crop to 1:1 in a stretching bounding box: the content shows square");
		sceneitems::releaseAll(square);

		obs_sceneitem_set_info2(item, &saved);
		obs_sceneitem_set_bounds_crop(item, saved.crop_to_bounds);
		obs_sceneitem_set_crop(item, &savedCrop);
		obs_sceneitem_select(item, false);
		settle();
	}

	// ---- Turning it off and removing it put everything back ------------------------------------
	obs_source_set_enabled(style, false);
	settle();
	check(obs_source_get_width(source) == kShapeW, "off: the source has its own size");
	check(std::fabs(itemPos(item).x - 500.0f) < 0.01f && std::fabs(itemPos(item).y - 300.0f) < 0.01f,
	      "off: the item is back where it was");
	obs_source_set_enabled(style, true);
	settle();
	check(std::fabs(itemPos(item).x - 493.0f) < 0.01f, "on again: moved back by the room");
	obs_source_filter_remove(source, style);
	obs_source_release(style);
	settle();
	check(obs_source_get_width(source) == kShapeW && std::fabs(itemPos(item).x - 500.0f) < 0.01f &&
		      std::fabs(itemPos(item).y - 300.0f) < 0.01f,
	      "removed: size and position as before");

	// ---- Inner stroke and inner glow, no room ---------------------------------------------------
	settings = obs_data_create();
	obs_data_set_bool(settings, "stroke", true);
	obs_data_set_int(settings, "stroke_color", 0xff00ff00);
	obs_data_set_int(settings, "stroke_width", 5);
	obs_data_set_int(settings, "stroke_position", 2);
	style = obs_source_create("yearnorth_simpletools_style", "Inner", settings, nullptr);
	obs_data_release(settings);
	obs_source_filter_add(source, style);
	settle();
	const Pixels inner = draw(source);
	check(inner.width == kShapeW, "inside stroke: no room");
	check(pixelIs(inner, 2, 50, 0, 255, 0, 255), "inside stroke along the edge");
	check(pixelIs(inner, 100, 50, 255, 0, 0, 255), "inside stroke: the middle untouched");
	obs_source_filter_remove(source, style);
	obs_source_release(style);

	// ---- Glow intensity: the same radius, fainter or fuller -------------------------------------
	{
		auto glowAlpha = [&](int intensity) {
			obs_data_t *g = obs_data_create();
			obs_data_set_bool(g, "glow", true);
			obs_data_set_int(g, "glow_color", 0xffffffff);
			obs_data_set_int(g, "glow_radius", 20);
			obs_data_set_int(g, "glow_intensity", intensity);
			obs_source_t *f = obs_source_create("yearnorth_simpletools_style", "Glow", g, nullptr);
			obs_data_release(g);
			obs_source_filter_add(source, f);
			settle();
			const Pixels p = draw(source);
			// 10 px left of the shape's edge, half way down: the room is 21 px on each side.
			const int alpha = p.rgba.empty() ? -1 : p.at(11, p.height / 2)[3];
			const bool grown = p.width == kShapeW + 42;
			obs_source_filter_remove(source, f);
			obs_source_release(f);
			settle();
			return grown ? alpha : -1;
		};
		const int plain = glowAlpha(100), faint = glowAlpha(50), full = glowAlpha(300), none = glowAlpha(0);
		std::printf("     glow alpha 10 px out: 50 %% %d, 100 %% %d, 300 %% %d\n", faint, plain, full);
		check(plain > 40 && plain < 215, "glow 100 %: a falloff half way out");
		check(faint >= 0 && faint < plain && std::abs(faint - plain / 2) <= 8, "glow 50 %: half as strong");
		check(full > 245, "glow 300 %: solid half way out");
		check(none == -1, "glow 0 %: nothing drawn, no room added");
	}

	// ---- Copy and paste a style -----------------------------------------------------------------
	{
		settings = obs_data_create();
		obs_data_set_int(settings, "corner_radius", 18);
		obs_data_set_bool(settings, "stroke", true);
		obs_data_set_int(settings, "stroke_width", 3);
		obs_source_t *from = obs_source_create(stylefilter::kId, "From", settings, nullptr);
		obs_data_release(settings);
		obs_source_filter_add(source, from);
		const std::string copied = stylepresets::styleOf(source);
		obs_source_t *other = obs_source_create("simpletools_test_shape", "Other", nullptr, nullptr);
		check(stylepresets::styleOf(other).empty(), "paste: a source without Style has no style");
		const int changed = stylepresets::apply({other}, copied, QStringLiteral("Paste"));
		check(changed == 1 && stylepresets::styleOf(other) == copied, "paste: a new Style filter with the style");
		obs_data_t *again = obs_data_create_from_json(copied.c_str());
		obs_data_set_int(again, "stroke_width", 7);
		const std::string changedStyle = obs_data_get_json(again);
		obs_data_release(again);
		stylepresets::apply({other}, changedStyle, QStringLiteral("Paste"));
		int styles = 0;
		obs_source_enum_filters(
			other, [](obs_source_t *, obs_source_t *, void *param) { ++*static_cast<int *>(param); }, &styles);
		check(styles == 1, "paste again: the same filter takes it, no second one");
		obs_data_t *got = obs_data_create_from_json(stylepresets::styleOf(other).c_str());
		check(obs_data_get_int(got, "stroke_width") == 7 && obs_data_get_int(got, "corner_radius") == 18,
		      "paste again: the new values");
		obs_data_release(got);
		obs_source_release(other);
		obs_source_filter_remove(source, from);
		obs_source_release(from);
		settle();
	}

	// ---- Blur, in the Style filter -------------------------------------------------------------
	settings = obs_data_create();
	obs_data_set_bool(settings, "blur", true);
	obs_data_set_double(settings, "blur_radius", 12.0);
	obs_source_t *blur = obs_source_create(stylefilter::kId, "Blur", settings, nullptr);
	obs_data_release(settings);
	obs_source_t *halfSource = obs_source_create("simpletools_test_half", "Half", nullptr, nullptr);
	obs_source_filter_add(halfSource, blur);
	settle(100);
	const Pixels blurred = draw(halfSource);
	check(pixelIs(blurred, 20, 50, 255, 0, 0, 255, 12), "blur: far from the edge the source is unchanged");
	check(pixelIs(blurred, 190, 50, 0, 0, 0, 0, 12), "blur: far from the edge the space stays empty");
	const uint8_t *edge = blurred.rgba.empty() ? nullptr : blurred.at(100, 50);
	check(edge && edge[3] > 70 && edge[3] < 190, "blur: the edge is soft");
	if (edge)
		std::printf("     edge alpha %d\n", edge[3]);
	check(blurred.width == 200, "blur: no room added");
	obs_source_filter_remove(halfSource, blur);
	obs_source_release(halfSource);

	// An opaque source stays opaque to its border: the blur does not fade it into the space around.
	obs_source_filter_add(source, blur);
	settle(100);
	const Pixels opaque = draw(source);
	check(pixelIs(opaque, 0, 50, 255, 0, 0, 255, 6), "blur: an opaque source keeps its edge");
	check(pixelIs(opaque, kShapeW - 1, kShapeH - 1, 255, 0, 0, 255, 6), "blur: and its corner");
	obs_source_filter_remove(source, blur);
	obs_source_release(blur);

	// ---- A sample to look at: SIMPLETOOLS_SAMPLE=/path/sample.png ---------------------------------
	if (const char *sample = std::getenv("SIMPLETOOLS_SAMPLE")) {
		settings = obs_data_create();
		obs_data_set_bool(settings, "corners_linked", false);
		obs_data_set_int(settings, "corner_top_left", 40);
		obs_data_set_int(settings, "corner_top_right", 8);
		obs_data_set_int(settings, "corner_bottom_right", 40);
		obs_data_set_int(settings, "corner_bottom_left", 0);
		obs_data_set_bool(settings, "stroke", true);
		obs_data_set_int(settings, "stroke_color", 0xffffffff);
		obs_data_set_int(settings, "stroke_width", 4);
		obs_data_set_int(settings, "stroke_position", 1);
		obs_data_set_bool(settings, "shadow", true);
		obs_data_set_int(settings, "shadow_color", 0xb0000000);
		obs_data_set_int(settings, "shadow_distance", 16);
		obs_data_set_int(settings, "shadow_angle", 120);
		obs_data_set_int(settings, "shadow_softness", 28);
		obs_data_set_int(settings, "shadow_spread", 2);
		obs_data_set_bool(settings, "inner_glow", true);
		obs_data_set_int(settings, "inner_glow_color", 0x80ffffff);
		obs_data_set_int(settings, "inner_glow_radius", 18);
		obs_source_t *look = obs_source_create("yearnorth_simpletools_style", "Look", settings, nullptr);
		obs_data_release(settings);
		obs_source_filter_add(source, look);
		settle(200);
		const Pixels shown = draw(source);
		// Over a grey background, as on a canvas.
		QImage image((int)shown.width + 40, (int)shown.height + 40, QImage::Format_RGB32);
		image.fill(QColor(0x9a, 0xa4, 0xb0));
		for (uint32_t y = 0; y < shown.height; y++)
			for (uint32_t x = 0; x < shown.width; x++) {
				const uint8_t *c = shown.at(x, y);
				const QColor under = image.pixelColor((int)x + 20, (int)y + 20);
				const double a = c[3] / 255.0;
				image.setPixelColor((int)x + 20, (int)y + 20,
						    QColor(std::min(255, (int)(c[0] + under.red() * (1 - a))),
							   std::min(255, (int)(c[1] + under.green() * (1 - a))),
							   std::min(255, (int)(c[2] + under.blue() * (1 - a)))));
			}
		check(image.save(QString::fromUtf8(sample)), "sample saved");
		obs_source_filter_remove(source, look);
		obs_source_release(look);
	}

	obs_sceneitem_remove(item);
	obs_sceneitem_remove(centred);
	obs_source_release(sceneSource);
	obs_source_release(source);
	settle(100);
	effects::release();
	obs_shutdown();
	std::printf("%s\n", failures ? "FAILED" : "ALL PASSED");
	return failures ? 1 : 0;
}
