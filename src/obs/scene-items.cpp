// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "obs/scene-items.hpp"

#include "model/aspect.hpp"
#include "model/geometry.hpp"
#include "obs/style-filter.hpp"

#include <obs-frontend-api.h>
#include <graphics/matrix4.h>
#include <obs-module.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace simpletools::sceneitems {

namespace {

// ---- Measuring --------------------------------------------------------------------------------

// What "Crop to bounds" cuts on top of the item's crop, worked out as OBS does
// (obs-scene.c, calculate_bounds_data): OBS keeps it to itself. `cx` and `cy` are the source's
// size less the item's crop.
obs_sceneitem_crop boundsCrop(obs_sceneitem_t *item, double cx, double cy)
{
	obs_sceneitem_crop crop{};
	obs_transform_info info;
	obs_sceneitem_get_info2(item, &info);
	const auto type = info.bounds_type;
	if (!info.crop_to_bounds ||
	    (type != OBS_BOUNDS_SCALE_OUTER && type != OBS_BOUNDS_SCALE_TO_WIDTH && type != OBS_BOUNDS_SCALE_TO_HEIGHT))
		return crop;
	double sx = info.scale.x, sy = info.scale.y;
	const double w = cx * std::fabs(sx), h = cy * std::fabs(sy);
	if (w <= 0 || h <= 0 || info.bounds.x <= 0 || info.bounds.y <= 0)
		return crop;
	double mul;
	if (type == OBS_BOUNDS_SCALE_OUTER)
		mul = !(info.bounds.x / info.bounds.y < w / h) ? info.bounds.x / w : info.bounds.y / h;
	else if (type == OBS_BOUNDS_SCALE_TO_WIDTH)
		mul = info.bounds.x / w;
	else
		mul = info.bounds.y / h;
	sx *= mul;
	sy *= mul;
	const double width = cx * sx, height = cy * sy;
	const double widthDiff = info.bounds.x - std::fabs(width), heightDiff = info.bounds.y - std::fabs(height);
	if (!(widthDiff < -0.1 || heightDiff < -0.1))
		return crop;
	const bool cropWidth = widthDiff < -0.1;
	const bool flipped = cropWidth ? width < 0 : height < 0;
	const uint32_t align = info.bounds_alignment & (cropWidth ? OBS_ALIGN_LEFT | OBS_ALIGN_RIGHT
								 : OBS_ALIGN_TOP | OBS_ALIGN_BOTTOM);
	const double overdraw = std::fabs((cropWidth ? widthDiff : heightDiff) / (cropWidth ? sx : sy));
	const double tl = (align & (OBS_ALIGN_TOP | OBS_ALIGN_LEFT))       ? 0.0
			  : (align & (OBS_ALIGN_BOTTOM | OBS_ALIGN_RIGHT)) ? overdraw
									    : overdraw / 2;
	const int first = (int)std::lround(flipped ? overdraw - tl : tl);
	const int second = (int)std::lround(flipped ? tl : overdraw - tl);
	if (cropWidth) {
		crop.left = first;
		crop.right = second;
	} else {
		crop.top = first;
		crop.bottom = second;
	}
	return crop;
}

// The item's crop plus what "Crop to bounds" cuts: together, what OBS leaves out of the source.
obs_sceneitem_crop totalCrop(obs_sceneitem_t *item)
{
	obs_sceneitem_crop crop;
	obs_sceneitem_get_crop(item, &crop);
	obs_source_t *source = obs_sceneitem_get_source(item);
	const double cx = std::max(0.0, (double)obs_source_get_width(source) - crop.left - crop.right);
	const double cy = std::max(0.0, (double)obs_source_get_height(source) - crop.top - crop.bottom);
	const obs_sceneitem_crop bounds = boundsCrop(item, cx, cy);
	crop.left += bounds.left;
	crop.top += bounds.top;
	crop.right += bounds.right;
	crop.bottom += bounds.bottom;
	return crop;
}

vec3 transformed(const matrix4 &m, double x, double y)
{
	vec3 in, out;
	vec3_set(&in, (float)x, (float)y, 0.0f);
	vec3_transform(&out, &in, &m);
	return out;
}

// The rectangle (x0, y0)-(x1, y1) of the item's drawing space, as an upright box on the canvas.
align::Rect canvasBox(obs_sceneitem_t *item, obs_sceneitem_t *group, double x0, double y0, double x1, double y1)
{
	matrix4 draw;
	obs_sceneitem_get_draw_transform(item, &draw);
	matrix4 groupDraw;
	if (group)
		obs_sceneitem_get_draw_transform(group, &groupDraw);
	align::Rect box{1e30, 1e30, -1e30, -1e30};
	for (const auto &corner : {std::pair{x0, y0}, std::pair{x1, y0}, std::pair{x0, y1}, std::pair{x1, y1}}) {
		vec3 p = transformed(draw, corner.first, corner.second);
		if (group)
			p = transformed(groupDraw, p.x, p.y);
		box.left = std::min(box.left, (double)p.x);
		box.top = std::min(box.top, (double)p.y);
		box.right = std::max(box.right, (double)p.x);
		box.bottom = std::max(box.bottom, (double)p.y);
	}
	return box;
}

Element measure(obs_sceneitem_t *item, obs_sceneitem_t *group)
{
	Element e;
	obs_sceneitem_addref(item);
	e.item = item;
	if (group) {
		obs_sceneitem_addref(group);
		e.group = group;
	}
	obs_source_t *source = obs_sceneitem_get_source(item);
	e.name = QString::fromUtf8(obs_source_get_name(source));
	e.id = obs_sceneitem_get_id(item);
	e.locked = obs_sceneitem_locked(item);

	// The drawing space of an item is its source after the crop and the bounds' crop
	// (obs-scene.c, render_item).
	const obs_sceneitem_crop crop = totalCrop(item);
	const double width = obs_source_get_width(source);
	const double height = obs_source_get_height(source);
	const double cx = std::max(2.0, width - crop.left - crop.right);
	const double cy = std::max(2.0, height - crop.top - crop.bottom);
	e.visual = canvasBox(item, group, 0, 0, cx, cy);
	e.visualCenterX = crop.left + cx / 2;
	e.visualCenterY = crop.top + cy / 2;

	const style::Padding room = stylefilter::sourceRoom(source);
	double x0, y0, x1, y1;
	if (stylefilter::followsCrop(source)) {
		// The Style filter cuts the content by the crop and keeps its room round what is left.
		x0 = std::clamp((double)room.left, 0.0, cx);
		y0 = std::clamp((double)room.top, 0.0, cy);
		x1 = std::clamp(cx - room.right, x0, cx);
		y1 = std::clamp(cy - room.bottom, y0, cy);
	} else {
		// The crop cuts the room first, then the content.
		x0 = std::clamp((double)room.left - crop.left, 0.0, cx);
		y0 = std::clamp((double)room.top - crop.top, 0.0, cy);
		x1 = std::clamp(width - room.right - crop.left, x0, cx);
		y1 = std::clamp(height - room.bottom - crop.top, y0, cy);
	}
	e.content = canvasBox(item, group, x0, y0, x1, y1);
	e.contentCenterX = crop.left + (x0 + x1) / 2;
	e.contentCenterY = crop.top + (y0 + y1) / 2;
	return e;
}

struct Collect {
	std::vector<Element> *out;
	obs_sceneitem_t *group;
};

bool collect(obs_scene_t *, obs_sceneitem_t *item, void *param)
{
	auto *c = static_cast<Collect *>(param);
	if (obs_sceneitem_selected(item)) {
		c->out->push_back(measure(item, c->group));
		return true; // A selected group moves as one: its contents are not looked at.
	}
	if (!c->group && obs_sceneitem_is_group(item)) {
		Collect inner{c->out, item};
		obs_sceneitem_group_enum_items(item, collect, &inner);
	}
	return true;
}

bool collectVisible(obs_scene_t *, obs_sceneitem_t *item, void *param)
{
	if (obs_sceneitem_visible(item))
		static_cast<std::vector<Element> *>(param)->push_back(measure(item, nullptr));
	return true;
}

// ---- Moving, with undo ------------------------------------------------------------------------

// The change of position in the item's own parent for a change on the canvas: inside a group the
// group's own scale and rotation are undone.
vec2 localDelta(obs_sceneitem_t *group, double dx, double dy)
{
	vec2 result;
	vec2_set(&result, (float)dx, (float)dy);
	if (!group)
		return result;
	matrix4 m;
	obs_sceneitem_get_draw_transform(group, &m);
	// Row vectors: a canvas step is local.x * m.x + local.y * m.y.
	const double a = m.x.x, b = m.x.y, c = m.y.x, d = m.y.y;
	const double det = a * d - b * c;
	if (std::fabs(det) < 1e-9)
		return result;
	vec2_set(&result, (float)((dx * d - dy * c) / det), (float)((dy * a - dx * b) / det));
	return result;
}

QString sceneUuid(obs_sceneitem_t *item)
{
	return QString::fromUtf8(obs_source_get_uuid(obs_scene_get_source(obs_sceneitem_get_scene(item))));
}

// What a command changes on an item, for OBS's undo.
struct Placement {
	obs_sceneitem_t *item;
	vec2 pos, scale, bounds;
};

Placement placement(obs_sceneitem_t *item)
{
	Placement p{item, {}, {}, {}};
	obs_sceneitem_get_pos(item, &p.pos);
	obs_sceneitem_get_scale(item, &p.scale);
	obs_sceneitem_get_bounds(item, &p.bounds);
	return p;
}

// {"items": [{"scene": uuid, "id": n, "x": …, "y": …, "sx": …, "sy": …, "bx": …, "by": …}]}
std::string positions(const std::vector<Placement> &items)
{
	obs_data_t *root = obs_data_create();
	obs_data_array_t *array = obs_data_array_create();
	for (const Placement &p : items) {
		obs_data_t *entry = obs_data_create();
		obs_data_set_string(entry, "scene", sceneUuid(p.item).toUtf8().constData());
		obs_data_set_int(entry, "id", obs_sceneitem_get_id(p.item));
		obs_data_set_double(entry, "x", p.pos.x);
		obs_data_set_double(entry, "y", p.pos.y);
		obs_data_set_double(entry, "sx", p.scale.x);
		obs_data_set_double(entry, "sy", p.scale.y);
		obs_data_set_double(entry, "bx", p.bounds.x);
		obs_data_set_double(entry, "by", p.bounds.y);
		obs_data_array_push_back(array, entry);
		obs_data_release(entry);
	}
	obs_data_set_array(root, "items", array);
	obs_data_array_release(array);
	std::string json = obs_data_get_json(root);
	obs_data_release(root);
	return json;
}

void restore(const char *json)
{
	obs_data_t *root = obs_data_create_from_json(json);
	if (!root)
		return;
	obs_data_array_t *array = obs_data_get_array(root, "items");
	const size_t count = array ? obs_data_array_count(array) : 0;
	for (size_t i = 0; i < count; i++) {
		obs_data_t *entry = obs_data_array_item(array, i);
		obs_source_t *source = obs_get_source_by_uuid(obs_data_get_string(entry, "scene"));
		obs_scene_t *scene = source ? obs_group_or_scene_from_source(source) : nullptr;
		obs_sceneitem_t *item = scene ? obs_scene_find_sceneitem_by_id(scene, obs_data_get_int(entry, "id"))
					      : nullptr;
		if (item) {
			vec2 v;
			vec2_set(&v, (float)obs_data_get_double(entry, "sx"), (float)obs_data_get_double(entry, "sy"));
			obs_sceneitem_set_scale(item, &v);
			if (obs_sceneitem_get_bounds_type(item) != OBS_BOUNDS_NONE) {
				vec2_set(&v, (float)obs_data_get_double(entry, "bx"), (float)obs_data_get_double(entry, "by"));
				obs_sceneitem_set_bounds(item, &v);
			}
			vec2_set(&v, (float)obs_data_get_double(entry, "x"), (float)obs_data_get_double(entry, "y"));
			obs_sceneitem_set_pos(item, &v);
		}
		obs_source_release(source);
		obs_data_release(entry);
	}
	obs_data_array_release(array);
	obs_data_release(root);
}

// ---- Keeping content in place -----------------------------------------------------------------

geometry::Item readItem(obs_sceneitem_t *item)
{
	obs_transform_info info;
	obs_sceneitem_get_info2(item, &info);
	obs_sceneitem_crop crop;
	obs_sceneitem_get_crop(item, &crop);
	geometry::Item g;
	g.pos = {info.pos.x, info.pos.y};
	g.rot = info.rot;
	g.scale = {info.scale.x, info.scale.y};
	g.alignment = info.alignment;
	g.bounds = (geometry::Bounds)info.bounds_type;
	g.boundsAlignment = info.bounds_alignment;
	g.boundsSize = {info.bounds.x, info.bounds.y};
	g.cropLeft = crop.left;
	g.cropTop = crop.top;
	g.cropRight = crop.right;
	g.cropBottom = crop.bottom;
	return g;
}

struct Keep {
	obs_source_t *source;
	uint32_t width, height;
	style::Padding from, to;
};

bool keepItem(obs_scene_t *, obs_sceneitem_t *item, void *param)
{
	auto *k = static_cast<Keep *>(param);
	if (obs_sceneitem_get_source(item) == k->source) {
		const geometry::Item before = readItem(item);
		const geometry::Item after = geometry::keepContentInPlace(before, k->width, k->height, k->from, k->to);
		vec2 pos;
		vec2_set(&pos, (float)after.pos.x, (float)after.pos.y);
		obs_sceneitem_set_pos(item, &pos);
		if (after.bounds != geometry::Bounds::None) {
			vec2 bounds;
			vec2_set(&bounds, (float)after.boundsSize.x, (float)after.boundsSize.y);
			obs_sceneitem_set_bounds(item, &bounds);
		}
	}
	if (obs_sceneitem_is_group(item))
		obs_sceneitem_group_enum_items(item, keepItem, param);
	return true;
}

} // namespace

