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

// `count` cells in rows of `columns`, filling `area` with `gap` between them; the last row, if
// shorter, centred.
std::vector<Rect> grid(size_t count, size_t columns, const Rect &area, double gap)
{
	std::vector<Rect> result;
	if (!count || !columns)
		return result;
	const size_t rows = (count + columns - 1) / columns;
	const double w = std::max(0.0, (area.width() - gap * (double)(columns - 1)) / (double)columns);
	const double h = std::max(0.0, (area.height() - gap * (double)(rows - 1)) / (double)rows);
	for (size_t i = 0; i < count; i++) {
		const size_t row = i / columns;
		const size_t column = i % columns;
		const size_t inRow = std::min(columns, count - row * columns);
		const double shift = (double)(columns - inRow) * (w + gap) * 0.5;
		const double x = area.left + shift + (double)column * (w + gap);
		const double y = area.top + (double)row * (h + gap);
		result.push_back({x, y, x + w, y + h});
	}
	return result;
}

// Puts the cells made for elements in reading order back in the order of the elements.
std::vector<Rect> place(const std::vector<size_t> &order, const std::vector<Rect> &ordered, size_t count)
{
	std::vector<Rect> result(count);
	for (size_t i = 0; i < order.size() && i < ordered.size(); i++)
		result[order[i]] = ordered[i];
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

std::vector<Rect> cells(const std::vector<Rect> &rects, Layout layout, const Rect &area, double gap)
{
	const size_t n = rects.size();
	if (!n)
		return {};
	std::vector<size_t> order = indices(n);
	const auto byX = [&](size_t a, size_t b) { return rects[a].centerX() < rects[b].centerX(); };
	const auto byY = [&](size_t a, size_t b) { return rects[a].centerY() < rects[b].centerY(); };

	switch (layout) {
	case Layout::Grid: {
		const size_t columns = (size_t)std::ceil(std::sqrt((double)n));
		// Reading order: rows by height, then each row from the left.
		std::stable_sort(order.begin(), order.end(), byY);
		for (size_t start = 0; start < n; start += columns)
			std::stable_sort(order.begin() + (long)start, order.begin() + (long)std::min(n, start + columns),
					 byX);
		return place(order, grid(n, columns, area, gap), n);
	}
	case Layout::Row:
		std::stable_sort(order.begin(), order.end(), byX);
		return place(order, grid(n, n, area, gap), n);
	case Layout::Column:
		std::stable_sort(order.begin(), order.end(), byY);
		return place(order, grid(n, 1, area, gap), n);
	case Layout::MainAndColumn:
	case Layout::ColumnAndMain: {
		if (n == 1)
			return {area};
		std::vector<Rect> result(n);
		const int main = largest(rects);
		const double mainW = std::max(0.0, (area.width() - gap) * kMainWidth);
		const bool mirrored = layout == Layout::ColumnAndMain;
		const Rect mainCell = mirrored ? Rect{area.right - mainW, area.top, area.right, area.bottom}
					       : Rect{area.left, area.top, area.left + mainW, area.bottom};
		result[(size_t)main] = mainCell;
		const Rect side = mirrored ? Rect{area.left, area.top, area.right - mainW - gap, area.bottom}
					   : Rect{area.left + mainW + gap, area.top, area.right, area.bottom};
		std::vector<size_t> others;
		for (size_t i : order)
			if ((int)i != main)
				others.push_back(i);
		std::stable_sort(others.begin(), others.end(), byY);
		const std::vector<Rect> column = grid(others.size(), 1, side, gap);
		for (size_t k = 0; k < others.size(); k++)
			result[others[k]] = column[k];
		return result;
	}
	}
	return {};
}

std::vector<Change> arrange(const std::vector<Rect> &rects, Layout layout, const Rect &area, double gap)
{
	const std::vector<Rect> targets = cells(rects, layout, area, gap);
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
