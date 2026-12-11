// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "model/arrange.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace simpletools::arrange {

using align::Rect;

namespace {

// An element too small to measure is left at its size.
constexpr double kTiny = 0.5;

std::vector<size_t> indices(size_t count)
{
	std::vector<size_t> order(count);
	std::iota(order.begin(), order.end(), 0);
	return order;
}

struct Size {
	double w = 0, h = 0;
};

// The rectangle as large as fits in a w x h cell, with its proportions; its own size when too small
// to measure.
Size fitted(const Rect &r, double w, double h)
{
	if (r.width() <= kTiny || r.height() <= kTiny)
		return {std::max(0.0, r.width()), std::max(0.0, r.height())};
	const double k = std::max(0.0, std::min(w / r.width(), h / r.height()));
	return {r.width() * k, r.height() * k};
}

// The elements of `order`, in reading order, in rows of `columns`. Each is as large as fits in a
// cell of the area split into that grid; then each row is packed with `gap` between its elements
// and centred, and the rows are stacked with `gap` between them, the block centred in the area.
// `covered` gets the total area of the elements, to compare grids.
std::vector<Rect> packed(const std::vector<Rect> &rects, const std::vector<size_t> &order, size_t columns,
			 const Rect &area, double gap, double *covered = nullptr)
{
	std::vector<Rect> result(rects.size());
	const size_t n = order.size();
	if (!n || !columns)
		return result;
	const size_t rows = (n + columns - 1) / columns;
	const double cw = std::max(0.0, (area.width() - gap * (double)(columns - 1)) / (double)columns);
	const double ch = std::max(0.0, (area.height() - gap * (double)(rows - 1)) / (double)rows);
	std::vector<Size> sizes(n);
	std::vector<double> rowW(rows, 0), rowH(rows, 0);
	double total = 0;
	for (size_t k = 0; k < n; k++) {
		sizes[k] = fitted(rects[order[k]], cw, ch);
		const size_t row = k / columns;
		rowW[row] += sizes[k].w + (k % columns ? gap : 0);
		rowH[row] = std::max(rowH[row], sizes[k].h);
		total += sizes[k].w * sizes[k].h;
	}
	double blockH = gap * (double)(rows - 1);
	for (double h : rowH)
		blockH += h;
	double y = area.top + (area.height() - blockH) / 2;
	for (size_t row = 0, k = 0; row < rows; row++) {
		double x = area.left + (area.width() - rowW[row]) / 2;
		for (size_t j = 0; j < columns && k < n; j++, k++) {
			const double top = y + (rowH[row] - sizes[k].h) / 2;
			result[order[k]] = {x, top, x + sizes[k].w, top + sizes[k].h};
			x += sizes[k].w + gap;
		}
		y += rowH[row] + gap;
	}
	if (covered)
		*covered = total;
	return result;
}

} // namespace

Change fitInto(const Rect &rect, const Rect &cell)
{
	Change c;
	if (rect.width() > kTiny && rect.height() > kTiny)
		c.scale = std::max(0.0, std::min(cell.width() / rect.width(), cell.height() / rect.height()));
	c.dx = cell.centerX() - rect.centerX();
	c.dy = cell.centerY() - rect.centerY();
	return c;
}

int largest(const std::vector<Rect> &rects)
{
	int best = -1;
	double bestArea = -1;
	for (size_t i = 0; i < rects.size(); i++) {
		const double a = std::max(0.0, rects[i].width()) * std::max(0.0, rects[i].height());
		if (a > bestArea) {
			best = (int)i;
			bestArea = a;
		}
	}
	return best;
}

