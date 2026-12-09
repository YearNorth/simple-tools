// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// The plugin's shaders (src/effects/*.effect), compiled from the text built into the plugin. One
// copy for all the filters, made the first time a filter draws and freed when the module unloads.
#pragma once

#include <graphics/graphics.h>

namespace simpletools::effects {

// In the graphics context. Null if it did not compile (the log says why).
gs_effect_t *style();
gs_effect_t *blur();

// Frees them; call from obs_module_unload.
void release();

} // namespace simpletools::effects
