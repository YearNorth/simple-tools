// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// The Style filter's settings as numbers, and what follows from them without OBS: how far the
// effects reach outside the source (the room the filter adds around it) and inside it. Tested on
// its own (tests/model-tests.cpp).
#pragma once

namespace simpletools::style {

// Transparent room around the source, in source pixels.
struct Padding {
	int left = 0;
	int top = 0;
	int right = 0;
	int bottom = 0;

	bool isZero() const { return !left && !top && !right && !bottom; }
	bool operator==(const Padding &o) const
	{
		return left == o.left && top == o.top && right == o.right && bottom == o.bottom;
	}
	bool operator!=(const Padding &o) const { return !(*this == o); }
	Padding operator+(const Padding &o) const
	{
		return {left + o.left, top + o.top, right + o.right, bottom + o.bottom};
	}
};

enum class StrokePosition { Outside = 0, Center = 1, Inside = 2 };

// Colours are 0xAABBGGRR, as OBS's colour property gives them.
struct Params {
	// Corners, clockwise from the top left.
	float radius[4] = {0, 0, 0, 0};

	bool stroke = false;
	unsigned int strokeColor = 0xffffffff;
	float strokeWidth = 4;
	StrokePosition strokePosition = StrokePosition::Outside;

	bool shadow = false;
	unsigned int shadowColor = 0x99000000;
	float shadowDistance = 10;
	float shadowAngle = 135; // Degrees, where the light comes from: 90 is from above.
	float shadowSoftness = 20;
	float shadowSpread = 0;

	bool glow = false;
	unsigned int glowColor = 0xccffffff;
	float glowRadius = 20;
	float glowIntensity = 1; // 1 is the plain falloff; more fills it towards the shape, less fades it.

	bool innerGlow = false;
	unsigned int innerGlowColor = 0xccffffff;
	float innerGlowRadius = 20;
	float innerGlowIntensity = 1;

	// Gaussian blur of the source, before the corners and the effects. It stays inside the source:
	// it adds no room.
	bool blur = false;
	float blurRadius = 10;

	// Grow the source so the outer effects are not cut at its edges.
	bool expand = true;
};

// The stroke's extent outside and inside the shape's edge.
float strokeOutside(const Params &p);
float strokeInside(const Params &p);

// The shadow's offset in pixels, y downwards: away from the light.
void shadowOffset(const Params &p, float &dx, float &dy);

// How far from the shape the outer effects reach (stroke, glow, shadow before its offset), and how
// far inside it the inner ones do (stroke, inner glow). 0 when none.
float outsideReach(const Params &p);
float insideReach(const Params &p);

// The blur radius in use: 0 when the blur is off or too small to see.
float blurAmount(const Params &p);

// True when the filter changes nothing: it then lets the source through untouched.
bool isIdentity(const Params &p);

// The room to add on each side so that nothing is cut; zero when expand is off.
Padding padding(const Params &p);

} // namespace simpletools::style
