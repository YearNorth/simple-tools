/*
SimpleTools
Copyright (C) 2026 YearNorth

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program. If not, see <https://www.gnu.org/licenses/>
*/

#include <obs-module.h>
#include <obs-frontend-api.h>

#include <QPointer>

#include "obs/effects.hpp"
#include "obs/style-filter.hpp"
#include "ui/align-dock.hpp"

OBS_DECLARE_MODULE()
// The locale functions are in obs/locale.cpp: the words are built into the plugin.

MODULE_EXPORT const char *obs_module_name(void)
{
	return "SimpleTools";
}

MODULE_EXPORT const char *obs_module_description(void)
{
	return obs_module_text("SimpleTools.Description");
}

namespace {

constexpr const char *kDockId = "yearnorth-simpletools-dock";
QPointer<simpletools::AlignDock> dock;
bool registered = false;

void on_frontend_event(enum obs_frontend_event event, void *)
{
	if (event == OBS_FRONTEND_EVENT_FINISHED_LOADING) {
		// OBS's preview exists only once the main window is complete.
		if (dock)
			dock->attachPreview();
	} else if (event == OBS_FRONTEND_EVENT_EXIT) {
		if (dock)
			dock->shutdown();
		obs_frontend_remove_event_callback(on_frontend_event, nullptr);
		registered = false;
	}
}

} // namespace

bool obs_module_load(void)
{
	simpletools::stylefilter::registerFilter();
	dock = new simpletools::AlignDock;
	if (!obs_frontend_add_dock_by_id(kDockId, obs_module_text("SimpleTools.DockTitle"), dock)) {
		blog(LOG_ERROR, "[simple-tools] failed to register dock '%s'", kDockId);
		delete dock;
		// The filters work without the panel.
	}
	obs_frontend_add_event_callback(on_frontend_event, nullptr);
	registered = true;
	blog(LOG_INFO, "[simple-tools] %s loaded (built for OBS %s)", SIMPLETOOLS_VERSION, SIMPLETOOLS_TESTED_OBS);
	return true;
}

void obs_module_unload(void)
{
	if (registered) {
		obs_frontend_remove_event_callback(on_frontend_event, nullptr);
		registered = false;
	}
	if (dock) {
		dock->shutdown();
		obs_frontend_remove_dock(kDockId);
	}
	delete dock;
	simpletools::effects::release();
}
