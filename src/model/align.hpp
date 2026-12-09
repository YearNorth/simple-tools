// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// Align and distribute, on rectangles: how far each element moves. The panel measures the
// elements in the scene (src/obs/scene-items.cpp) and moves them; this part has no OBS and is
// tested on its own.
#pragma once

#include <optional>
#include <vector>

namespace simpletools::align {

struct Rect {
	double left = 0, top = 0, right = 0, bottom = 0;
	double width() const { return right - left; }
	double height() const { return bottom - top; }
	double centerX() const { return (left + right) * 0.5; }
	double centerY() const { return (top + bottom) * 0.5; }
	Rect united(const Rect &o) const;
	Rect inset(double margin) const;
};

struct Move {
	double dx = 0;
	double dy = 0;
	bool isZero() const { return dx == 0 && dy == 0; }
};

enum class Edge { Left, CenterX, Right, Top, CenterY, Bottom };
enum class Axis { Horizontal, Vertical };

// The smallest rectangle holding all of them; an empty list gives an empty rectangle.
Rect bounding(const std::vector<Rect> &rects);

// Each rectangle moved so its edge (or centre) meets the reference's.
std::vector<Move> alignTo(const std::vector<Rect> &rects, const Rect &reference, Edge edge);

// The rectangles side by side along the axis, in their current order on it.
// - gap empty: the same space between them, from the first to the last, which do not move; with a
//   span, the first and the last go to its edges.
// - gap given: that space between them, from the first, which does not move; the span is not used.
std::vector<Move> distribute(const std::vector<Rect> &rects, Axis axis, std::optional<double> gap,
			     std::optional<Rect> span);

} // namespace simpletools::align
