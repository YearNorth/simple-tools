// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "ui/category-page.hpp"

#include "ui/look.hpp"

#include <obs-module.h>

#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPushButton>
#include <QVBoxLayout>

namespace simpletools {

CategoryPage::CategoryPage(const QString &title, QWidget *parent) : QFrame(parent)
{
	// No title on the page: the button that opened it already said which it is. The title stays
	// for screen readers.
	setAccessibleName(title);
	auto *outer = new QVBoxLayout(this);
	outer->setContentsMargins(0, 0, 0, 0);
	outer->setSpacing(0);
	grid_ = new QGridLayout;
	grid_->setContentsMargins(0, 0, 0, 0);
	grid_->setHorizontalSpacing(8);
	grid_->setVerticalSpacing(6);
	grid_->setColumnStretch(1, 1);
	// The x that goes back, on the right of the first row.
	close_ = look::iconButton(look::icon::clear, QString::fromUtf8(obs_module_text("Dock.Close")),
				  QStringLiteral("×"));
	connect(close_, &QPushButton::clicked, this, [this] {
		if (onClose)
			onClose();
	});
	grid_->addWidget(close_, 0, 2, Qt::AlignRight | Qt::AlignTop);
	outer->addLayout(grid_);
	outer->addStretch(1);
}

// The first row leaves the last column to the x; the others take it.
int CategoryPage::spanTo(int column) const
{
	return (rows_ == 0 ? 2 : 3) - column;
}

QLabel *CategoryPage::addRow(const QString &label, QWidget *field)
{
	auto *name = new QLabel(label);
	name->setObjectName("fieldLabel");
	grid_->addWidget(name, rows_, 0, Qt::AlignLeft | Qt::AlignVCenter);
	// A field that cannot widen (a lone icon button) goes on the left: placed without alignment it
	// would cap its column, and the grid would hand the spare width to the labels instead.
	const bool fixedWidth = field->minimumWidth() == field->maximumWidth() ||
				!(field->sizePolicy().horizontalPolicy() & QSizePolicy::GrowFlag);
	if (fixedWidth)
		grid_->addWidget(field, rows_, 1, 1, spanTo(1), Qt::AlignLeft | Qt::AlignVCenter);
	else
		grid_->addWidget(field, rows_, 1, 1, spanTo(1));
	rows_++;
	name->setBuddy(field);
	return name;
}

void CategoryPage::addWide(QWidget *widget)
{
	grid_->addWidget(widget, rows_, 0, 1, spanTo(0));
	rows_++;
}

void CategoryPage::addSubtitle(const QString &label)
{
	auto *name = new QLabel(label);
	name->setObjectName("fieldLabel");
	grid_->addWidget(name, rows_, 0, 1, spanTo(0));
	rows_++;
}

void CategoryPage::keyPressEvent(QKeyEvent *event)
{
	if (event->key() == Qt::Key_Escape && onClose) {
		onClose();
		return;
	}
	QFrame::keyPressEvent(event);
}

namespace {
// Clicking the name does what its button does.
class ClickToButton : public QObject {
public:
	ClickToButton(QPushButton *button, QObject *parent) : QObject(parent), button_(button) {}

protected:
	// Like a button: a left press on the name, then letting go over it.
	bool eventFilter(QObject *watched, QEvent *event) override
	{
		if (event->type() == QEvent::MouseButtonPress) {
			pressed_ = static_cast<QMouseEvent *>(event)->button() == Qt::LeftButton;
			return pressed_;
		}
		if (event->type() == QEvent::MouseButtonRelease) {
			auto *mouse = static_cast<QMouseEvent *>(event);
			const bool click = pressed_ && mouse->button() == Qt::LeftButton &&
					   static_cast<QWidget *>(watched)->rect().contains(mouse->position().toPoint());
			pressed_ = false;
			if (click && button_->isEnabled())
				button_->click();
			return click;
		}
		return false;
	}

private:
	QPushButton *button_;
	bool pressed_ = false;
};
} // namespace

QWidget *categoryRow(const char *icon, const QString &label, const QString &description, QPushButton **button)
{
	auto *row = new QWidget;
	auto *layout = new QHBoxLayout(row);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(6);
	QPushButton *b = look::iconButton(icon, description, label.left(1));
	auto *name = new QLabel(label);
	name->setToolTip(description);
	// As bright as the icons, not grey as if off.
	name->setStyleSheet(QStringLiteral("QLabel { color: #e9eaf0; }"));
	name->setCursor(Qt::PointingHandCursor);
	name->installEventFilter(new ClickToButton(b, name));
	layout->addWidget(b);
	layout->addWidget(name, 1);
	if (button)
		*button = b;
	return row;
}

} // namespace simpletools
