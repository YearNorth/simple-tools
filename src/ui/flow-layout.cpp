// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "ui/flow-layout.hpp"

#include <QWidget>

#include <algorithm>

namespace simpletools {

FlowLayout::FlowLayout(QWidget *parent, int spacing, int lineSpacing)
	: QLayout(parent), spacing_(spacing), lineSpacing_(lineSpacing)
{
	setContentsMargins(0, 0, 0, 0);
}

FlowLayout::~FlowLayout()
{
	while (QLayoutItem *item = takeAt(0))
		delete item;
}

void FlowLayout::addItem(QLayoutItem *item)
{
	items_.append(item);
}

int FlowLayout::count() const
{
	return (int)items_.size();
}

QLayoutItem *FlowLayout::itemAt(int index) const
{
	return index >= 0 && index < items_.size() ? items_[index] : nullptr;
}

QLayoutItem *FlowLayout::takeAt(int index)
{
	return index >= 0 && index < items_.size() ? items_.takeAt(index) : nullptr;
}

Qt::Orientations FlowLayout::expandingDirections() const
{
	return {};
}

bool FlowLayout::hasHeightForWidth() const
{
	return true;
}

int FlowLayout::heightForWidth(int width) const
{
	return place(QRect(0, 0, width, 0), false);
}

QSize FlowLayout::minimumSize() const
{
	// As narrow as the widest item: everything else goes onto more lines.
	QSize size;
	for (const QLayoutItem *item : items_)
		if (!item->isEmpty())
			size = size.expandedTo(item->minimumSize());
	const QMargins m = contentsMargins();
	return size + QSize(m.left() + m.right(), m.top() + m.bottom());
}

QSize FlowLayout::sizeHint() const
{
	// One line, as wide as all the items together.
	int width = 0, height = 0, shown = 0;
	for (const QLayoutItem *item : items_) {
		if (item->isEmpty())
			continue;
		const QSize s = item->sizeHint();
		width += s.width() + (shown++ ? spacing_ : 0);
		height = std::max(height, s.height());
	}
	const QMargins m = contentsMargins();
	return QSize(width + m.left() + m.right(), height + m.top() + m.bottom());
}

void FlowLayout::setGeometry(const QRect &rect)
{
	QLayout::setGeometry(rect);
	place(rect, true);
}

int FlowLayout::place(const QRect &rect, bool apply) const
{
	const QMargins m = contentsMargins();
	const QRect area = rect.adjusted(m.left(), m.top(), -m.right(), -m.bottom());
	int x = area.x(), y = area.y(), lineHeight = 0;
	for (QLayoutItem *item : items_) {
		if (item->isEmpty())
			continue;
		const QSize s = item->sizeHint();
		if (x > area.x() && x + s.width() > area.right() + 1) {
			x = area.x();
			y += lineHeight + lineSpacing_;
			lineHeight = 0;
		}
		if (apply)
			item->setGeometry(QRect(QPoint(x, y), s));
		x += s.width() + spacing_;
		lineHeight = std::max(lineHeight, s.height());
	}
	return y + lineHeight - rect.y() + m.bottom();
}

} // namespace simpletools
