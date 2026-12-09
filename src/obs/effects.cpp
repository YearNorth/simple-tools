// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "obs/effects.hpp"

#include "effects-source.hpp"

#include <obs-module.h>

namespace simpletools::effects {

namespace {
struct Slot {
	const char *name;
	const char *text;
	gs_effect_t *effect = nullptr;
	bool tried = false;
};
Slot styleSlot{"simple-tools/style.effect", source::style};
Slot blurSlot{"simple-tools/blur.effect", source::blur};

gs_effect_t *get(Slot &slot)
{
	if (!slot.tried) {
		slot.tried = true;
		char *errors = nullptr;
		slot.effect = gs_effect_create(slot.text, slot.name, &errors);
		if (!slot.effect)
			blog(LOG_ERROR, "[simple-tools] %s did not compile: %s", slot.name, errors ? errors : "(no details)");
		bfree(errors);
	}
	return slot.effect;
}

void free(Slot &slot)
{
	if (slot.effect)
		gs_effect_destroy(slot.effect);
	slot.effect = nullptr;
	slot.tried = false;
}
} // namespace

gs_effect_t *style()
{
	return get(styleSlot);
}

gs_effect_t *blur()
{
	return get(blurSlot);
}

void release()
{
	obs_enter_graphics();
	free(styleSlot);
	free(blurSlot);
	obs_leave_graphics();
}

} // namespace simpletools::effects