obs_source_t *editedScene()
{
	if (obs_frontend_preview_program_mode_active())
		return obs_frontend_get_current_preview_scene();
	return obs_frontend_get_current_scene();
}

std::vector<Element> selected(obs_source_t *scene)
{
	std::vector<Element> result;
	obs_scene_t *s = scene ? obs_scene_from_source(scene) : nullptr;
	if (!s)
		return result;
	Collect c{&result, nullptr};
	obs_scene_enum_items(s, collect, &c);
	return result;
}

std::vector<Element> visible(obs_source_t *scene)
{
	std::vector<Element> result;
	obs_scene_t *s = scene ? obs_scene_from_source(scene) : nullptr;
	if (s)
		obs_scene_enum_items(s, collectVisible, &result);
	return result;
}

void releaseAll(std::vector<Element> &elements)
{
	for (Element &e : elements) {
		obs_sceneitem_release(e.item);
		obs_sceneitem_release(e.group);
	}
	elements.clear();
}

void move(const std::vector<Element> &elements, const std::vector<align::Move> &moves, const QString &action)
{
	std::vector<arrange::Change> changes;
	for (const align::Move &m : moves)
		changes.push_back({1.0, m.dx, m.dy});
	transform(elements, changes, true, action);
}

namespace {

bool refreshItem(obs_scene_t *, obs_sceneitem_t *item, void *)
{
	if (obs_sceneitem_is_group(item))
		obs_sceneitem_group_enum_items(item, refreshItem, nullptr);
	obs_sceneitem_force_update_transform(item);
	return true;
}

} // namespace

