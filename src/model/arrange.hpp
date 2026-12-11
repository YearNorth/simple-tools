// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// Arrange and resize, on rectangles: for each element how much it grows (about its own centre,
// keeping its proportions) and how far it then moves. The panel measures the elements in the scene
// and applies the changes (src/obs/scene-items.cpp); this part has no OBS and is tested on its own.
#pragma once

#include "model/align.hpp"

#include <vector>

namespace simpletools::arrange {

// Scale about the rectangle's centre, then move by (dx, dy). The proportions never change.
struct Change {
	double scale = 1;
	double dx = 0;
	double dy = 0;
	bool isIdentity() const { return scale == 1 && dx == 0 && dy == 0; }
};

// The rectangle as large as fits in `cell`, centred in it.
Change fitInto(const align::Rect &rect, const align::Rect &cell);

enum class Layout {
	Grid,       // The rows and columns that make the elements largest; a last row with fewer is centred.
	Row,        // Side by side, in their order from left to right.
	Column,     // One above the other, in their order from top to bottom.
	MainAndColumn, // The largest on the left, about two thirds wide; the others in a column on the right.
	ColumnAndMain, // The same, mirrored: the column on the left, the largest on the right.
};
// Width of the main element's share in MainAndColumn, as a part of the area's width less the gap.
inline constexpr double kMainWidth = 2.0 / 3.0;

// Where each element goes, in the order of `rects`, with its own proportions. Each is as large as
// fits in its share of `area`; then they are packed with exactly `gap` between neighbours (and
// between rows), and the whole group is centred in `area`.
std::vector<align::Rect> places(const std::vector<align::Rect> &rects, Layout layout, const align::Rect &area,
				double gap);

// Each element taken to its place.
std::vector<Change> arrange(const std::vector<align::Rect> &rects, Layout layout, const align::Rect &area,
			    double gap);

// The same width (or height) for all, each about its own centre.
std::vector<Change> matchSize(const std::vector<align::Rect> &rects, align::Axis axis, double size);

// The index of the largest rectangle by area; the first of equals. -1 when empty.
int largest(const std::vector<align::Rect> &rects);

} // namespace simpletools::arrange
