// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "model/style.hpp"

#include <algorithm>
#include <cmath>

namespace simpletools::style {

namespace {
constexpr float kPi = 3.14159265358979f;

bool visible(unsigned int color)
{
	return (color >> 24) != 0;
}

int room(float reach)
{
	// One more pixel for the antialiased edge of the outermost effect.
	// A thousandth of a pixel less: cos(90°) is not exactly zero in floats.
	return reach > 0.001f ? (int)std::ceil(reach - 0.001f) + 1 : 0;
}
} // namespace

float strokeOutside(const Params &p)
{
	if (!p.stroke || p.strokeWidth <= 0.0f || !visible(p.strokeColor))
		return 0.0f;
	switch (p.strokePosition) {
	case StrokePosition::Outside:
		return p.strokeWidth;
	case StrokePosition::Center:
		return p.strokeWidth * 0.5f;
	case StrokePosition::Inside:
		return 0.0f;
	}
	return 0.0f;
}

float strokeInside(const Params &p)
{
	if (!p.stroke || p.strokeWidth <= 0.0f || !visible(p.strokeColor))
		return 0.0f;
	switch (p.strokePosition) {
	case StrokePosition::Outside:
		return 0.0f;
	case StrokePosition::Center:
		return p.strokeWidth * 0.5f;
	case StrokePosition::Inside:
		return p.strokeWidth;
	}
	return 0.0f;
}

void shadowOffset(const Params &p, float &dx, float &dy)
{
	// The light comes from the angle (counter-clockwise, 0 from the right, 90 from above, as in
	// Photoshop): the shadow falls the other way. Screen y grows downwards.
	const float a = p.shadowAngle * kPi / 180.0f;
	dx = -std::cos(a) * p.shadowDistance;
	dy = std::sin(a) * p.shadowDistance;
}

float outsideReach(const Params &p)
{
	float reach = strokeOutside(p);
	if (p.glow && p.glowRadius > 0.0f && p.glowIntensity > 0.0f && visible(p.glowColor))
		reach = std::max(reach, p.glowRadius);
	if (p.shadow && visible(p.shadowColor))
		reach = std::max(reach, std::max(0.0f, p.shadowSpread) + std::max(0.0f, p.shadowSoftness));
	return reach;
}

float insideReach(const Params &p)
{
	float reach = strokeInside(p);
	if (p.innerGlow && p.innerGlowRadius > 0.0f && p.innerGlowIntensity > 0.0f && visible(p.innerGlowColor))
		reach = std::max(reach, p.innerGlowRadius);
	return reach;
}

float blurAmount(const Params &p)
{
	return p.blur && p.blurRadius >= 0.5f ? p.blurRadius : 0.0f;
}

bool isIdentity(const Params &p)
{
	const bool corners = p.radius[0] > 0.0f || p.radius[1] > 0.0f || p.radius[2] > 0.0f || p.radius[3] > 0.0f;
	const bool shadow = p.shadow && visible(p.shadowColor);
	return !corners && !shadow && blurAmount(p) <= 0.0f && outsideReach(p) <= 0.0f && insideReach(p) <= 0.0f;
}

Padding padding(const Params &p)
{
	if (!p.expand)
		return {};
	const float around = std::max(strokeOutside(p), p.glow && p.glowIntensity > 0.0f && visible(p.glowColor) ? p.glowRadius : 0.0f);
	float left = around, top = around, right = around, bottom = around;
	if (p.shadow && visible(p.shadowColor)) {
		float dx, dy;
		shadowOffset(p, dx, dy);
		// A shadow with no softness and no spread is still the shape, moved by the offset.
		const float extent = std::max(0.0f, p.shadowSpread) + std::max(0.0f, p.shadowSoftness);
		left = std::max(left, extent - dx);
		right = std::max(right, extent + dx);
		top = std::max(top, extent - dy);
		bottom = std::max(bottom, extent + dy);
	}
	return {room(left), room(top), room(right), room(bottom)};
}

} // namespace simpletools::style
