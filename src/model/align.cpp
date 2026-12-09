// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "model/align.hpp"

#include <algorithm>
#include <numeric>

namespace simpletools::align {

Rect Rect::united(const Rect &o) const
{
	return {std::min(left, o.left), std::min(top, o.top), std::max(right, o.right), std::max(bottom, o.bottom)};
}

Rect Rect::inset(double margin) const
{
	Rect r{left + margin, top + margin, right - margin, bottom - margin};
	// A margin larger than half the rectangle leaves its centre line.
	if (r.left > r.right)
		r.left = r.right = centerX();
	if (r.top > r.bottom)
		r.top = r.bottom = centerY();
	return r;
}

Rect bounding(const std::vector<Rect> &rects)
{
	if (rects.empty())
		return {};
	Rect result = rects.front();
	for (const Rect &r : rects)
		result = result.united(r);
	return result;
}

std::vector<Move> alignTo(const std::vector<Rect> &rects, const Rect &reference, Edge edge)
{
	std::vector<Move> moves;
	moves.reserve(rects.size());
	for (const Rect &r : rects) {
		Move m;
		switch (edge) {
		case Edge::Left:
			m.dx = reference.left - r.left;
			break;
		case Edge::CenterX:
			m.dx = reference.centerX() - r.centerX();
			break;
		case Edge::Right:
			m.dx = reference.right - r.right;
			break;
		case Edge::Top:
			m.dy = reference.top - r.top;
			break;
		case Edge::CenterY:
			m.dy = reference.centerY() - r.centerY();
			break;
		case Edge::Bottom:
			m.dy = reference.bottom - r.bottom;
			break;
		}
		moves.push_back(m);
	}
	return moves;
}

std::vector<Move> distribute(const std::vector<Rect> &rects, Axis axis, std::optional<double> gap,
			     std::optional<Rect> span)
{
	const bool horizontal = axis == Axis::Horizontal;
	const auto start = [horizontal](const Rect &r) { return horizontal ? r.left : r.top; };
	const auto end = [horizontal](const Rect &r) { return horizontal ? r.right : r.bottom; };
	const auto size = [horizontal](const Rect &r) { return horizontal ? r.width() : r.height(); };

	std::vector<Move> moves(rects.size());
	if (rects.size() < 2)
		return moves;

	// The order along the axis: by their start, then by their end for equal starts.
	std::vector<size_t> order(rects.size());
	std::iota(order.begin(), order.end(), 0);
	std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) {
		if (start(rects[a]) != start(rects[b]))
			return start(rects[a]) < start(rects[b]);
		return end(rects[a]) < end(rects[b]);
	});

	double first = start(rects[order.front()]);
	double space = 0;
	if (gap) {
		space = *gap;
	} else {
		double last = end(rects[order.front()]);
		for (const Rect &r : rects)
			last = std::max(last, end(r));
		if (span) {
			first = start(*span);
			last = end(*span);
		}
		double total = 0;
		for (const Rect &r : rects)
			total += size(r);
		space = (last - first - total) / (double)(rects.size() - 1);
	}

	double cursor = first;
	for (size_t index : order) {
		const double shift = cursor - start(rects[index]);
		if (horizontal)
			moves[index].dx = shift;
		else
			moves[index].dy = shift;
		cursor += size(rects[index]) + space;
	}
	return moves;
}

} // namespace simpletools::align
