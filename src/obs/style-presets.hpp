// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// Styles away from a filter: copied from one source, pasted on others (one step of OBS's undo),
// On OBS's UI thread.
#pragma once

#include <obs.h>

#include <QString>

#include <string>
#include <vector>

namespace simpletools::stylepresets {

// The style of a source's first Style filter, as JSON; empty if it has none.
std::string styleOf(obs_source_t *source);

// Gives each source the style: its first Style filter takes it, or a new one is added. Returns how
// many sources changed.
int apply(const std::vector<obs_source_t *> &sources, const std::string &style, const QString &action);

} // namespace simpletools::stylepresets
