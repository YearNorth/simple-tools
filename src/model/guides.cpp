// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "model/guides.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <sstream>

namespace simpletools::guides {

namespace {

// At most this many lines on an axis: a step of 1 px on a 4K canvas would be a grey wall.
constexpr int kMaxLines = 400;

void tidy(std::vector<double> &v)
{
	std::sort(v.begin(), v.end());
	v.erase(std::unique(v.begin(), v.end(), [](double a, double b) { return std::fabs(a - b) < 0.01; }), v.end());
}

void addInside(std::vector<double> &v, double value, double size)
{
	if (value >= 0 && value <= size)
		v.push_back(value);
}

// The nearest of the element's three positions to a line, as a signed distance.
bool nearest(double start, double middle, double end, const std::vector<double> &lines, double threshold,
	     double &delta)
{
	bool found = false;
	double best = threshold;
	for (double line : lines) {
		for (double p : {start, middle, end}) {
			const double d = line - p;
			if (std::fabs(d) <= best) {
				best = std::fabs(d);
				delta = d;
				found = true;
			}
		}
	}
	return found;
}

} // namespace

Lines gridLines(const Settings &s, double width, double height)
{
	Lines l;
	if (s.grid == Grid::Step && s.step > 0) {
		const double step = std::max<double>(s.step, std::max(width, height) / kMaxLines);
		for (double x = step; x < width; x += step)
			l.x.push_back(x);
		for (double y = step; y < height; y += step)
			l.y.push_back(y);
	} else if (s.grid == Grid::Cells) {
		const int columns = std::clamp(s.columns, 1, kMaxLines);
		const int rows = std::clamp(s.rows, 1, kMaxLines);
		for (int i = 1; i < columns; i++)
			l.x.push_back(width * i / columns);
		for (int i = 1; i < rows; i++)
			l.y.push_back(height * i / rows);
	}
	tidy(l.x);
	tidy(l.y);
	return l;
}

Lines guideLines(const Settings &s, double width, double height)
{
	Lines l;
	if (s.thirds) {
		l.x.insert(l.x.end(), {width / 3, width * 2 / 3});
		l.y.insert(l.y.end(), {height / 3, height * 2 / 3});
	}
	if (s.center) {
		l.x.push_back(width / 2);
		l.y.push_back(height / 2);
	}
	if (s.margins && s.margin > 0 && s.margin * 2 < std::min(width, height)) {
		l.x.insert(l.x.end(), {s.margin, width - s.margin});
		l.y.insert(l.y.end(), {s.margin, height - s.margin});
	}
	for (double x : s.vertical)
		addInside(l.x, x, width);
	for (double y : s.horizontal)
		addInside(l.y, y, height);
	tidy(l.x);
	tidy(l.y);
	return l;
}

std::vector<align::Rect> safeAreas(const Settings &s, double width, double height)
{
	std::vector<align::Rect> areas;
	auto add = [&](double part) {
		const double dx = width * (1 - part) / 2, dy = height * (1 - part) / 2;
		areas.push_back({dx, dy, width - dx, height - dy});
	};
	if (s.actionSafe)
		add(kActionSafe);
	if (s.titleSafe)
		add(kTitleSafe);
	if (s.customSafe > 0 && s.customSafe < 100)
		add(s.customSafe / 100.0);
	return areas;
}

Lines snapLines(const Settings &s, double width, double height, const std::vector<align::Rect> &others)
{
	Lines l;
	auto append = [&](const Lines &more) {
		l.x.insert(l.x.end(), more.x.begin(), more.x.end());
		l.y.insert(l.y.end(), more.y.begin(), more.y.end());
	};
	if (s.snapCanvas) {
		l.x.insert(l.x.end(), {0.0, width / 2, width});
		l.y.insert(l.y.end(), {0.0, height / 2, height});
	}
	if (s.show && s.snapGrid)
		append(gridLines(s, width, height));
	if (s.show && s.snapGuides) {
		append(guideLines(s, width, height));
		for (const align::Rect &r : safeAreas(s, width, height)) {
			l.x.insert(l.x.end(), {r.left, r.right});
			l.y.insert(l.y.end(), {r.top, r.bottom});
		}
	}
	if (s.snapItems) {
		for (const align::Rect &r : others) {
			l.x.insert(l.x.end(), {r.left, r.centerX(), r.right});
			l.y.insert(l.y.end(), {r.top, r.centerY(), r.bottom});
		}
	}
	tidy(l.x);
	tidy(l.y);
	return l;
}

int nearestGuide(const std::vector<double> &guides, double value, double tolerance)
{
	int found = -1;
	double best = tolerance;
	for (size_t i = 0; i < guides.size(); i++) {
		const double d = std::fabs(guides[i] - value);
		if (d <= best) {
			best = d;
			found = (int)i;
		}
	}
	return found;
}

double snapValue(double value, const std::vector<double> &targets, double threshold)
{
	double result = value, best = threshold;
	for (double t : targets) {
		if (std::fabs(t - value) <= best) {
			best = std::fabs(t - value);
			result = t;
		}
	}
	return result;
}

std::vector<Mark> rulerMarks(double canvasOrigin, double scale, double length, double labelSpacing)
{
	std::vector<Mark> marks;
	if (scale <= 0 || length <= 0)
		return marks;
	// The smallest round step whose labels are far enough apart.
	double step = 1;
	for (double power = 1;; power *= 10) {
		bool found = false;
		for (double m : {1.0, 2.0, 5.0}) {
			if (m * power * scale >= labelSpacing) {
				step = m * power;
				found = true;
				break;
			}
		}
		if (found || power > 1e7)
			break;
	}
	const int divisions = std::fmod(step, 5) == 0 && step >= 5 ? 5 : 2;
	const double minor = step / divisions;
	const long first = (long)std::floor(-canvasOrigin / scale / minor);
	const long last = (long)std::ceil((length - canvasOrigin) / scale / minor);
	for (long index = first; index <= last; index++) {
		const double v = index * minor;
		const double position = canvasOrigin + v * scale;
		if (position < 0 || position > length)
			continue;
		marks.push_back({position, v, index % divisions == 0});
	}
	return marks;
}

std::vector<double> parseList(const std::string &text)
{
	std::vector<double> values;
	std::string token;
	std::string cleaned = text;
	for (char &c : cleaned)
		if (c == ',' || c == ';' || c == '\t')
			c = ' ';
	std::istringstream words(cleaned);
	while (words >> token) {
		char *end = nullptr;
		const double v = std::strtod(token.c_str(), &end);
		if (end && *end == '\0' && std::isfinite(v))
			values.push_back(v);
	}
	tidy(values);
	return values;
}

std::string formatList(const std::vector<double> &values)
{
	std::ostringstream out;
	for (size_t i = 0; i < values.size(); i++) {
		if (i)
			out << ", ";
		out << values[i];
	}
	return out.str();
}

align::Move snap(const align::Rect &r, const Lines &lines, double threshold)
{
	align::Move m;
	double d = 0;
	if (nearest(r.left, r.centerX(), r.right, lines.x, threshold, d))
		m.dx = d;
	if (nearest(r.top, r.centerY(), r.bottom, lines.y, threshold, d))
		m.dy = d;
	return m;
}

View previewView(uint32_t displayWidth, uint32_t displayHeight, uint32_t baseWidth, uint32_t baseHeight, bool fixed,
		 double fixedScale, double scrollX, double scrollY)
{
	View v;
	if (!baseWidth || !baseHeight)
		return v;
	// The same integer and float steps as OBSBasic::ResizePreview and display-helpers.hpp.
	const int windowCX = (int)displayWidth - kPreviewEdge * 2;
	const int windowCY = (int)displayHeight - kPreviewEdge * 2;
	int x = 0, y = 0;
	if (fixed) {
		const float scale = (float)fixedScale;
		x = (int)((float(windowCX) - float(baseWidth) * scale) / 2.0f);
		y = (int)((float(windowCY) - float(baseHeight) * scale) / 2.0f);
		x = (int)((float)x + (float)scrollX);
		y = (int)((float)y + (float)scrollY);
		v.scale = scale;
	} else if (windowCX > 0 && windowCY > 0) {
		const double windowAspect = double(windowCX) / double(windowCY);
		const double baseAspect = double(baseWidth) / double(baseHeight);
		float scale;
		int newCX, newCY;
		if (windowAspect > baseAspect) {
			scale = float(windowCY) / float(baseHeight);
			newCX = int(double(windowCY) * baseAspect);
			newCY = windowCY;
		} else {
			scale = float(windowCX) / float(baseWidth);
			newCX = windowCX;
			newCY = int(float(windowCX) / baseAspect);
		}
		x = windowCX / 2 - newCX / 2;
		y = windowCY / 2 - newCY / 2;
		v.scale = scale;
	}
	v.x = x + kPreviewEdge;
	v.y = y + kPreviewEdge;
	return v;
}

} // namespace simpletools::guides
