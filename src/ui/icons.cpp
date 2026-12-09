// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "ui/icons.hpp"

namespace simpletools::icons {

#define LINE(body) \
	"<g fill=\"none\" stroke=\"COLOR\" stroke-width=\"1.4\" stroke-linecap=\"round\" stroke-linejoin=\"round\">" body "</g>"
#define DASH " stroke-dasharray=\"1.6 1.6\""
#define FILL(body) "<g fill=\"COLOR\" stroke=\"none\">" body "</g>"

// The frame of the canvas, and what is measured inside it.
const char *canvas = LINE(R"(<rect x="1.5" y="2.5" width="13" height="11" rx="1"/>)");
const char *selection = LINE(R"(<rect x="1.5" y="2.5" width="13" height="11" rx="1")" DASH R"(/><rect x="4" y="5" width="3" height="3" rx=".5"/><rect x="9" y="8" width="3" height="3" rx=".5"/>)");
const char *margins = LINE(R"(<rect x="1.5" y="2.5" width="13" height="11" rx="1"/><rect x="4.2" y="5.2" width="7.6" height="5.6" rx=".5")" DASH "/>");

// The guide the elements meet, and two bars of different lengths, as in design programs.
const char *alignLeft = LINE(R"(<path d="M2 1.5v13"/><rect x="4.5" y="3.5" width="9" height="3" rx=".6"/><rect x="4.5" y="9.5" width="5.5" height="3" rx=".6"/>)");
const char *alignCenterX = LINE(R"(<path d="M8 1.5v13"/><rect x="3" y="3.5" width="10" height="3" rx=".6"/><rect x="5" y="9.5" width="6" height="3" rx=".6"/>)");
const char *alignRight = LINE(R"(<path d="M14 1.5v13"/><rect x="2.5" y="3.5" width="9" height="3" rx=".6"/><rect x="6" y="9.5" width="5.5" height="3" rx=".6"/>)");
const char *alignTop = LINE(R"(<path d="M1.5 2h13"/><rect x="3.5" y="4.5" width="3" height="9" rx=".6"/><rect x="9.5" y="4.5" width="3" height="5.5" rx=".6"/>)");
const char *alignCenterY = LINE(R"(<path d="M1.5 8h13"/><rect x="3.5" y="3" width="3" height="10" rx=".6"/><rect x="9.5" y="5" width="3" height="6" rx=".6"/>)");
const char *alignBottom = LINE(R"(<path d="M1.5 14h13"/><rect x="3.5" y="2.5" width="3" height="9" rx=".6"/><rect x="9.5" y="6" width="3" height="5.5" rx=".6"/>)");
// Three bars with the same space between them.
const char *distributeX = LINE(R"(<path d="M1.5 2v12M14.5 2v12"/><rect x="3.8" y="4.5" width="2.2" height="7" rx=".5"/><rect x="10" y="4.5" width="2.2" height="7" rx=".5"/>)");
const char *distributeY = LINE(R"(<path d="M2 1.5h12M2 14.5h12"/><rect x="4.5" y="3.8" width="7" height="2.2" rx=".5"/><rect x="4.5" y="10" width="7" height="2.2" rx=".5"/>)");
// Two bars of the same length between two guides.
const char *sameWidth = LINE(R"(<path d="M1.5 2v12M14.5 2v12"/><rect x="3.5" y="3.5" width="9" height="3" rx=".6"/><rect x="3.5" y="9.5" width="9" height="3" rx=".6"/>)");
const char *sameHeight = LINE(R"(<path d="M2 1.5h12M2 14.5h12"/><rect x="3.5" y="3.5" width="3" height="9" rx=".6"/><rect x="9.5" y="3.5" width="3" height="9" rx=".6"/>)");

// The cells of each layout.
const char *layoutGrid = LINE(R"(<rect x="1.8" y="2.5" width="5.4" height="5" rx=".6"/><rect x="8.8" y="2.5" width="5.4" height="5" rx=".6"/><rect x="1.8" y="8.5" width="5.4" height="5" rx=".6"/><rect x="8.8" y="8.5" width="5.4" height="5" rx=".6"/>)");
const char *layoutRow = LINE(R"(<rect x="1.3" y="4" width="3.6" height="8" rx=".6"/><rect x="6.2" y="4" width="3.6" height="8" rx=".6"/><rect x="11.1" y="4" width="3.6" height="8" rx=".6"/>)");
const char *layoutColumn = LINE(R"(<rect x="3" y="1.6" width="10" height="3.4" rx=".6"/><rect x="3" y="6.3" width="10" height="3.4" rx=".6"/><rect x="3" y="11" width="10" height="3.4" rx=".6"/>)");
const char *layoutMain = LINE(R"(<rect x="1.3" y="2.5" width="8.7" height="11" rx=".8"/><rect x="11.3" y="2.5" width="3.4" height="5" rx=".6"/><rect x="11.3" y="8.5" width="3.4" height="5" rx=".6"/>)");
// The same, mirrored: the column on the left.
const char *layoutMainRight = LINE(R"(<rect x="6" y="2.5" width="8.7" height="11" rx=".8"/><rect x="1.3" y="2.5" width="3.4" height="5" rx=".6"/><rect x="1.3" y="8.5" width="3.4" height="5" rx=".6"/>)");

const char *copy = LINE(R"(<rect x="5.5" y="5.5" width="8.5" height="8.5" rx="1"/><path d="M3.5 10.5H3a1 1 0 0 1-1-1V3a1 1 0 0 1 1-1h6.5a1 1 0 0 1 1 1v.5"/>)");
const char *paste = LINE(R"(<rect x="3" y="3" width="10" height="11.5" rx="1"/><rect x="5.8" y="1.5" width="4.4" height="2.6" rx=".6"/><path d="M5.5 8h5M5.5 10.8h3.5"/>)");

const char *ruler = LINE(R"(<rect x="1.5" y="5" width="13" height="6" rx=".8"/><path d="M4 5v2.5M6.5 5v1.5M9 5v2.5M11.5 5v1.5"/>)");
// The four points where the lines of thirds meet.
const char *thirds = LINE(R"(<rect x="1.5" y="2.5" width="13" height="11" rx="1"/>)") FILL(R"(<circle cx="5.8" cy="6.2" r="1.1"/><circle cx="10.2" cy="6.2" r="1.1"/><circle cx="5.8" cy="9.8" r="1.1"/><circle cx="10.2" cy="9.8" r="1.1"/>)");
const char *center = LINE(R"(<rect x="1.5" y="2.5" width="13" height="11" rx="1"/><path d="M8 2.5v11M1.5 8h13"/>)");
const char *grid = LINE(R"(<rect x="1.5" y="1.5" width="13" height="13" rx="1"/><path d="M4.75 1.5v13M8 1.5v13M11.25 1.5v13M1.5 4.75h13M1.5 8h13M1.5 11.25h13"/>)");
// A card with its shadow on two sides: the Style filter.
const char *style = LINE(R"(<rect x="1.5" y="1.5" width="10" height="10" rx="2.5"/><path d="M14.5 5.5v7a2 2 0 0 1-2 2h-7"/>)");
// Safe areas: two frames inside the canvas.
const char *safe = LINE(R"(<rect x="1.5" y="2.5" width="13" height="11" rx="1"/><rect x="3.5" y="4.3" width="9" height="7.4" rx=".5")" DASH R"(/><rect x="5.3" y="6" width="5.4" height="4" rx=".4")" DASH "/>");
// Take the guides away: a guide and a cross.
const char *clearGuides = LINE(R"(<path d="M5 1.5v13M1.5 6h13")" DASH R"(/><path d="M9.5 9.5l5 5M14.5 9.5l-5 5"/>)");
const char *guides = LINE(R"(<path d="M5 1.5v13M1.5 10.5h13")" DASH "/>");
// A horseshoe magnet: snap.
const char *magnet = LINE(R"(<path d="M3.5 2.5h3v5.6a1.5 1.5 0 0 0 3 0V2.5h3v5.6a4.5 4.5 0 0 1-9 0z"/><path d="M3.5 5.2h3M9.5 5.2h3"/>)");


#undef FILL
#undef DASH
#undef LINE

} // namespace simpletools::icons