void refreshTransforms(obs_source_t *scene)
{
	if (obs_scene_t *s = scene ? obs_scene_from_source(scene) : nullptr)
		obs_scene_enum_items(s, refreshItem, nullptr);
}

void shift(const std::vector<Element> &elements, const align::Move &move)
{
	if (move.isZero())
		return;
	for (const Element &e : elements) {
		if (e.locked)
			continue;
		vec2 pos;
		obs_sceneitem_get_pos(e.item, &pos);
		const vec2 delta = localDelta(e.group, move.dx, move.dy);
		pos.x += delta.x;
		pos.y += delta.y;
		obs_sceneitem_set_pos(e.item, &pos);
	}
}

void transform(const std::vector<Element> &elements, const std::vector<arrange::Change> &changes, bool content,
	       const QString &action)
{
	std::vector<Placement> before, after;
	for (size_t i = 0; i < elements.size() && i < changes.size(); i++) {
		const Element &e = elements[i];
		const arrange::Change &c = changes[i];
		// Below a twentieth of a pixel, or a ten-thousandth of the size, nothing changes on screen:
		// the step is not worth an undo.
		const bool scales = std::fabs(c.scale - 1.0) > 1e-4 && c.scale > 0.0;
		if (e.locked || (!scales && std::fabs(c.dx) < 0.05 && std::fabs(c.dy) < 0.05))
			continue;
		before.push_back(placement(e.item));
		if (scales) {
			obs_source_t *source = obs_sceneitem_get_source(e.item);
			const geometry::Item g = readItem(e.item);
			const geometry::Vec centre = content ? geometry::Vec{e.contentCenterX, e.contentCenterY}
							     : geometry::Vec{e.visualCenterX, e.visualCenterY};
			const geometry::Item grown = geometry::scaleAround(g, obs_source_get_width(source),
									   obs_source_get_height(source), centre, c.scale);
			vec2 v;
			vec2_set(&v, (float)grown.scale.x, (float)grown.scale.y);
			obs_sceneitem_set_scale(e.item, &v);
			if (grown.bounds != geometry::Bounds::None) {
				vec2_set(&v, (float)grown.boundsSize.x, (float)grown.boundsSize.y);
				obs_sceneitem_set_bounds(e.item, &v);
			}
			vec2_set(&v, (float)grown.pos.x, (float)grown.pos.y);
			obs_sceneitem_set_pos(e.item, &v);
		}
		vec2 pos;
		obs_sceneitem_get_pos(e.item, &pos);
		const vec2 delta = localDelta(e.group, c.dx, c.dy);
		pos.x += delta.x;
		pos.y += delta.y;
		obs_sceneitem_set_pos(e.item, &pos);
		after.push_back(placement(e.item));
	}
	if (after.empty())
		return;
	const std::string undo = positions(before);
	const std::string redo = positions(after);
	obs_frontend_add_undo_redo_action(action.toUtf8().constData(), restore, restore, undo.c_str(), redo.c_str(),
					  false);
}

