// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// The Style filter, the plugin's only filter: blur, rounded corners, stroke, shadow, outer and inner
// glow, in one chain of passes on the GPU (src/effects/*.effect). For sources and scenes. It grows its source by the room the effects
// need, and moves the source's scene items so the content stays where it was.
#pragma once

#include "model/style.hpp"

#include <obs.h>

namespace simpletools::stylefilter {

inline constexpr const char *kId = "yearnorth_simpletools_style";

void registerFilter();

// The room the filter adds now: zero when it is off. For any filter: zero when it is not a Style.
style::Padding addedRoom(obs_source_t *filter);

// The room all the Style filters of a source add.
style::Padding sourceRoom(obs_source_t *source);

// Whether a source's last filter on is a Style: then a scene item's crop reaches it, cuts the
// content, and the room stays round what is left.
bool followsCrop(obs_source_t *source);

// The style a filter's settings describe, every setting written out (defaults too), without what
// the filter keeps for itself: what is copied, pasted and saved as a preset. A new reference.
obs_data_t *styleSettings(obs_data_t *filterSettings);

} // namespace simpletools::stylefilter
