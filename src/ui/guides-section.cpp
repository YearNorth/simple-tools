// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "ui/guides-section.hpp"

#include "obs/preview-guides.hpp"
#include "ui/icons.hpp"
#include "ui/look.hpp"
#include "ui/category-page.hpp"

#include <obs-module.h>

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>

#include <algorithm>

namespace simpletools {

namespace {

QString text(const char *key)
{
	return QString::fromUtf8(obs_module_text(key));
}

// An icon that turns something on and off; its tooltip says what, and more when there is a tip.
QAbstractButton *toggle(const char *icon, const char *key, const char *tip = nullptr)
{
	QString description = text(key);
	if (tip)
		description += QStringLiteral("\n") + text(tip);
	return look::toggleButton(icon, description, text(key).left(1));
}

// Widgets kept together on the left of a row.
QWidget *group(std::initializer_list<QWidget *> widgets)
{
	auto *box = new QWidget;
	auto *row = new QHBoxLayout(box);
	row->setContentsMargins(0, 0, 0, 0);
	row->setSpacing(2);
	for (QWidget *w : widgets)
		row->addWidget(w);
	row->addStretch(1);
	return box;
}

} // namespace

GuidesSection::GuidesSection(QWidget *parent) : QWidget(parent)
{
	// The controls live in the Guides page (fill() puts them there); this widget keeps the logic
	// and is never shown itself.
	hide();

	show_ = toggle(look::icon::eye, "Dock.Guides.Show", "Dock.Guides.Show.Tip");
	ruler_ = toggle(icons::ruler, "Dock.Guides.Ruler", "Dock.Guides.Ruler.Tip");
	clear_ = look::iconButton(icons::clearGuides, text("Dock.Guides.Clear") + QStringLiteral("\n") +
							 text("Dock.Guides.Clear.Tip"),
				  QStringLiteral("×"));
	thirds_ = toggle(icons::thirds, "Dock.Guides.Thirds");
	center_ = toggle(icons::center, "Dock.Guides.Center");
	grid_ = toggle(icons::grid, "Dock.Guides.Grid");
	columns_ = new QSpinBox;
	columns_->setRange(1, 64);
	columns_->setValue(12);
	columns_->setToolTip(text("Dock.Guides.Columns"));
	columns_->setMaximumWidth(64);
	rows_ = new QSpinBox;
	rows_->setRange(1, 64);
	rows_->setValue(6);
	rows_->setToolTip(text("Dock.Guides.Rows"));
	rows_->setMaximumWidth(64);
	safe_ = toggle(icons::safe, "Dock.Guides.Safe", "Dock.Guides.Safe.Tip");
	snap_ = toggle(icons::magnet, "Dock.Guides.Snap", "Dock.Guides.Snap.Tip");
	rulerRow_ = group({ruler_, clear_});
	linesRow_ = group({thirds_, center_, safe_});
	gridRow_ = group({grid_, columns_, new QLabel(QStringLiteral("×")), rows_});

	unavailable_ = new QLabel(text("Dock.Guides.Unavailable"));
	unavailable_->setObjectName("muted");
	unavailable_->setWordWrap(true);
	unavailable_->hide();

	preview_ = new PreviewGuides(this);
	connect(preview_, &PreviewGuides::guidesEdited, this,
		[this](const std::vector<double> &vertical, const std::vector<double> &horizontal) {
			vertical_ = vertical;
			horizontal_ = horizontal;
			updateVisibility();
			apply();
			Q_EMIT changed();
		});

	const auto changedNow = [this] {
		updateVisibility();
		apply();
		Q_EMIT changed();
	};
	for (QAbstractButton *b : {show_, snap_})
		connect(b, &QAbstractButton::toggled, this, changedNow);
	// What is turned on is shown: Show comes on with it, so nothing is turned on unseen.
	for (QAbstractButton *b : {ruler_, thirds_, center_, grid_, safe_})
		connect(b, &QAbstractButton::toggled, this, [this, changedNow](bool on) {
			if (on && !show_->isChecked())
				show_->setChecked(true); // Its own signal brings the change.
			else
				changedNow();
		});
	for (QSpinBox *spin : {columns_, rows_})
		connect(spin, &QSpinBox::valueChanged, this, changedNow);
	connect(clear_, &QPushButton::clicked, this, [this, changedNow] {
		vertical_.clear();
		horizontal_.clear();
		changedNow();
	});
	updateVisibility();
	apply();
}

void GuidesSection::fill(CategoryPage *page)
{
	page->addRow(text("Dock.Guides.ShowShort"), show_);
	page->addRow(text("Dock.Guides.Ruler"), rulerRow_);
	page->addRow(text("Dock.Guides.Lines"), linesRow_);
	page->addRow(text("Dock.Guides.Grid"), gridRow_);
	page->addRow(text("Dock.Guides.SnapShort"), snap_);
	page->addWide(unavailable_);
}

void GuidesSection::attachPreview()
{
	const bool ok = preview_->attach();
	unavailable_->setVisible(!ok);
	apply();
}

void GuidesSection::detach()
{
	preview_->detach();
}

guides::Settings GuidesSection::settings() const
{
	guides::Settings s;
	s.show = show_->isChecked();
	s.ruler = ruler_->isChecked();
	s.grid = grid_->isChecked() ? guides::Grid::Cells : guides::Grid::Off;
	s.columns = columns_->value();
	s.rows = rows_->value();
	s.thirds = thirds_->isChecked();
	s.center = center_->isChecked();
	s.actionSafe = safe_->isChecked();
	s.titleSafe = safe_->isChecked();
	s.vertical = vertical_;
	s.horizontal = horizontal_;
	s.snap = snap_->isChecked();
	return s;
}

void GuidesSection::apply()
{
	preview_->setSettings(settings());
}

void GuidesSection::updateVisibility()
{
	columns_->setEnabled(grid_->isChecked());
	rows_->setEnabled(grid_->isChecked());
	clear_->setEnabled(!vertical_.empty() || !horizontal_.empty());
}

void GuidesSection::load(obs_data_t *d)
{
	if (!d)
		return;
	const QSignalBlocker a(show_), b(ruler_), c(thirds_), e(center_), f(grid_), g(columns_), h(rows_), i(safe_),
		j(snap_);
	show_->setChecked(obs_data_get_bool(d, "show"));
	ruler_->setChecked(obs_data_get_bool(d, "ruler"));
	// Earlier versions kept a grid by step too (1): it is a grid of cells now.
	grid_->setChecked(!obs_data_has_user_value(d, "grid") || obs_data_get_int(d, "grid") != 0);
	if (obs_data_has_user_value(d, "columns"))
		columns_->setValue(std::clamp((int)obs_data_get_int(d, "columns"), 1, 64));
	if (obs_data_has_user_value(d, "rows"))
		rows_->setValue(std::clamp((int)obs_data_get_int(d, "rows"), 1, 64));
	thirds_->setChecked(obs_data_get_bool(d, "thirds"));
	center_->setChecked(obs_data_get_bool(d, "center"));
	safe_->setChecked(obs_data_get_bool(d, "action_safe") || obs_data_get_bool(d, "title_safe"));
	vertical_ = guides::parseList(obs_data_get_string(d, "vertical"));
	horizontal_ = guides::parseList(obs_data_get_string(d, "horizontal"));
	snap_->setChecked(obs_data_get_bool(d, "snap"));
	updateVisibility();
	apply();
}

void GuidesSection::save(obs_data_t *d) const
{
	const guides::Settings s = settings();
	obs_data_set_bool(d, "show", s.show);
	obs_data_set_bool(d, "ruler", s.ruler);
	obs_data_set_int(d, "grid", (int)s.grid);
	obs_data_set_int(d, "columns", s.columns);
	obs_data_set_int(d, "rows", s.rows);
	obs_data_set_bool(d, "thirds", s.thirds);
	obs_data_set_bool(d, "center", s.center);
	obs_data_set_bool(d, "action_safe", s.actionSafe);
	obs_data_set_bool(d, "title_safe", s.titleSafe);
	obs_data_set_string(d, "vertical", guides::formatList(s.vertical).c_str());
	obs_data_set_string(d, "horizontal", guides::formatList(s.horizontal).c_str());
	obs_data_set_bool(d, "snap", s.snap);
}

} // namespace simpletools
