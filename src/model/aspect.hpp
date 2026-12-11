// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// Crop to proportions, on a source's content: which part of it to keep so that what is shown has
// the proportions asked for. The panel reads and writes the scene item's crop
// (src/obs/scene-items.cpp); this part has no OBS and is tested on its own.
#pragma once

namespace simpletools::aspect {

// What is cut from each side of the content, in source pixels.
struct Crop {
	int left = 0, top = 0, right = 0, bottom = 0;
	bool operator==(const Crop &o) const
	{
		return left == o.left && top == o.top && right == o.right && bottom == o.bottom;
	}
	bool operator!=(const Crop &o) const { return !(*this == o); }
};

// The largest part of a `width` x `height` content with the proportions `ratio` (width / height),
// centred on what `current` leaves visible, as far as the content's edges allow: a webcam framed
// off centre keeps its framing, and a narrower crop can widen again. A ratio of 0 or less, or an
// empty content, keeps everything.
Crop cropTo(int width, int height, const Crop &current, double ratio);

} // namespace simpletools::aspect
