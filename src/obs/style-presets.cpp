// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "obs/style-presets.hpp"

#include "obs/style-filter.hpp"

#include <obs-frontend-api.h>
#include <obs-module.h>

#include <cstring>

namespace simpletools::stylepresets {

namespace {

// The first Style filter of a source, with a reference; null if none.
obs_source_t *firstStyle(obs_source_t *source)
{
	obs_source_t *found = nullptr;
	obs_source_enum_filters(
		source,
		[](obs_source_t *, obs_source_t *filter, void *param) {
			auto *out = static_cast<obs_source_t **>(param);
			const char *id = obs_source_get_unversioned_id(filter);
			if (!*out && id && strcmp(id, stylefilter::kId) == 0)
				*out = obs_source_get_ref(filter);
		},
		&found);
	return found;
}

// A filter name the source does not use yet: "Style (SimpleTools)", then "… 2", "… 3".
std::string freeName(obs_source_t *source)
{
	const std::string base = obs_module_text("Style.Name");
	std::string name = base;
	for (int n = 2;; n++) {
		obs_source_t *taken = obs_source_get_filter_by_name(source, name.c_str());
		if (!taken)
			return name;
		obs_source_release(taken);
		name = base + " " + std::to_string(n);
	}
}

// One source's Style filter as it is: {"source": uuid, "filter": name, "present": bool, "style": {…}}.
obs_data_t *state(obs_source_t *source, obs_source_t *filter, const std::string &name)
{
	obs_data_t *entry = obs_data_create();
	obs_data_set_string(entry, "source", obs_source_get_uuid(source));
	obs_data_set_string(entry, "filter", name.c_str());
	obs_data_set_bool(entry, "present", filter != nullptr);
	if (filter) {
		obs_data_t *settings = obs_source_get_settings(filter);
		obs_data_t *style = stylefilter::styleSettings(settings);
		obs_data_set_obj(entry, "style", style);
		obs_data_release(style);
		obs_data_release(settings);
	}
	return entry;
}

// Puts each source's Style filter back as a list of states describes it: undo and redo.
void restore(const char *json)
{
	obs_data_t *root = obs_data_create_from_json(json);
	obs_data_array_t *array = root ? obs_data_get_array(root, "sources") : nullptr;
	const size_t count = array ? obs_data_array_count(array) : 0;
	for (size_t i = 0; i < count; i++) {
		obs_data_t *entry = obs_data_array_item(array, i);
		obs_source_t *source = obs_get_source_by_uuid(obs_data_get_string(entry, "source"));
		const char *name = obs_data_get_string(entry, "filter");
		obs_source_t *filter = source ? obs_source_get_filter_by_name(source, name) : nullptr;
		if (source && !obs_data_get_bool(entry, "present")) {
			if (filter)
				obs_source_filter_remove(source, filter);
		} else if (source) {
			obs_data_t *style = obs_data_get_obj(entry, "style");
			if (filter) {
				obs_source_update(filter, style);
			} else {
				filter = obs_source_create(stylefilter::kId, name, style, nullptr);
				obs_source_filter_add(source, filter);
			}
			obs_data_release(style);
		}
		obs_source_release(filter);
		obs_source_release(source);
		obs_data_release(entry);
	}
	obs_data_array_release(array);
	obs_data_release(root);
}

std::string json(obs_data_array_t *states)
{
	obs_data_t *root = obs_data_create();
	obs_data_set_array(root, "sources", states);
	std::string text = obs_data_get_json(root);
	obs_data_release(root);
	return text;
}

} // namespace

std::string styleOf(obs_source_t *source)
{
	obs_source_t *filter = source ? firstStyle(source) : nullptr;
	if (!filter)
		return {};
	obs_data_t *settings = obs_source_get_settings(filter);
	obs_data_t *style = stylefilter::styleSettings(settings);
	std::string text = obs_data_get_json(style);
	obs_data_release(style);
	obs_data_release(settings);
	obs_source_release(filter);
	return text;
}

int apply(const std::vector<obs_source_t *> &sources, const std::string &style, const QString &action)
{
	obs_data_t *data = style.empty() ? nullptr : obs_data_create_from_json(style.c_str());
	if (!data)
		return 0;
	obs_data_t *clean = stylefilter::styleSettings(data);
	obs_data_release(data);

	obs_data_array_t *before = obs_data_array_create();
	obs_data_array_t *after = obs_data_array_create();
	int changed = 0;
	for (obs_source_t *source : sources) {
		obs_source_t *filter = firstStyle(source);
		const std::string name = filter ? obs_source_get_name(filter) : freeName(source);
		obs_data_t *was = state(source, filter, name);
		obs_data_array_push_back(before, was);
		obs_data_release(was);
		if (filter) {
			obs_source_update(filter, clean);
		} else {
			filter = obs_source_create(stylefilter::kId, name.c_str(), clean, nullptr);
			obs_source_filter_add(source, filter);
		}
		obs_data_t *now = state(source, filter, name);
		obs_data_array_push_back(after, now);
		obs_data_release(now);
		obs_source_release(filter);
		changed++;
	}
	obs_data_release(clean);
	if (changed) {
		const std::string undo = json(before);
		const std::string redo = json(after);
		obs_frontend_add_undo_redo_action(action.toUtf8().constData(), restore, restore, undo.c_str(),
						  redo.c_str(), false);
		blog(LOG_INFO, "[simple-tools] style applied to %d source(s)", changed);
	}
	obs_data_array_release(before);
	obs_data_array_release(after);
	return changed;
}

namespace {

} // namespace

} // namespace simpletools::stylepresets
