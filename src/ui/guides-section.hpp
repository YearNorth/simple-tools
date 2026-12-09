// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// The panel's Guides: what is drawn in OBS's preview (rulers, thirds, centre, a grid, the safe
// areas, the guides dragged from the rulers) and snap while an element is dragged. The drawing and
// the dragging are in src/obs/preview-guides.cpp.
#pragma once

#include "model/guides.hpp"

#include <obs.h>

#include <QWidget>

#include <vector>

class QAbstractButton;
class QLabel;
class QPushButton;
class QSpinBox;

namespace simpletools {

class CategoryPage;
class PreviewGuides;

class GuidesSection : public QWidget {
	Q_OBJECT

public:
	explicit GuidesSection(QWidget *parent = nullptr);

	// Starts the drawing in OBS's preview, once OBS's main window is complete.
	void attachPreview();
	void detach();
	// Puts the controls in the Guides page, a label on each row.
	void fill(CategoryPage *page);
	QAbstractButton *showButton() const { return show_; }

	// The choices in panel.json's "guides" object.
	void load(obs_data_t *data);
	void save(obs_data_t *data) const;

Q_SIGNALS:
	void changed();

private:
	guides::Settings settings() const;
	void apply();
	void updateVisibility();

	QAbstractButton *show_ = nullptr;
	QAbstractButton *ruler_ = nullptr;
	QPushButton *clear_ = nullptr;
	QAbstractButton *thirds_ = nullptr;
	QAbstractButton *center_ = nullptr;
	QAbstractButton *grid_ = nullptr;
	QSpinBox *columns_ = nullptr;
	QSpinBox *rows_ = nullptr;
	QAbstractButton *safe_ = nullptr;
	QAbstractButton *snap_ = nullptr;
	QWidget *rulerRow_ = nullptr;
	QWidget *linesRow_ = nullptr;
	QWidget *gridRow_ = nullptr;
	QLabel *unavailable_ = nullptr;
	PreviewGuides *preview_ = nullptr;
	// The guides dragged from the rulers, in canvas pixels.
	std::vector<double> vertical_;
	std::vector<double> horizontal_;
};

} // namespace simpletools
