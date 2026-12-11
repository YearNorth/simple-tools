// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// One category of the panel, as a page that takes the whole panel: the settings, a label on the
// left of each row, and an x on the right of the first row that goes back to the categories. It stays open while
// the operator works in OBS.
#pragma once

#include <QFrame>

#include <functional>

class QGridLayout;
class QLabel;
class QPushButton;

namespace simpletools {

class CategoryPage : public QFrame {
public:
	CategoryPage(const QString &title, QWidget *parent = nullptr);

	// A row: a label and what it names. Returns the label.
	QLabel *addRow(const QString &label, QWidget *field);
	// A row across the whole width, without a label.
	void addWide(QWidget *widget);
	// A small label across the whole width, over the row that follows.
	void addSubtitle(const QString &label);

	// Called by the x and by Esc: the panel goes back to its categories.
	std::function<void()> onClose;

protected:
	void keyPressEvent(QKeyEvent *event) override;

private:
	int spanTo(int column) const;

	QGridLayout *grid_ = nullptr;
	QPushButton *close_ = nullptr;
	int rows_ = 0;
};

// The panel's category: a square icon button with its name beside it, which opens it too. The
// button goes to `button`.
QWidget *categoryRow(const char *icon, const QString &label, const QString &description, QPushButton **button);

} // namespace simpletools