std::vector<Rect> places(const std::vector<Rect> &rects, Layout layout, const Rect &area, double gap)
{
	const size_t n = rects.size();
	if (!n)
		return {};
	const auto byX = [&](size_t a, size_t b) { return rects[a].centerX() < rects[b].centerX(); };
	const auto byY = [&](size_t a, size_t b) { return rects[a].centerY() < rects[b].centerY(); };

	switch (layout) {
	case Layout::Grid: {
		// Every number of rows, each with as few columns as it needs: the grid where the elements
		// are largest wins, the one with fewer rows when two are equal.
		std::vector<Rect> best;
		double bestCovered = -1;
		for (size_t rows = 1; rows <= n; rows++) {
			const size_t columns = (n + rows - 1) / rows;
			if ((rows - 1) * columns >= n)
				continue; // The same grid as one with fewer rows.
			// Reading order: by height, then each row of `columns` from the left.
			std::vector<size_t> order = indices(n);
			std::stable_sort(order.begin(), order.end(), byY);
			for (size_t start = 0; start < n; start += columns)
				std::stable_sort(order.begin() + (long)start,
						 order.begin() + (long)std::min(n, start + columns), byX);
			double covered = 0;
			std::vector<Rect> candidate = packed(rects, order, columns, area, gap, &covered);
			if (covered > bestCovered * (1 + 1e-9)) {
				best = std::move(candidate);
				bestCovered = covered;
			}
		}
		return best;
	}
	case Layout::Row: {
		std::vector<size_t> order = indices(n);
		std::stable_sort(order.begin(), order.end(), byX);
		return packed(rects, order, n, area, gap);
	}
	case Layout::Column: {
		std::vector<size_t> order = indices(n);
		std::stable_sort(order.begin(), order.end(), byY);
		return packed(rects, order, 1, area, gap);
	}
	case Layout::MainAndColumn:
	case Layout::ColumnAndMain: {
		if (n == 1)
			return packed(rects, {0}, 1, area, gap);
		const size_t main = (size_t)largest(rects);
		const double mainShare = std::max(0.0, (area.width() - gap) * kMainWidth);
		const double sideShare = std::max(0.0, area.width() - gap - mainShare);
		const Size m = fitted(rects[main], mainShare, area.height());
		std::vector<size_t> others;
		for (size_t i : indices(n))
			if (i != main)
				others.push_back(i);
		std::stable_sort(others.begin(), others.end(), byY);
		// The column in a share as wide as the side: packed, then moved next to the main element.
		std::vector<Rect> result = packed(rects, others, 1, {0, area.top, sideShare, area.bottom}, gap);
		double columnW = 0;
		for (size_t i : others)
			columnW = std::max(columnW, result[i].width());
		const double x0 = area.left + (area.width() - (m.w + gap + columnW)) / 2;
		const bool mirrored = layout == Layout::ColumnAndMain;
		const double mainX = mirrored ? x0 + columnW + gap : x0;
		const double columnX = mirrored ? x0 : x0 + m.w + gap;
		for (size_t i : others) {
			Rect &r = result[i];
			const double x = columnX + (columnW - r.width()) / 2;
			r = {x, r.top, x + r.width(), r.bottom};
		}
		const double mainY = area.top + (area.height() - m.h) / 2;
		result[main] = {mainX, mainY, mainX + m.w, mainY + m.h};
		return result;
	}
	}
	return {};
}

std::vector<Change> arrange(const std::vector<Rect> &rects, Layout layout, const Rect &area, double gap)
{
	const std::vector<Rect> targets = places(rects, layout, area, gap);
	std::vector<Change> result;
	result.reserve(rects.size());
	for (size_t i = 0; i < rects.size(); i++)
		result.push_back(fitInto(rects[i], targets[i]));
	return result;
}

std::vector<Change> matchSize(const std::vector<Rect> &rects, align::Axis axis, double size)
{
	std::vector<Change> result(rects.size());
	for (size_t i = 0; i < rects.size(); i++) {
		const double current = axis == align::Axis::Horizontal ? rects[i].width() : rects[i].height();
		if (current > kTiny && size > 0)
			result[i].scale = size / current;
	}
	return result;
}

} // namespace simpletools::arrange
