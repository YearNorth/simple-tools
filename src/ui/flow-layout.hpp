// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// A layout that puts its items left to right and starts a new line when the next one does not fit:
// rows of icon buttons wrap in a narrow panel instead of widening it.
#pragma once

#include <QLayout>
#include <QList>

namespace simpletools {

class FlowLayout : public QLayout {
public:
	explicit FlowLayout(QWidget *parent = nullptr, int spacing = 4, int lineSpacing = 4);
	~FlowLayout() override;

	void addItem(QLayoutItem *item) override;
	int count() const override;
	QLayoutItem *itemAt(int index) const override;
	QLayoutItem *takeAt(int index) override;
	Qt::Orientations expandingDirections() const override;
	bool hasHeightForWidth() const override;
	int heightForWidth(int width) const override;
	QSize minimumSize() const override;
	QSize sizeHint() const override;
	void setGeometry(const QRect &rect) override;

private:
	// Lays the items out in rect (only measuring when apply is false); returns the height used.
	int place(const QRect &rect, bool apply) const;

	QList<QLayoutItem *> items_;
	int spacing_;
	int lineSpacing_;
};

} // namespace simpletools
