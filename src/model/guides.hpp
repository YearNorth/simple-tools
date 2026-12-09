// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// Grid, guides and snap, without OBS: which lines there are on the canvas, where the preview shows
// the canvas (as OBS computes it, OBSBasic::ResizePreview in OBS 33.0.1), and how far an element
// moves to meet the nearest line. The preview drawing is in src/obs/preview-guides.cpp. Tested on
// its own.
#pragma once

#include "model/align.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace simpletools::guides {

enum class Grid { Off = 0, Step = 1, Cells = 2 };

struct Settings {
	bool show = false; // Draw the grid and the guides in the preview.
	Grid grid = Grid::Cells;
	int step = 120;    // Grid::Step: a line every so many canvas pixels, from the top left.
	int columns = 12;  // Grid::Cells: the canvas cut into equal columns and rows.
	int rows = 6;
	bool thirds = false;
	bool center = false;
	bool margins = false;
	double margin = 40;
	std::vector<double> vertical;   // The user's guides, in canvas pixels from the left...
	std::vector<double> horizontal; // ...and from the top.
	// Safe areas, as parts of the canvas centred in it: action 93 %, title 90 %, and one of the
	// user's (0: none).
	bool actionSafe = false;
	bool titleSafe = false;
	int customSafe = 0; // Percent.
	bool ruler = false; // Rulers along the preview's top and left edges, in canvas pixels.
	bool locked = false; // The guides cannot be dragged in the preview.
	bool snap = false;  // After a drag, the element meets the nearest line.
	double threshold = 8; // Screen points: the same pull at any zoom.
	// What attracts, each on its own. The grid and the guides (safe areas included) attract only
	// while they are shown.
	bool snapCanvas = true; // The canvas's edges and centre.
	bool snapGrid = true;
	bool snapGuides = true; // Thirds, centre, margins, safe areas, the user's guides.
	bool snapItems = true;  // The edges and centres of the scene's other visible elements.
};

inline constexpr double kActionSafe = 0.93;
inline constexpr double kTitleSafe = 0.90;

// Lines on the canvas, in canvas pixels, sorted, each once.
struct Lines {
	std::vector<double> x; // Vertical lines.
	std::vector<double> y; // Horizontal lines.
};

// The grid's lines, as drawn.
Lines gridLines(const Settings &s, double width, double height);
// The guides' lines, as drawn: thirds, centre, margins and the user's guides (not the safe areas,
// which are rectangles).
Lines guideLines(const Settings &s, double width, double height);
// The safe areas shown, each a rectangle centred on the canvas.
std::vector<align::Rect> safeAreas(const Settings &s, double width, double height);

// The lines an element snaps to, by the switches: the canvas's edges and centre, the grid and the
// guides when shown (safe areas' edges included), and the edges and centres of `others`.
Lines snapLines(const Settings &s, double width, double height, const std::vector<align::Rect> &others);

// "120, 960.5; 1800" → {120, 960.5, 1800}: numbers apart by commas, semicolons or spaces. What is
// not a number is left out.
std::vector<double> parseList(const std::string &text);
std::string formatList(const std::vector<double> &values);

// The move that puts the element's nearest edge or centre on the nearest line, along each axis on
// its own; zero on an axis where no line is within `threshold`.
align::Move snap(const align::Rect &rect, const Lines &lines, double threshold);

// The index of the guide within `tolerance` of `value`, the nearest; -1 when none.
int nearestGuide(const std::vector<double> &guides, double value, double tolerance);

// The nearest of `targets` within `threshold` of `value`, or `value` itself.
double snapValue(double value, const std::vector<double> &targets, double threshold);

// A ruler's marks, along one edge of the preview. Positions are in display pixels from the start of
// the edge; values in canvas pixels. Labelled marks are at least `labelSpacing` display pixels
// apart, at a round step (1, 2 or 5 times a power of ten); unlabelled ones divide them.
struct Mark {
	double position;
	double value;
	bool labelled;
};
std::vector<Mark> rulerMarks(double canvasOrigin, double scale, double length, double labelSpacing);

// Where the canvas is in the preview's display, in display pixels.
struct View {
	double x = 0;
	double y = 0;
	double scale = 1;
};

// OBS's preview border around the canvas, in display pixels (PREVIEW_EDGE_SIZE).
inline constexpr int kPreviewEdge = 10;

// `fixed`: OBS's preview is zoomed or set to the canvas or output size, at `fixedScale`, scrolled by
// (scrollX, scrollY). Otherwise it fits the display.
View previewView(uint32_t displayWidth, uint32_t displayHeight, uint32_t baseWidth, uint32_t baseHeight, bool fixed,
		 double fixedScale, double scrollX, double scrollY);

} // namespace simpletools::guides