Transform transformOf(obs_sceneitem_t *item)
{
	Transform t{};
	obs_sceneitem_get_info2(item, &t.info);
	obs_sceneitem_get_crop(item, &t.crop);
	return t;
}

int pasteTransform(obs_source_t *scene, const std::vector<Element> &elements, const Transform &transform,
		   const QString &action)
{
	obs_scene_t *s = scene ? obs_scene_from_source(scene) : nullptr;
	if (!s)
		return 0;
	obs_data_t *before = obs_scene_save_transform_states(s, false);
	int changed = 0;
	for (const Element &e : elements) {
		if (e.locked)
			continue;
		obs_sceneitem_defer_update_begin(e.item);
		obs_sceneitem_set_info2(e.item, &transform.info);
		obs_sceneitem_set_crop(e.item, &transform.crop);
		obs_sceneitem_defer_update_end(e.item);
		changed++;
	}
	obs_data_t *after = obs_scene_save_transform_states(s, false);
	if (changed > 0 && before && after)
		obs_frontend_add_undo_redo_action(action.toUtf8().constData(), obs_scene_load_transform_states,
						  obs_scene_load_transform_states, obs_data_get_json(before),
						  obs_data_get_json(after), false);
	obs_data_release(before);
	obs_data_release(after);
	return changed;
}

