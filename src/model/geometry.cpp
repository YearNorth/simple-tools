// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "model/geometry.hpp"

#include <algorithm>
#include <cmath>

namespace simpletools::geometry {

namespace {
constexpr double kPi = 3.14159265358979323846;

// add_alignment in obs-scene.c, with its integer halves.
void addAlignment(Vec &v, uint32_t alignment, int cx, int cy)
{
	if (alignment & align::right)
		v.x += (float)cx;
	else if ((alignment & align::left) == 0)
		v.x += (float)(cx / 2);
	if (alignment & align::bottom)
		v.y += (float)cy;
	else if ((alignment & align::top) == 0)
		v.y += (float)(cy / 2);
}

uint32_t cropped(uint32_t size, int a, int b)
{
	const uint32_t crop = (uint32_t)(a + b);
	return crop > size ? 2 : size - crop;
}

// The scale OBS draws the source with and the origin it subtracts, as in update_item_transform.
void layout(const Item &item, uint32_t width, uint32_t height, Vec &scale, Vec &origin)
{
	uint32_t cx = cropped(width, item.cropLeft, item.cropRight);
	uint32_t cy = cropped(height, item.cropTop, item.cropBottom);
	scale = item.scale;
	origin = {};
	if (item.bounds != Bounds::None) {
		// calculate_bounds_data
		const Vec bounds = item.boundsSize;
		const float w = (float)cx * std::fabs((float)scale.x);
		const float h = (float)cy * std::fabs((float)scale.y);
		const float itemAspect = w / h;
		const float boundsAspect = (float)(bounds.x / bounds.y);
		Bounds type = item.bounds;
		if (type == Bounds::MaxOnly && (w > bounds.x || h > bounds.y))
			type = Bounds::ScaleInner;
		if (type == Bounds::ScaleInner || type == Bounds::ScaleOuter) {
			bool useWidth = boundsAspect < itemAspect;
			if (item.bounds == Bounds::ScaleOuter)
				useWidth = !useWidth;
			const float mul = useWidth ? (float)bounds.x / w : (float)bounds.y / h;
			scale.x *= mul;
			scale.y *= mul;
		} else if (type == Bounds::ScaleToWidth) {
			scale.x *= bounds.x / w;
			scale.y *= bounds.x / w;
		} else if (type == Bounds::ScaleToHeight) {
			scale.x *= bounds.y / h;
			scale.y *= bounds.y / h;
		} else if (type == Bounds::Stretch) {
			scale.x = std::copysign(bounds.x / (float)cx, scale.x);
			scale.y = std::copysign(bounds.y / (float)cy, scale.y);
		}
		const float sw = (float)cx * (float)scale.x;
		const float sh = (float)cy * (float)scale.y;
		const float widthDiff = (float)bounds.x - std::fabs(sw);
		const float heightDiff = (float)bounds.y - std::fabs(sh);
		cx = (uint32_t)bounds.x;
		cy = (uint32_t)bounds.y;
		addAlignment(origin, item.boundsAlignment, (int)-widthDiff, (int)-heightDiff);
	} else {
		cx = (uint32_t)((float)cx * (float)scale.x);
		cy = (uint32_t)((float)cy * (float)scale.y);
	}
	addAlignment(origin, item.alignment, (int)cx, (int)cy);
}
} // namespace

Vec mapPoint(const Item &item, uint32_t width, uint32_t height, Vec point)
{
	Vec scale, origin;
	layout(item, width, height, scale, origin);
	// draw_transform: scale, minus the origin, rotate, plus the position.
	const double x = (point.x - item.cropLeft) * scale.x - origin.x;
	const double y = (point.y - item.cropTop) * scale.y - origin.y;
	const double a = item.rot * kPi / 180.0;
	const double c = std::cos(a), s = std::sin(a);
	return {x * c - y * s + item.pos.x, x * s + y * c + item.pos.y};
}

Item keepContentInPlace(const Item &item, uint32_t width, uint32_t height, const style::Padding &from,
			const style::Padding &to)
{
	if (from == to)
		return item;
	const int growX = (to.left + to.right) - (from.left + from.right);
	const int growY = (to.top + to.bottom) - (from.top + from.bottom);
	const uint32_t newWidth = (uint32_t)std::max<long long>(1, (long long)width + growX);
	const uint32_t newHeight = (uint32_t)std::max<long long>(1, (long long)height + growY);

	Item result = item;
	if (item.bounds != Bounds::None) {
		// The bounds take the extra room at the content's current scale, so the content keeps it.
		Vec scale, origin;
		layout(item, width, height, scale, origin);
		result.boundsSize.x = std::max(1.0, item.boundsSize.x + growX * std::fabs(scale.x));
		result.boundsSize.y = std::max(1.0, item.boundsSize.y + growY * std::fabs(scale.y));
	}
	const Vec before = mapPoint(item, width, height, {(double)from.left, (double)from.top});
	const Vec after = mapPoint(result, newWidth, newHeight, {(double)to.left, (double)to.top});
	result.pos.x += before.x - after.x;
	result.pos.y += before.y - after.y;
	return result;
}

Item scaleAround(const Item &item, uint32_t width, uint32_t height, Vec point, double factor)
{
	Item result = item;
	result.scale.x *= factor;
	result.scale.y *= factor;
	if (item.bounds != Bounds::None) {
		result.boundsSize.x = std::max(1.0, item.boundsSize.x * factor);
		result.boundsSize.y = std::max(1.0, item.boundsSize.y * factor);
	}
	const Vec before = mapPoint(item, width, height, point);
	const Vec after = mapPoint(result, width, height, point);
	result.pos.x += before.x - after.x;
	result.pos.y += before.y - after.y;
	return result;
}

} // namespace simpletools::geometry
