// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "model/aspect.hpp"

#include <algorithm>
#include <cmath>

namespace simpletools::aspect {

namespace {

// Where the kept span of `size` starts: centred on `centre`, inside [0, total].
int place(double centre, int size, int total)
{
	return std::clamp((int)std::lround(centre - size * 0.5), 0, total - size);
}

// The centre of what a crop leaves of `total`; the middle when it leaves nothing.
double visibleCentre(int total, int cutStart, int cutEnd)
{
	const int start = std::clamp(cutStart, 0, total);
	const int end = std::clamp(total - std::max(0, cutEnd), start, total);
	return end > start ? (start + end) * 0.5 : total * 0.5;
}

} // namespace

Crop cropTo(int width, int height, const Crop &current, double ratio)
{
	if (width <= 0 || height <= 0 || !(ratio > 0) || !std::isfinite(ratio))
		return {};
	int w = width, h = height;
	if ((double)width / height > ratio)
		w = std::clamp((int)std::lround(height * ratio), 1, width);
	else
		h = std::clamp((int)std::lround(width / ratio), 1, height);
	const int left = place(visibleCentre(width, current.left, current.right), w, width);
	const int top = place(visibleCentre(height, current.top, current.bottom), h, height);
	return {left, top, width - w - left, height - h - top};
}

} // namespace simpletools::aspect
