// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// Where a scene item draws its source, computed as libobs does it (update_item_transform and
// calculate_bounds_data in obs-scene.c, OBS 33.0.1), without OBS. Used to keep a source's content
// in place when the Style filter adds or removes room around it: the source grows, OBS would move
// what it shows, and the item is moved back by the same amount. Tested on its own.
#pragma once

#include "model/style.hpp"

#include <cstdint>

namespace simpletools::geometry {

// OBS_ALIGN_* and enum obs_bounds_type, copied so the model needs no OBS header.
namespace align {
inline constexpr uint32_t center = 0;
inline constexpr uint32_t left = 1 << 0;
inline constexpr uint32_t right = 1 << 1;
inline constexpr uint32_t top = 1 << 2;
inline constexpr uint32_t bottom = 1 << 3;
} // namespace align
enum class Bounds { None, Stretch, ScaleInner, ScaleOuter, ScaleToWidth, ScaleToHeight, MaxOnly };

struct Vec {
	double x = 0;
	double y = 0;
};

// A scene item's transform as OBS's getters give it: absolute canvas pixels.
struct Item {
	Vec pos;
	double rot = 0; // Degrees, clockwise on screen.
	Vec scale{1, 1};
	uint32_t alignment = align::left | align::top;
	Bounds bounds = Bounds::None;
	uint32_t boundsAlignment = align::center;
	Vec boundsSize;
	// The item's crop, in source pixels.
	int cropLeft = 0, cropTop = 0, cropRight = 0, cropBottom = 0;
};

// Where the point (x, y) of a source of this size (before the item's crop) lands in the item's
// parent: the scene, or the group the item is in.
Vec mapPoint(const Item &item, uint32_t width, uint32_t height, Vec point);

// The item after its source changed from (width, height) with room `from` to the same content with
// room `to`: the content stays where it was, at the same size. With bounds, the bounds grow with
// the room so the content keeps its scale.
Item keepContentInPlace(const Item &item, uint32_t width, uint32_t height, const style::Padding &from,
			const style::Padding &to);

// The item grown by `factor` about the point (x, y) of its source, which stays where it is. The
// scale and, with bounds, the bounds grow together: the content grows by `factor` whatever the
// bounds type.
Item scaleAround(const Item &item, uint32_t width, uint32_t height, Vec point, double factor);

} // namespace simpletools::geometry
