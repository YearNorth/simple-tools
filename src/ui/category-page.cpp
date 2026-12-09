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
	auto *outer = new QVBoxLayout(this);
	outer->setContentsMargins(0, 0, 0, 0);
	outer->setSpacing(8);
	// The title and, on the right, the x that goes back.
	auto *top = new QHBoxLayout;
	top->setContentsMargins(0, 0, 0, 0);
	auto *heading = new QLabel(title);
	heading->setObjectName("sectionTitle");
	top->addWidget(heading, 1);
	auto *close = look::iconButton(look::icon::clear, QString::fromUtf8(obs_module_text("Dock.Close")),
				       QStringLiteral("×"));
	connect(close, &QPushButton::clicked, this, [this] {
		if (onClose)
			onClose();
	});
	top->addWidget(close);
	outer->addLayout(top);
	grid_ = new QGridLayout;
	grid_->setContentsMargins(0, 0, 0, 0);
	grid_->setHorizontalSpacing(8);
	grid_->setVerticalSpacing(6);
	grid_->setColumnStretch(1, 1);
	outer->addLayout(grid_);
	outer->addStretch(1);
}

QLabel *CategoryPage::addRow(const QString &label, QWidget *field)
{
	auto *name = new QLabel(label);
	name->setObjectName("fieldLabel");
	grid_->addWidget(name, rows_, 0, Qt::AlignLeft | Qt::AlignVCenter);
	grid_->addWidget(field, rows_++, 1);
	name->setBuddy(field);
	return name;
}

void CategoryPage::addWide(QWidget *widget)
{
	grid_->addWidget(widget, rows_++, 0, 1, 2);
}

void CategoryPage::addSubtitle(const QString &label)
{
	auto *name = new QLabel(label);
	name->setObjectName("fieldLabel");
	grid_->addWidget(name, rows_++, 0, 1, 2);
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
	row->addWidget(picture);
	row->addWidget(name, 1);
	for (QLabel *l : button->findChildren<QLabel *>())
		l->setAttribute(Qt::WA_TransparentForMouseEvents);
	button->setMinimumWidth(row->sizeHint().width());
	button->setFixedHeight(26);
	return button;
}

} // namespace simpletools
