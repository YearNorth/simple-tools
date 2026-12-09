// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// The panel's own line icons, 16 × 16 SVG bodies drawn with look::lineIcon() and look::toggleIcon()
// ("COLOR" is replaced by the colour). The suite's shared ones are in look.hpp.
#pragma once

namespace simpletools::icons {

// Align to: canvas, selection, margins, key element. Measure: content, visual bounds.
extern const char *canvas;
extern const char *selection;
extern const char *margins;

// Align, distribute, same size.
extern const char *alignLeft;
extern const char *alignCenterX;
extern const char *alignRight;
extern const char *alignTop;
extern const char *alignCenterY;
extern const char *alignBottom;
extern const char *distributeX;
extern const char *distributeY;
extern const char *sameWidth;
extern const char *sameHeight;

// Arrange layouts, and the gap between their cells.
extern const char *layoutGrid;
extern const char *layoutRow;
extern const char *layoutColumn;
extern const char *layoutMain;
extern const char *layoutMainRight;

// Style and saved things.
extern const char *copy;
extern const char *paste;

// Grid and guides.
extern const char *ruler;
extern const char *thirds;
extern const char *center;
extern const char *grid;
extern const char *guides;
extern const char *safe;
extern const char *clearGuides;
extern const char *style;
extern const char *magnet;

// Section headers: open and closed.

} // namespace simpletools::icons
