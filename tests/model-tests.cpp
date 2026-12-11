// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// The parts without OBS: the room of the Style filter, where OBS draws an item (and keeping its
// content in place when the room changes), align and distribute, arrange and resize, crop to
// proportions, the locale
// files.
#include "model/align.hpp"
#include "model/arrange.hpp"
#include "model/aspect.hpp"
#include "model/geometry.hpp"
#include "model/guides.hpp"
#include "model/locale-text.hpp"
#include "model/style.hpp"

#include <cmath>
#include <cstdlib>
#include <cstdio>

using namespace simpletools;

namespace {
int failures = 0;
void check(bool ok, const char *what)
{
	std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
	if (!ok)
		++failures;
}

bool near(double a, double b, double tolerance = 0.51)
{
	return std::fabs(a - b) <= tolerance;
}

bool samePoint(geometry::Vec a, geometry::Vec b, double tolerance = 0.51)
{
	return near(a.x, b.x, tolerance) && near(a.y, b.y, tolerance);
}

// The content of a source of `width` x `height` (room included) after a change of room: the
// content's corners must land where they were.
bool contentStays(const geometry::Item &item, uint32_t width, uint32_t height, style::Padding from,
		  style::Padding to)
{
	const uint32_t contentW = width - from.left - from.right;
	const uint32_t contentH = height - from.top - from.bottom;
	const geometry::Item moved = geometry::keepContentInPlace(item, width, height, from, to);
	const uint32_t newW = contentW + to.left + to.right;
	const uint32_t newH = contentH + to.top + to.bottom;
	const geometry::Vec a0 = geometry::mapPoint(item, width, height, {(double)from.left, (double)from.top});
	const geometry::Vec a1 = geometry::mapPoint(moved, newW, newH, {(double)to.left, (double)to.top});
	const geometry::Vec b0 = geometry::mapPoint(item, width, height,
						    {(double)from.left + contentW, (double)from.top + contentH});
	const geometry::Vec b1 =
		geometry::mapPoint(moved, newW, newH, {(double)to.left + contentW, (double)to.top + contentH});
	return samePoint(a0, a1) && samePoint(b0, b1, 1.01);
}

void styleTests()
{
	style::Params p;
	check(style::isIdentity(p), "default style changes nothing");
	check(style::padding(p).isZero(), "default style adds no room");

	p.radius[2] = 12;
	check(!style::isIdentity(p) && style::padding(p).isZero(), "rounded corners alone add no room");
	p.radius[2] = 0;

	p.blur = true;
	p.blurRadius = 0.2f;
	check(style::isIdentity(p), "a blur too small to see changes nothing");
	p.blurRadius = 12;
	check(!style::isIdentity(p) && style::padding(p).isZero(), "blur alone adds no room");
	p.blur = false;

	style::Params stroke;
	stroke.stroke = true;
	stroke.strokeWidth = 4;
	const style::Padding s = style::padding(stroke);
	check(s.left == 5 && s.top == 5 && s.right == 5 && s.bottom == 5, "outside stroke of 4 px: 5 px of room");
	stroke.strokePosition = style::StrokePosition::Inside;
	check(style::padding(stroke).isZero() && style::insideReach(stroke) == 4.0f, "inside stroke: no room");
	stroke.strokePosition = style::StrokePosition::Center;
	check(style::padding(stroke).left == 3 && style::strokeInside(stroke) == 2.0f, "centred stroke: half and half");
	stroke.strokeColor = 0x00ffffff;
	check(style::isIdentity(stroke), "a transparent stroke changes nothing");

	style::Params shadow;
	shadow.shadow = true;
	shadow.shadowDistance = 10;
	shadow.shadowAngle = 90; // Light from above: the shadow falls straight down.
	shadow.shadowSoftness = 6;
	shadow.shadowSpread = 0;
	float dx, dy;
	style::shadowOffset(shadow, dx, dy);
	check(near(dx, 0, 0.001) && near(dy, 10, 0.001), "light from above: shadow 10 px down");
	const style::Padding sh = style::padding(shadow);
	check(sh.bottom == 17 && sh.top == 0 && sh.left == 7 && sh.right == 7, "shadow room only where it falls");
	shadow.expand = false;
	check(style::padding(shadow).isZero(), "no room when the area is not grown");

	style::Params glow;
	glow.glow = true;
	glow.glowRadius = 20;
	glow.shadow = true;
	glow.shadowDistance = 30;
	glow.shadowAngle = 180; // Light from the left: the shadow falls to the right.
	glow.shadowSoftness = 0;
	const style::Padding g = style::padding(glow);
	check(g.left == 21 && g.right == 31 && g.top == 21, "glow and shadow: the larger on each side");
}

void geometryTests()
{
	geometry::Item item;
	item.pos = {100, 50};
	check(samePoint(geometry::mapPoint(item, 400, 300, {0, 0}), {100, 50}), "top left item: corner at its position");

	item.alignment = geometry::align::center;
	check(samePoint(geometry::mapPoint(item, 400, 300, {200, 150}), {100, 50}), "centred item: centre at its position");

	const style::Padding none{};
	const style::Padding room{10, 4, 10, 20};

	geometry::Item topLeft;
	topLeft.pos = {100, 50};
	const geometry::Item grown = geometry::keepContentInPlace(topLeft, 400, 300, none, room);
	check(near(grown.pos.x, 90) && near(grown.pos.y, 46), "top left item moves back by the room");
	check(contentStays(topLeft, 400, 300, none, room), "top left: content in place");

	geometry::Item centred;
	centred.pos = {960, 540};
	centred.alignment = geometry::align::center;
	check(contentStays(centred, 400, 300, none, room), "centred: content in place");

	geometry::Item bottomRight;
	bottomRight.pos = {1800, 1000};
	bottomRight.alignment = geometry::align::right | geometry::align::bottom;
	bottomRight.scale = {0.5, 0.5};
	check(contentStays(bottomRight, 400, 300, none, room), "bottom right at half size: content in place");

	geometry::Item rotated;
	rotated.pos = {500, 500};
	rotated.rot = 30;
	rotated.scale = {2, 1.5};
	rotated.alignment = geometry::align::center;
	check(contentStays(rotated, 400, 300, none, room), "rotated and scaled: content in place");

	geometry::Item cropped;
	cropped.pos = {200, 200};
	cropped.cropLeft = 20;
	cropped.cropTop = 10;
	check(contentStays(cropped, 400, 300, none, room), "cropped: content in place");

	check(contentStays(rotated, 420, 324, room, none), "room removed: content in place");
	check(contentStays(rotated, 420, 324, room, {3, 3, 3, 3}), "room changed: content in place");

	geometry::Item bounded;
	bounded.pos = {0, 0};
	bounded.bounds = geometry::Bounds::ScaleInner;
	bounded.boundsSize = {1920, 1080};
	bounded.boundsAlignment = geometry::align::center;
	check(contentStays(bounded, 400, 300, none, room), "bounding box, scale to inner: content in place");
	const geometry::Item boundedAfter = geometry::keepContentInPlace(bounded, 400, 300, none, room);
	check(near(boundedAfter.boundsSize.x, 1920 + 20 * 3.6, 0.01) && near(boundedAfter.boundsSize.y, 1080 + 24 * 3.6, 0.01),
	      "bounding box grows with the room at the content's scale");

	bounded.bounds = geometry::Bounds::Stretch;
	check(contentStays(bounded, 400, 300, none, room), "bounding box, stretch: content in place");

	check(geometry::keepContentInPlace(rotated, 400, 300, room, room).pos.x == rotated.pos.x,
	      "same room: nothing moves");
}

void alignTests()
{
	using align::Rect;
	const Rect canvas{0, 0, 1920, 1080};
	const std::vector<Rect> rects = {{100, 100, 300, 200}, {500, 400, 600, 700}};

	auto left = align::alignTo(rects, canvas, align::Edge::Left);
	check(left[0].dx == -100 && left[1].dx == -500 && left[0].dy == 0, "align left to the canvas");

	auto centre = align::alignTo(rects, canvas, align::Edge::CenterY);
	check(centre[0].dy == 390 && centre[1].dy == -10, "centre vertically on the canvas");

	const Rect selection = align::bounding(rects);
	check(selection.left == 100 && selection.bottom == 700, "selection box");
	auto right = align::alignTo(rects, selection, align::Edge::Right);
	check(right[0].dx == 300 && right[1].dx == 0, "align right to the selection");

	check(canvas.inset(40).left == 40 && canvas.inset(40).bottom == 1040, "margins");
	check(canvas.inset(800).top == 540, "a margin past the middle stops at the centre line");

	const std::vector<Rect> row = {{0, 0, 100, 50}, {150, 0, 250, 50}, {700, 0, 800, 50}};
	auto equal = align::distribute(row, align::Axis::Horizontal, std::nullopt, std::nullopt);
	check(equal[0].dx == 0 && equal[2].dx == 0 && equal[1].dx == 200, "equal space: the middle one moves");

	auto fixed = align::distribute(row, align::Axis::Horizontal, 20.0, std::nullopt);
	check(fixed[0].dx == 0 && fixed[1].dx == -30 && fixed[2].dx == -460, "fixed space of 20 px from the first");

	auto spread = align::distribute(row, align::Axis::Horizontal, std::nullopt, canvas);
	check(spread[0].dx == 0 && spread[2].dx == 1120 && near(spread[1].dx, 910 - 150, 0.001),
	      "equal space across the canvas, edge to edge");

	const std::vector<Rect> shuffled = {{700, 0, 800, 50}, {0, 0, 100, 50}, {150, 0, 250, 50}};
	auto byPlace = align::distribute(shuffled, align::Axis::Horizontal, std::nullopt, std::nullopt);
	check(byPlace[1].dx == 0 && byPlace[0].dx == 0 && byPlace[2].dx == 200, "the order is the order on screen");

	const std::vector<Rect> column = {{0, 0, 50, 100}, {0, 300, 50, 340}};
	auto down = align::distribute(column, align::Axis::Vertical, 10.0, std::nullopt);
	check(down[1].dy == -190 && down[1].dx == 0, "vertical fixed space");
}

bool sameRect(const align::Rect &a, const align::Rect &b, double tolerance = 0.01)
{
	return near(a.left, b.left, tolerance) && near(a.top, b.top, tolerance) && near(a.right, b.right, tolerance) &&
	       near(a.bottom, b.bottom, tolerance);
}

// The rectangle after a change: scaled about its centre, then moved.
align::Rect applied(const align::Rect &r, const arrange::Change &c)
{
	const double w = r.width() * c.scale, h = r.height() * c.scale;
	const double x = r.centerX() + c.dx, y = r.centerY() + c.dy;
	return {x - w / 2, y - h / 2, x + w / 2, y + h / 2};
}

void arrangeTests()
{
	using align::Rect;
	using arrange::Layout;
	const Rect canvas{0, 0, 1920, 1080};

	const auto fit = arrange::fitInto({10, 10, 110, 60}, {0, 0, 400, 400});
	check(near(fit.scale, 4, 1e-9) && sameRect(applied({10, 10, 110, 60}, fit), {0, 100, 400, 300}),
	      "fit: as large as fits, centred");

	// Four webcams, given in a muddled order: the grid follows where they are. 160 x 90 into a
	// 950 x 530 share: 942.22 x 530, packed 20 apart and centred.
	const std::vector<Rect> four = {{1000, 600, 1160, 690}, {0, 0, 160, 90}, {0, 600, 160, 690}, {1000, 0, 1160, 90}};
	const double w16 = 530.0 * 16 / 9, x0 = (1920 - 2 * w16 - 20) / 2;
	const auto p4 = arrange::places(four, Layout::Grid, canvas, 20);
	check(sameRect(p4[1], {x0, 0, x0 + w16, 530}) && sameRect(p4[3], {x0 + w16 + 20, 0, x0 + 2 * w16 + 20, 530}) &&
		      sameRect(p4[2], {x0, 550, x0 + w16, 1080}) && sameRect(p4[0], {x0 + w16 + 20, 550, x0 + 2 * w16 + 20, 1080}),
	      "grid 2 x 2 in reading order, exactly the spacing apart");
	const auto changes = arrange::arrange(four, Layout::Grid, canvas, 20);
	check(sameRect(applied(four[1], changes[1]), p4[1], 0.05), "arrange takes each element to its place");

	const std::vector<Rect> three = {{0, 0, 160, 90}, {200, 0, 360, 90}, {400, 0, 560, 90}};
	const auto p3 = arrange::places(three, Layout::Grid, canvas, 20);
	check(sameRect(p3[2], {(1920 - w16) / 2, 550, (1920 + w16) / 2, 1080}), "grid: a shorter last row is centred");

	const std::vector<Rect> squares = {{0, 0, 100, 100}, {200, 0, 300, 100}, {400, 0, 500, 100}};
	const auto sq = arrange::places(squares, Layout::Grid, canvas, 20);
	const double side = (1920 - 40) / 3.0;
	check(sameRect(sq[0], {0, (1080 - side) / 2, side, (1080 + side) / 2}) && near(sq[1].left - sq[0].right, 20, 1e-6),
	      "grid: three squares in one row, where they are largest");

	// A vertical canvas: two webcams one above the other at full width, not side by side and small.
	const Rect vertical{0, 0, 1080, 1920};
	const auto pv = arrange::places({{0, 0, 160, 90}, {300, 0, 460, 90}}, Layout::Grid, vertical, 20);
	check(sameRect(pv[0], {0, 342.5, 1080, 950}) && sameRect(pv[1], {0, 970, 1080, 1577.5}),
	      "grid on a vertical canvas: one column");

	const auto row = arrange::places({{500, 0, 600, 50}, {0, 0, 100, 50}}, Layout::Row, canvas, 20);
	check(sameRect(row[1], {0, 302.5, 950, 777.5}) && sameRect(row[0], {970, 302.5, 1920, 777.5}),
	      "row: left to right, centred");

	const std::vector<Rect> talk = {{0, 0, 400, 300}, {0, 0, 1920, 1080}, {0, 500, 400, 800}};
	const auto t = arrange::places(talk, Layout::MainAndColumn, canvas, 30);
	check(sameRect(t[1], {0, 185.625, 1260, 894.375}), "main and column: the largest on the left");
	check(sameRect(t[0], {1290, 52.5, 1920, 525}) && sameRect(t[2], {1290, 555, 1920, 1027.5}),
	      "main and column: the others in a column, top to bottom, 30 apart");
	const auto m = arrange::places(talk, Layout::ColumnAndMain, canvas, 30);
	check(sameRect(m[1], {660, 185.625, 1920, 894.375}), "column and main: the largest on the right");
	check(sameRect(m[0], {0, 52.5, 630, 525}) && sameRect(m[2], {0, 555, 630, 1027.5}),
	      "column and main: the others in a column on the left");

	// Slides and two webcams: the webcams 20 apart, not spread over the column's height.
	const auto slides = arrange::places({{0, 0, 1920, 1080}, {0, 0, 160, 90}, {0, 200, 160, 290}},
					    Layout::MainAndColumn, canvas, 20);
	check(near(slides[2].top - slides[1].bottom, 20, 1e-6) && near(slides[1].left - slides[0].right, 20, 1e-6),
	      "main and column: exactly the spacing between the elements");
	check(near(slides[0].centerY(), 540, 1e-6) && near((slides[1].top + slides[2].bottom) / 2, 540, 1e-6) &&
		      near(slides[0].left - canvas.left, canvas.right - slides[2].right, 1e-6),
	      "main and column: the group centred");

	const auto same = arrange::matchSize({{0, 0, 100, 50}, {10, 10, 410, 110}}, align::Axis::Horizontal, 200);
	check(near(same[0].scale, 2, 1e-9) && near(same[1].scale, 0.5, 1e-9) && same[0].dx == 0,
	      "same width, about each centre");
}

void scaleTests()
{
	geometry::Item item;
	item.pos = {100, 100};
	const geometry::Vec centre{100, 50};
	const geometry::Item bigger = geometry::scaleAround(item, 200, 100, centre, 2);
	check(near(bigger.scale.x, 2, 1e-9) && samePoint(geometry::mapPoint(bigger, 200, 100, centre),
							   geometry::mapPoint(item, 200, 100, centre)),
	      "scale about a point: it stays");

	geometry::Item turned;
	turned.pos = {960, 540};
	turned.rot = 30;
	turned.scale = {0.5, 0.5};
	turned.alignment = geometry::align::center;
	turned.bounds = geometry::Bounds::ScaleInner;
	turned.boundsSize = {400, 300};
	const geometry::Vec corner{20, 10};
	const geometry::Item half = geometry::scaleAround(turned, 640, 360, corner, 0.5);
	check(near(half.boundsSize.x, 200, 1e-9) && samePoint(geometry::mapPoint(half, 640, 360, corner),
								geometry::mapPoint(turned, 640, 360, corner), 1.0),
	      "scale with bounds, rotated: the bounds shrink and the point stays");
	const geometry::Vec a = geometry::mapPoint(half, 640, 360, {0, 0});
	const geometry::Vec b = geometry::mapPoint(half, 640, 360, {640, 0});
	const geometry::Vec a0 = geometry::mapPoint(turned, 640, 360, {0, 0});
	const geometry::Vec b0 = geometry::mapPoint(turned, 640, 360, {640, 0});
	check(near(std::hypot(b.x - a.x, b.y - a.y), std::hypot(b0.x - a0.x, b0.y - a0.y) / 2, 1.0),
	      "scale with bounds: the content is half as wide");
}

bool sameLines(const std::vector<double> &got, const std::vector<double> &want)
{
	if (got.size() != want.size())
		return false;
	for (size_t i = 0; i < got.size(); i++)
		if (!near(got[i], want[i], 1e-6))
			return false;
	return true;
}

void guidesTests()
{
	guides::Settings s;
	s.grid = guides::Grid::Cells;
	s.columns = 4;
	s.rows = 2;
	auto l = guides::gridLines(s, 1920, 1080);
	check(l.x == std::vector<double>{480, 960, 1440} && l.y == std::vector<double>{540}, "grid of cells");
	s.thirds = true;
	s.vertical = {100, 960, 5000};
	l = guides::guideLines(s, 1920, 1080);
	check(l.x == std::vector<double>{100, 640, 960, 1280}, "thirds and guides, each once, inside only");
	s = {};
	s.grid = guides::Grid::Step;
	s.step = 500;
	l = guides::gridLines(s, 1920, 1080);
	check(l.x == std::vector<double>{500, 1000, 1500} && l.y == std::vector<double>{500, 1000}, "grid by step");
	s.step = 1;
	check(guides::gridLines(s, 3840, 2160).x.size() <= 400, "a tiny step stays a few hundred lines");

	// Safe areas: centred, 93 % and 90 %, and the user's.
	s = {};
	s.actionSafe = s.titleSafe = true;
	s.customSafe = 80;
	auto areas = guides::safeAreas(s, 1920, 1080);
	check(areas.size() == 3 && near(areas[0].left, 67.2, 1e-6) && near(areas[0].bottom, 1042.2, 1e-6) &&
		      near(areas[1].left, 96, 1e-6) && near(areas[2].top, 108, 1e-6),
	      "safe areas: action, title, custom");
	s.customSafe = 100;
	check(guides::safeAreas(s, 1920, 1080).size() == 2, "a custom safe area of 100 % is not drawn");

	// What snaps, by the switches.
	s = {};
	s.step = 500;
	s.grid = guides::Grid::Step;
	s.vertical = {700};
	s.titleSafe = true;
	l = guides::snapLines(s, 1920, 1080, {{100, 100, 300, 200}});
	check(l.x == std::vector<double>{0, 100, 200, 300, 960, 1920}, "snap, guides hidden: canvas and elements");
	s.show = true;
	l = guides::snapLines(s, 1920, 1080, {});
	check(sameLines(l.x, {0, 96, 500, 700, 960, 1000, 1500, 1824, 1920}),
	      "snap, guides shown: canvas, grid, guides, safe area");
	s.snapCanvas = s.snapGrid = false;
	l = guides::snapLines(s, 1920, 1080, {{100, 100, 300, 200}});
	check(sameLines(l.x, {96, 100, 200, 300, 700, 1824}), "snap: canvas and grid switched off");
	s.snapGuides = s.snapItems = false;
	check(guides::snapLines(s, 1920, 1080, {{100, 100, 300, 200}}).x.empty(), "snap: everything switched off");

	// Dragging guides.
	check(guides::nearestGuide({100, 640, 650}, 646, 5) == 2, "the nearest guide under the pointer");
	check(guides::nearestGuide({100, 640}, 300, 5) == -1, "no guide under the pointer");
	check(guides::snapValue(503, {0, 500, 960}, 8) == 500 && guides::snapValue(520, {0, 500}, 8) == 520,
	      "a dragged guide meets a line nearby");

	// Ruler: a 1920 canvas at half size, starting 10 px in; labels at least 50 px apart.
	auto marks = guides::rulerMarks(10, 0.5, 980, 50);
	bool zero = false, twenty = false, hundred = false;
	for (const auto &m : marks) {
		zero |= m.value == 0 && m.labelled && m.position == 10;
		twenty |= m.value == 20 && !m.labelled;
		hundred |= m.value == 100 && m.labelled && m.position == 60;
	}
	check(zero && twenty && hundred, "ruler: labels every 100 canvas px, marks every 20");
	check(guides::rulerMarks(-500, 2, 400, 50).front().value == 250, "ruler: scrolled and zoomed, from the edge on");

	check(guides::parseList("120, 960.5;  abc 1800 120") == std::vector<double>{120, 960.5, 1800}, "guide list read");
	check(guides::formatList({120, 960.5}) == "120, 960.5", "guide list written");

	guides::Lines lines{{0, 960, 1920}, {0, 540, 1080}};
	auto m = guides::snap({955, 10, 1155, 110}, lines, 12);
	check(m.dx == 5 && m.dy == -10, "snap: left edge to the centre line, top to the canvas top");
	m = guides::snap({860, 490, 1060, 590}, lines, 12);
	check(m.dx == 0 && m.dy == 0, "snap: centred already, nothing moves");
	m = guides::snap({300, 300, 400, 400}, lines, 12);
	check(m.isZero(), "snap: no line near, nothing moves");

	// A 1000 x 600 display showing a 1920 x 1080 canvas: 980 x 551 inside the border.
	auto v = guides::previewView(1000, 600, 1920, 1080, false, 0, 0, 0);
	check(near(v.scale, 980.0 / 1920, 1e-6) && v.x == 10 && v.y == 10 + (580 / 2 - 551 / 2), "preview fitted");
	v = guides::previewView(1000, 600, 1920, 1080, true, 1.0, -100, 0);
	check(v.scale == 1 && v.x == (int)((980 - 1920) / 2.0f) - 100 + 10, "preview at 100 %, scrolled");
}

void aspectTests()
{
	using aspect::Crop;
	// A 1920 x 1080 webcam to 1:1: a 1080 square in the middle.
	Crop c = aspect::cropTo(1920, 1080, {}, 1.0);
	check(c == Crop{420, 0, 420, 0}, "1:1 from 16:9, centred");
	// To 9:16: 608 wide (1080 * 9 / 16 = 607.5, rounded).
	c = aspect::cropTo(1920, 1080, {}, 9.0 / 16.0);
	check(c.top == 0 && c.bottom == 0 && 1920 - c.left - c.right == 608 && std::abs(c.left - c.right) <= 1,
	      "9:16 from 16:9, centred");
	// To 4:3 from 16:9, then back to 16:9: the crop goes away.
	c = aspect::cropTo(1920, 1080, {}, 4.0 / 3.0);
	check(c == Crop{240, 0, 240, 0}, "4:3 from 16:9");
	check(aspect::cropTo(1920, 1080, c, 16.0 / 9.0) == Crop{}, "back to the source's proportions: no crop");
	// A taller ratio on a 4:3 source cuts the height, not the width.
	c = aspect::cropTo(1440, 1080, {}, 16.0 / 9.0);
	check(c.left == 0 && c.right == 0 && 1080 - c.top - c.bottom == 810 && c.top == 135, "16:9 from 4:3");
	// Framed off centre: the new crop keeps the centre of what is visible.
	c = aspect::cropTo(1920, 1080, {1000, 0, 0, 0}, 1.0);
	check(c == Crop{840, 0, 0, 0}, "framing on the right kept, stopped by the right edge");
	c = aspect::cropTo(1920, 1080, {200, 0, 1000, 0}, 1.0);
	check(c == Crop{20, 0, 820, 0}, "off-centre framing kept");
	c = aspect::cropTo(1920, 1080, {0, 0, 1500, 0}, 1.0);
	check(c == Crop{0, 0, 840, 0}, "framing on the left kept, stopped by the left edge");
	// Nothing to do with nothing to crop or no ratio.
	check(aspect::cropTo(0, 1080, {}, 1.0) == Crop{}, "empty content: no crop");
	check(aspect::cropTo(1920, 1080, {420, 0, 420, 0}, 0) == Crop{}, "no ratio: crop taken away");
	// The crop always leaves the asked proportions, within a pixel.
	for (double r : {16.0 / 9.0, 4.0 / 3.0, 1.0, 4.0 / 5.0, 9.0 / 16.0}) {
		c = aspect::cropTo(1280, 720, {13, 7, 101, 3}, r);
		const double w = 1280 - c.left - c.right, h = 720 - c.top - c.bottom;
		check(std::fabs(w / h - r) * h <= 1.0 && c.left >= 0 && c.right >= 0 && c.top >= 0 && c.bottom >= 0,
		      "proportions kept, crop inside the content");
	}
}

void localeTests()
{
	const auto texts = localetext::parse("A=\"one\"\n; comment\nB=\"two \\\"quoted\\\"\"\n");
	check(texts.value("A") == "one" && texts.value("B") == "two \"quoted\"", "locale file parsed");
	check(localetext::choose(QStringLiteral("it-CH"), {QStringLiteral("en-US"), QStringLiteral("it-IT")},
				 QStringLiteral("en-US")) == QLatin1String("it-IT"),
	      "Italian of another country uses it-IT");
}

} // namespace

int main()
{
	styleTests();
	geometryTests();
	alignTests();
	arrangeTests();
	aspectTests();
	scaleTests();
	guidesTests();
	localeTests();
	std::printf("%s\n", failures ? "FAILED" : "ALL PASSED");
	return failures ? 1 : 0;
}
