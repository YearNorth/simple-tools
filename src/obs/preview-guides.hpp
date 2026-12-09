// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// Grid, guides and safe areas drawn in OBS's preview only, never in Program or in a recording;
// rulers beside the preview, which makes room for them, so they never hide part of it; guides
// dragged from the rulers and in the preview; snap while an element is dragged. OBS has no API for this: the preview
// is the widget named "preview" of OBS's main window, an OBSQTDisplay whose obs_display_t is its
// first member, and libobs lets a plugin add a drawing to a display. Where the canvas lies in the
// preview is computed as OBS does it (src/model/guides.hpp), from the preview's zoom, which OBS's
// widgets show. Checked against OBS 33.0.1; with an OBS whose major version was not checked the
// guides stay off. On OBS's UI thread, except draw().
#pragma once

#include "model/guides.hpp"
#include "obs/scene-items.hpp"

#include <obs.h>

#include <QMargins>
#include <QObject>
#include <QPointer>

#include <cstdint>
#include <mutex>
#include <unordered_map>
#include <vector>

class QComboBox;
class QGridLayout;
class QPainter;
class QLabel;
class QMouseEvent;
class QScrollBar;
class QTimer;
class QWidget;

namespace simpletools {

class PreviewGuides : public QObject {
	Q_OBJECT

public:
	explicit PreviewGuides(QObject *parent = nullptr);
	~PreviewGuides() override;

	// Finds OBS's preview and starts drawing; false when it is not there or not of a known kind.
	bool attach();
	// Stops drawing; call before OBS destroys its preview (OBS_FRONTEND_EVENT_EXIT).
	void detach();
	bool attached() const { return attached_; }

	void setSettings(const guides::Settings &settings);

Q_SIGNALS:
	// A guide was added, moved or taken away in the preview: the new lists, in canvas pixels.
	void guidesEdited(const std::vector<double> &vertical, const std::vector<double> &horizontal);

protected:
	bool eventFilter(QObject *watched, QEvent *event) override;

private Q_SLOTS:
	void onDisplayCreated();
	void onScalingChanged(float scale);

private:
	enum class Drag { None, NewVertical, NewHorizontal, Vertical, Horizontal };

	static void draw(void *param, uint32_t cx, uint32_t cy);
	void hook();
	void unhook();
	void readZoom();
	// The rulers: shown or not as the settings say, placed along the preview, painted.
	void showRulers();
	void placeRulers();
	void paintRuler(QPainter &painter, bool top);
	void recordPoses();
	// An element dragged by OBS, moved to the nearest line after each of OBS's moves.
	bool dragElement(QMouseEvent *event);
	void moveAndSnap(QMouseEvent *event, obs_source_t *scene);
	void endElementDrag();
	// Guides dragged from the rulers and in the preview. Each returns true when it took the event.
	bool pressGuide(QObject *from, QMouseEvent *event);
	bool moveGuide(QMouseEvent *event);
	bool releaseGuide(QMouseEvent *event);
	void hover(QMouseEvent *event);
	// The pointer in the preview's display pixels (negative over the rulers) and on the canvas.
	void locate(QMouseEvent *event, double &px, double &py, double &canvasX, double &canvasY) const;
	// The boxes of the scene's visible elements, not those in `skip`: their content boxes.
	std::vector<align::Rect> otherBoxes(const std::vector<const void *> &skip) const;

	QPointer<QWidget> preview_;
	QPointer<QComboBox> scalingMode_;
	QPointer<QLabel> scalePercent_;
	QPointer<QScrollBar> scrollX_;
	QPointer<QScrollBar> scrollY_;
	QPointer<QWidget> topRuler_;
	QPointer<QWidget> leftRuler_;
	QPointer<QGridLayout> grid_;   // OBS's layout around the preview, given room for the rulers.
	QMargins gridMargins_;         // Its margins before.
	bool rulersShown_ = false;
	guides::View paintedView_;     // Where the canvas was when the rulers were painted.
	QTimer *zoomPoll_ = nullptr;
	obs_display_t *display_ = nullptr; // The display the drawing is added to.
	bool attached_ = false;
	float signalledScale_ = 0; // From the preview's scalingChanged; 0 until it is sent.
	bool cursorSet_ = false;   // The preview shows our cursor over a guide.

	// Where each item of the edited scene was when the mouse went down: a drag is a change of
	// position without a change of size or rotation. The pointers are compared, never followed.
	struct Pose {
		double x, y, sx, sy, rot;
	};
	std::unordered_map<const void *, Pose> pressed_;
	// The element drag being snapped: the lines found at its first move, the elements moved and
	// how far, taken back before OBS's next move.
	bool elementDrag_ = false;
	bool linesFound_ = false;
	guides::Lines dragLines_;
	std::vector<sceneitems::Element> shifted_;
	align::Move applied_{};

	// A guide being dragged: what it is, which one, and what it may snap to.
	Drag drag_ = Drag::None;
	int dragIndex_ = -1;
	std::vector<double> dragTargets_;

	// Shared with draw() on the graphics thread.
	mutable std::mutex lock_;
	guides::Settings settings_;
	bool fixed_ = false;
	double scale_ = 1;
	double scrollXValue_ = 0;
	double scrollYValue_ = 0;
	double ratio_ = 1;     // Display pixels per screen point.
	guides::View view_;    // Where draw() last put the canvas.
	bool dragShown_ = false; // A dragged guide to draw...
	bool dragVertical_ = false;
	double dragValue_ = 0;   // ...at this canvas position...
	bool dragAway_ = false;  // ...or taken away when released here.
	int dragHidden_ = -1;    // The guide being moved, not drawn at its old place.
};

} // namespace simpletools
