// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "ui/category-page.hpp"

#include "ui/look.hpp"

#include <obs-module.h>

#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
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

QPushButton *chipButton(const char *icon, const QString &label, const QString &description)
{
	auto *button = new QPushButton;
	button->setObjectName("chip");
	button->setToolTip(description);
	button->setAccessibleName(label);
	auto *row = new QHBoxLayout(button);
	row->setContentsMargins(6, 0, 6, 0);
	row->setSpacing(4);
	auto *picture = new QLabel;
	picture->setPixmap(look::lineIcon(icon).pixmap(16, 16));
	auto *name = new QLabel(label);
	// Its own colours: a label inside a button otherwise came out in the disabled grey.
	name->setStyleSheet(QStringLiteral("QLabel { color: #e9eaf0; } QLabel:disabled { color: #6e7180; }"));
	row->addWidget(picture);
	row->addWidget(name, 1);
	for (QLabel *l : button->findChildren<QLabel *>())
		l->setAttribute(Qt::WA_TransparentForMouseEvents);
	button->setMinimumWidth(row->sizeHint().width());
	button->setFixedHeight(26);
	return button;
}

} // namespace simpletools