int cropTo(obs_source_t *scene, const std::vector<Element> &elements, double ratio, const QString &action)
{
	obs_scene_t *s = scene ? obs_scene_from_source(scene) : nullptr;
	if (!s)
		return 0;
	obs_data_t *before = obs_scene_save_transform_states(s, false);
	int changed = 0;
	for (const Element &e : elements) {
		if (e.locked)
			continue;
		obs_source_t *source = obs_sceneitem_get_source(e.item);
		const int width = (int)obs_source_get_width(source);
		const int height = (int)obs_source_get_height(source);
		// The crop is worked out on the content, without the room the Style filter adds.
		const style::Padding room = stylefilter::sourceRoom(source);
		const bool follows = stylefilter::followsCrop(source);
		const int contentW = width - room.left - room.right;
		const int contentH = height - room.top - room.bottom;
		if (contentW < 2 || contentH < 2)
			continue;
		// What is shown now, "Crop to bounds" included.
		const obs_sceneitem_crop crop = totalCrop(e.item);
		// With Style as the last filter the item's crop cuts the content and the room stays round
		// it; otherwise the crop cuts the room first.
		const aspect::Crop current =
			follows ? aspect::Crop{crop.left, crop.top, crop.right, crop.bottom}
				: aspect::Crop{std::max(0, crop.left - room.left), std::max(0, crop.top - room.top),
					       std::max(0, crop.right - room.right), std::max(0, crop.bottom - room.bottom)};
		// The scale it draws at, a bounding box's included: the proportions asked for are on the
		// canvas, so a stretched element is cut to look as asked.
		matrix4 draw;
		obs_sceneitem_get_draw_transform(e.item, &draw);
		vec2 scale;
		obs_sceneitem_get_scale(e.item, &scale);
		const double drawX = std::hypot(draw.x.x, draw.x.y), drawY = std::hypot(draw.y.x, draw.y.y);
		const double sourceRatio = ratio > 0 && drawX > 0 && drawY > 0 ? ratio * drawY / drawX : ratio;
		const aspect::Crop next = aspect::cropTo(contentW, contentH, current, sourceRatio);
		if (next == current)
			continue;
		obs_sceneitem_crop out;
		if (follows) {
			out = {next.left, next.top, next.right, next.bottom};
		} else {
			// A side not cut keeps whatever part of the room was cut by hand.
			out.left = next.left ? next.left + room.left : std::min(crop.left, room.left);
			out.top = next.top ? next.top + room.top : std::min(crop.top, room.top);
			out.right = next.right ? next.right + room.right : std::min(crop.right, room.right);
			out.bottom = next.bottom ? next.bottom + room.bottom : std::min(crop.bottom, room.bottom);
		}
		// What the element shows stays centred where it was on the canvas.
		const double cx = e.content.centerX(), cy = e.content.centerY();
		// A bounding box would fit the new crop back into its own shape (stretched, or at another
		// scale): it becomes the scale it draws at now, so the crop shows as asked.
		if (obs_sceneitem_get_bounds_type(e.item) != OBS_BOUNDS_NONE) {
			vec2 keep;
			vec2_set(&keep, (float)std::copysign(drawX, scale.x), (float)std::copysign(drawY, scale.y));
			obs_sceneitem_set_bounds_type(e.item, OBS_BOUNDS_NONE);
			obs_sceneitem_set_scale(e.item, &keep);
		}
		obs_sceneitem_set_crop(e.item, &out);
		obs_sceneitem_force_update_transform(e.item);
		Element now = measure(e.item, e.group);
		const vec2 delta = localDelta(e.group, cx - now.content.centerX(), cy - now.content.centerY());
		obs_sceneitem_release(now.item);
		obs_sceneitem_release(now.group);
		vec2 pos;
		obs_sceneitem_get_pos(e.item, &pos);
		pos.x += delta.x;
		pos.y += delta.y;
		obs_sceneitem_set_pos(e.item, &pos);
		changed++;
	}
	obs_data_t *after = obs_scene_save_transform_states(s, false);
	if (changed > 0 && before && after)
		obs_frontend_add_undo_redo_action(action.toUtf8().constData(), obs_scene_load_transform_states,
						  obs_scene_load_transform_states, obs_data_get_json(before),
						  obs_data_get_json(after), false);
	obs_data_release(before);
	obs_data_release(after);
	return changed;
}

void keepContentInPlace(obs_source_t *source, uint32_t width, uint32_t height, const style::Padding &from,
			const style::Padding &to)
{
	if (!source || from == to)
		return;
	Keep keep{source, width, height, from, to};
	obs_enum_scenes(
		[](void *param, obs_source_t *scene) {
			// Groups are reached from the scenes that hold them.
			if (obs_source_is_group(scene))
				return true;
			obs_scene_t *s = obs_scene_from_source(scene);
			if (s)
				obs_scene_enum_items(s, keepItem, param);
			return true;
		},
		&keep);
}

} // namespace simpletools::sceneitems
