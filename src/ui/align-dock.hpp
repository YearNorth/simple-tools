// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// The SimpleTools panel, on the elements selected in the scene being edited (the Preview's in
// Studio Mode): align, distribute, arrange in a layout, give the same size, crop to proportions,
// copy and paste a style
// or a transform, and show guides and a grid in the preview, with snap. Each command is one step
// of OBS's undo. The panel's choices are kept in plugin_config/simple-tools/panel.json.
#pragma once

#include "model/align.hpp"
#include "model/arrange.hpp"
#include "obs/scene-items.hpp"

#include <QWidget>

#include <optional>
#include <string>
#include <vector>

class QButtonGroup;
class QLabel;
class QPushButton;
class QSpinBox;
class QScrollArea;
class QStackedWidget;
class QTimer;

namespace simpletools {

class GuidesSection;

class AlignDock : public QWidget {
	Q_OBJECT

public:
	explicit AlignDock(QWidget *parent = nullptr);
	void shutdown();
	// Starts the guides in OBS's preview, once OBS's main window is complete.
	void attachPreview();

private:
	enum class Reference { Canvas, Selection, Margins };

	void refresh();
	void align(align::Edge edge, const QString &action);
	void distribute(align::Axis axis, const QString &action);
	void arrange(arrange::Layout layout, const QString &action);
	void matchSize(align::Axis axis, const QString &action);
	// ratio: width / height; 0 takes the crop away.
	void cropTo(double ratio, const QString &action);
	void copyStyle();
	void pasteStyle();
	void copyTransform();
	void pasteTransform();
	bool eventFilter(QObject *watched, QEvent *event) override;
	void showAbout();
	void load();
	void save() const;
	void updateVisibility();
	void note(const QString &message);
	Reference reference() const;
	align::Rect canvas() const;
	// The measured box of each element.
	std::vector<align::Rect> boxes(const std::vector<sceneitems::Element> &elements) const;
	// The sources of the selected elements, each once (not referenced).
	static std::vector<obs_source_t *> sources(const std::vector<sceneitems::Element> &elements);

	QScrollArea *scroll_ = nullptr;
	QStackedWidget *stack_ = nullptr;
	QButtonGroup *reference_ = nullptr;
	QLabel *referenceName_ = nullptr;
	QLabel *marginLabel_ = nullptr;
	QSpinBox *margin_ = nullptr;
	QSpinBox *gap_ = nullptr;
	QLabel *status_ = nullptr;
	QLabel *note_ = nullptr;
	GuidesSection *guides_ = nullptr;
	QList<QPushButton *> alignButtons_;
	QList<QPushButton *> distributeButtons_;
	QList<QPushButton *> arrangeButtons_;
	QList<QPushButton *> sizeButtons_;
	QList<QPushButton *> cropButtons_;
	QPushButton *copyButton_ = nullptr;
	QPushButton *pasteButton_ = nullptr;
	QPushButton *copyTransformButton_ = nullptr;
	QPushButton *pasteTransformButton_ = nullptr;
	QTimer *poll_ = nullptr;
	QTimer *noteTimer_ = nullptr;
	std::string copied_; // The copied style, JSON; empty until something is copied.
	std::optional<sceneitems::Transform> copiedTransform_;
	bool loading_ = false;
};

} // namespace simpletools
