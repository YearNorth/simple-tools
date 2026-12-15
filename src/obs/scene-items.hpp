// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// The scene items the plugin reads and moves: the selection of the scene being edited, the box of
// each element on the canvas, the moves, resizes and crops with OBS's undo, and the items that show
// a source.
// On OBS's UI thread.
#pragma once

#include "model/align.hpp"
#include "model/arrange.hpp"
#include "model/style.hpp"

#include <obs.h>

#include <QString>

#include <vector>

namespace simpletools::sceneitems {

// The scene being edited: the Preview's in Studio Mode, otherwise the Program's. A new reference.
obs_source_t *editedScene();

// A selected element, measured on the canvas.
struct Element {
	obs_sceneitem_t *item = nullptr; // Referenced: released by releaseAll().
	obs_sceneitem_t *group = nullptr; // The group it is in, if any (referenced too).
	QString name;
	int64_t id = 0;
	align::Rect content; // Without the room the Style filter adds.
	align::Rect visual;  // Everything the element draws, effects included.
	// The centres of those boxes in the source's own pixels (before the crop): resizing keeps them.
	double contentCenterX = 0, contentCenterY = 0;
	double visualCenterX = 0, visualCenterY = 0;
	bool locked = false;
};

// The elements selected in a scene, groups' contents included (a selected group counts as one).
std::vector<Element> selected(obs_source_t *scene);
void releaseAll(std::vector<Element> &elements);

// The visible elements at the top of a scene, a group as one, from the bottom of the list up.
std::vector<Element> visible(obs_source_t *scene);

// Moves elements on the canvas (canvas pixels), as one step of OBS's undo named `action`.
// Locked elements are not moved.
void move(const std::vector<Element> &elements, const std::vector<align::Move> &moves, const QString &action);

// OBS works out where an item is drawn (its draw transform) at the next frame, not when its
// position changes: this does it now for every item of the scene, groups' contents too, so the
// boxes measured next are where the items are.
void refreshTransforms(obs_source_t *scene);

// Moves elements on the canvas without an undo step: while OBS drags them, whose own step for the
// drag then holds the final place. Locked elements are not moved.
void shift(const std::vector<Element> &elements, const align::Move &move);

// Resizes and moves elements: each grows about the centre of its content box (or of its visual
// box), keeping its proportions, then moves on the canvas. One step of OBS's undo; locked elements
// are left alone.
void transform(const std::vector<Element> &elements, const std::vector<arrange::Change> &changes, bool content,
	       const QString &action);

// Position, size, rotation, bounding box and crop of a scene item, as OBS's Copy Transform.
struct Transform {
	obs_transform_info info;
	obs_sceneitem_crop crop;
};
Transform transformOf(obs_sceneitem_t *item);
// Gives the transform to the elements not locked, as one undo step (OBS's own transform states).
// Returns how many changed.
int pasteTransform(obs_source_t *scene, const std::vector<Element> &elements, const Transform &transform,
		   const QString &action);

// Crops each element's content to the proportions `ratio` (width / height; 0 or less takes the
// crop away), centred on what it shows now (src/model/aspect.hpp). The content keeps its scale and
// its centre on the canvas; an element in a bounding box leaves it for the scale it draws at. One step of OBS's undo; locked elements are left alone. Returns how
// many changed.
int cropTo(obs_source_t *scene, const std::vector<Element> &elements, double ratio, const QString &action);

// Every scene item that shows `source` gets the change of room from `from` to `to` without its
// content moving (src/model/geometry.hpp). `width` and `height` are the source's size with `from`.
void keepContentInPlace(obs_source_t *source, uint32_t width, uint32_t height, const style::Padding &from,
			const style::Padding &to);

} // namespace simpletools::sceneitems
