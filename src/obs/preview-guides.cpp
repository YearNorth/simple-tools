// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "obs/preview-guides.hpp"

#include "obs/scene-items.hpp"

#include <obs-frontend-api.h>
#include <obs-module.h>

#include <QComboBox>
#include <QEvent>
#include <QGridLayout>
#include <QLabel>
#include <QMainWindow>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QTimer>
#include <QWidget>

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>

namespace simpletools {

namespace {

// OBSQTDisplay (frontend/widgets/OBSQTDisplay.hpp in OBS) begins with its OBSDisplay, a wrapper
// holding only the obs_display_t pointer, right after the QWidget: what its inline GetDisplay()
// reads. Built against the Qt OBS uses, so QWidget has the same size here.
struct DisplayLayout : QWidget {
	obs_display_t *display;
};
static_assert(sizeof(DisplayLayout) == sizeof(QWidget) + sizeof(void *), "OBSQTDisplay layout");

obs_display_t *displayOf(QWidget *preview)
{
	return preview ? reinterpret_cast<DisplayLayout *>(preview)->display : nullptr;
}

// The OBS versions whose preview was checked (layout, border, zoom and scrolling).
bool knownObs()
{
	const uint32_t version = obs_get_version();
	const uint32_t major = version >> 24;
	return major >= 31 && major <= 33;
}

// Colours from brand-tokens.json, as 0xAABBGGRR. The accent, #4c7fe0: guides solid, the grid
// faint, a guide being dragged full, one about to be taken away faded.
constexpr uint32_t kGuideColor = 0xe6e07f4c;
constexpr uint32_t kGridColor = 0x59e07f4c;
constexpr uint32_t kDragColor = 0xffe07f4c;
constexpr uint32_t kAwayColor = 0x66e07f4c;
// Safe areas in the warning amber, #ffb020.
constexpr uint32_t kSafeColor = 0xcc20b0ff;
// Rulers: the panel's list background #1c1d23, the canvas's span in surface #2d2f37, the line
// #3f424e, marks and digits in muted #a0a3b4, the user's guides in the accent.
const QColor kRulerColor(0x1c, 0x1d, 0x23);
const QColor kRulerCanvasColor(0x2d, 0x2f, 0x37);
const QColor kRulerLineColor(0x3f, 0x42, 0x4e);
const QColor kRulerMarkColor(0xa0, 0xa3, 0xb4);
const QColor kRulerGuideColor(0x4c, 0x7f, 0xe0);

// In screen points.
constexpr int kRulerPoints = 18;
constexpr double kLabelSpacingPoints = 64;
constexpr double kGrabPoints = 4; // How near a guide the pointer grabs it.

// A ruler: a strip beside OBS's preview, painted by PreviewGuides.
class RulerBar : public QWidget {
public:
	explicit RulerBar(QWidget *parent) : QWidget(parent) { setAttribute(Qt::WA_OpaquePaintEvent); }
	std::function<void(QPainter &)> paint;

protected:
	void paintEvent(QPaintEvent *) override
	{
		QPainter painter(this);
		if (paint)
			paint(painter);
	}
};

// The layout, at any depth under `layout`, that holds `widget`.
QGridLayout *gridHolding(QLayout *layout, QWidget *widget)
{
	if (!layout)
		return nullptr;
	auto *grid = qobject_cast<QGridLayout *>(layout);
	if (grid && grid->indexOf(widget) >= 0)
		return grid;
	for (int i = 0; i < layout->count(); i++)
		if (QGridLayout *found = gridHolding(layout->itemAt(i)->layout(), widget))
			return found;
	return nullptr;
}

void fill(gs_effect_t *solid, uint32_t color, float x, float y, float w, float h)
{
	vec4 c;
	vec4_from_rgba(&c, color);
	gs_effect_set_vec4(gs_effect_get_param_by_name(solid, "color"), &c);
	gs_matrix_push();
	gs_matrix_translate3f(x, y, 0.0f);
	while (gs_effect_loop(solid, "Solid"))
		gs_draw_sprite(nullptr, 0, (uint32_t)std::max(1.0f, w), (uint32_t)std::max(1.0f, h));
	gs_matrix_pop();
}

void outline(gs_effect_t *solid, uint32_t color, float x, float y, float w, float h)
{
	fill(solid, color, x, y, w, 1.0f);
	fill(solid, color, x, y + h - 1.0f, w, 1.0f);
	fill(solid, color, x, y, 1.0f, h);
	fill(solid, color, x + w - 1.0f, y, 1.0f, h);
}

bool poseItem(obs_scene_t *, obs_sceneitem_t *item, void *param)
{
	auto *out = static_cast<std::unordered_map<const void *, std::array<double, 5>> *>(param);
	vec2 pos, scale;
	obs_sceneitem_get_pos(item, &pos);
	obs_sceneitem_get_scale(item, &scale);
	(*out)[item] = {pos.x, pos.y, scale.x, scale.y, obs_sceneitem_get_rot(item)};
	if (obs_sceneitem_is_group(item))
		obs_sceneitem_group_enum_items(item, poseItem, param);
	return true;
}

} // namespace

PreviewGuides::PreviewGuides(QObject *parent) : QObject(parent)
{
	zoomPoll_ = new QTimer(this);
	zoomPoll_->setInterval(100);
	connect(zoomPoll_, &QTimer::timeout, this, &PreviewGuides::readZoom);
}

PreviewGuides::~PreviewGuides()
{
	detach();
}

bool PreviewGuides::attach()
{
	if (attached_)
		return true;
	if (!knownObs()) {
		blog(LOG_WARNING, "[simple-tools] guides off: the preview of OBS %s was not checked",
		     obs_get_version_string());
		return false;
	}
	auto *main = static_cast<QMainWindow *>(obs_frontend_get_main_window());
	QWidget *preview = main ? main->findChild<QWidget *>(QStringLiteral("preview")) : nullptr;
	if (!preview || !preview->inherits("OBSQTDisplay")) {
		blog(LOG_WARNING, "[simple-tools] guides off: OBS's preview was not found");
		return false;
	}
	preview_ = preview;
	scalingMode_ = main->findChild<QComboBox *>(QStringLiteral("previewScalingMode"));
	scalePercent_ = main->findChild<QLabel *>(QStringLiteral("previewScalePercent"));
	scrollX_ = main->findChild<QScrollBar *>(QStringLiteral("previewXScrollBar"));
	scrollY_ = main->findChild<QScrollBar *>(QStringLiteral("previewYScrollBar"));
	// By name, without OBS's headers: the display comes again after a change of screen, and the
	// zoom is told each time it changes.
	connect(preview, SIGNAL(DisplayCreated(OBSQTDisplay *)), this, SLOT(onDisplayCreated()));
	connect(preview, SIGNAL(scalingChanged(float)), this, SLOT(onScalingChanged(float)));
	preview->installEventFilter(this);
	// The rulers go beside the preview, in room taken from it, never over it.
	grid_ = preview->parentWidget() ? gridHolding(preview->parentWidget()->layout(), preview) : nullptr;
	if (grid_) {
		gridMargins_ = grid_->contentsMargins();
		auto *top = new RulerBar(preview->parentWidget());
		top->paint = [this](QPainter &p) { paintRuler(p, true); };
		top->setCursor(Qt::SplitVCursor);
		auto *left = new RulerBar(preview->parentWidget());
		left->paint = [this](QPainter &p) { paintRuler(p, false); };
		left->setCursor(Qt::SplitHCursor);
		for (QWidget *ruler : {(QWidget *)top, (QWidget *)left}) {
			ruler->hide();
			ruler->installEventFilter(this);
		}
		topRuler_ = top;
		leftRuler_ = left;
	} else {
		blog(LOG_WARNING, "[simple-tools] rulers off: the layout around OBS's preview was not found");
	}
	attached_ = true;
	readZoom();
	showRulers();
	hook();
	zoomPoll_->start();
	blog(LOG_INFO, "[simple-tools] guides attached to OBS's preview");
	return true;
}

void PreviewGuides::detach()
{
	if (!attached_)
		return;
	zoomPoll_->stop();
	unhook();
	if (preview_) {
		preview_->removeEventFilter(this);
		disconnect(preview_, nullptr, this, nullptr);
		if (cursorSet_)
			preview_->unsetCursor();
	}
	cursorSet_ = false;
	drag_ = Drag::None;
	endElementDrag();
	attached_ = false;
	if (grid_ && rulersShown_)
		grid_->setContentsMargins(gridMargins_);
	rulersShown_ = false;
	delete topRuler_.data();
	delete leftRuler_.data();
}

void PreviewGuides::hook()
{
	obs_display_t *display = displayOf(preview_);
	if (display == display_)
		return;
	unhook();
	if (display) {
		obs_display_add_draw_callback(display, draw, this);
		display_ = display;
	}
}

void PreviewGuides::unhook()
{
	// Only from the display still there: a display OBS destroyed took the drawing with it.
	if (display_ && preview_ && displayOf(preview_) == display_)
		obs_display_remove_draw_callback(display_, draw, this);
	display_ = nullptr;
}

void PreviewGuides::onDisplayCreated()
{
	display_ = nullptr; // The old one is gone.
	hook();
}

void PreviewGuides::onScalingChanged(float scale)
{
	signalledScale_ = scale;
	readZoom();
}

void PreviewGuides::readZoom()
{
	if (!preview_)
		return;
	hook(); // The display can be made late, when the preview is first shown.
	// OBS's combo shows Window (0) unless the preview is zoomed or at the canvas or output size.
	const bool fixed = scalingMode_ && scalingMode_->currentIndex() != 0;
	double scale = signalledScale_;
	if (scale <= 0 && scalePercent_) {
		// Before the first signal: the percentage OBS shows, rounded.
		const QString digits = scalePercent_->text().remove(QLatin1Char('%')).trimmed();
		scale = digits.toDouble() / 100.0;
	}
	const double ratio = preview_->devicePixelRatioF();
	guides::View view;
	{
		std::lock_guard<std::mutex> guard(lock_);
		ratio_ = ratio;
		fixed_ = fixed;
		if (scale > 0)
			scale_ = scale;
		// OBS's scrolling offset is minus the scroll bar's value (OBSBasicPreview::xScrollBarChanged).
		scrollXValue_ = scrollX_ ? -scrollX_->value() : 0;
		scrollYValue_ = scrollY_ ? -scrollY_->value() : 0;
		view = view_;
	}
	// The rulers follow the canvas when OBS zooms or scrolls.
	if (rulersShown_ && (view.x != paintedView_.x || view.y != paintedView_.y || view.scale != paintedView_.scale)) {
		topRuler_->update();
		leftRuler_->update();
	}
}

void PreviewGuides::setSettings(const guides::Settings &settings)
{
	{
		std::lock_guard<std::mutex> guard(lock_);
		settings_ = settings;
	}
	showRulers();
	if (rulersShown_) {
		topRuler_->update();
		leftRuler_->update();
	}
}

void PreviewGuides::showRulers()
{
	bool wanted;
	{
		std::lock_guard<std::mutex> guard(lock_);
		wanted = settings_.show && settings_.ruler;
	}
	wanted = wanted && attached_ && grid_ && topRuler_ && leftRuler_;
	if (wanted == rulersShown_)
		return;
	rulersShown_ = wanted;
	if (wanted) {
		grid_->setContentsMargins(gridMargins_.left() + kRulerPoints, gridMargins_.top() + kRulerPoints,
					  gridMargins_.right(), gridMargins_.bottom());
		grid_->activate();
		placeRulers();
		topRuler_->show();
		leftRuler_->show();
	} else {
		if (grid_)
			grid_->setContentsMargins(gridMargins_);
		if (topRuler_)
			topRuler_->hide();
		if (leftRuler_)
			leftRuler_->hide();
	}
}

void PreviewGuides::placeRulers()
{
	if (!rulersShown_ || !preview_)
		return;
	const QRect r = preview_->geometry();
	// The top one along the preview; the left one along it too, with the corner.
	topRuler_->setGeometry(r.x(), r.y() - kRulerPoints, r.width(), kRulerPoints);
	leftRuler_->setGeometry(r.x() - kRulerPoints, r.y() - kRulerPoints, kRulerPoints, r.height() + kRulerPoints);
	topRuler_->raise();
	leftRuler_->raise();
}

void PreviewGuides::paintRuler(QPainter &p, bool top)
{
	guides::View view;
	guides::Settings s;
	double ratio;
	{
		std::lock_guard<std::mutex> guard(lock_);
		view = view_;
		s = settings_;
		ratio = std::max(ratio_, 0.01);
	}
	paintedView_ = view;
	obs_video_info ovi;
	const bool video = obs_get_video_info(&ovi);
	const QWidget *w = top ? topRuler_.data() : leftRuler_.data();
	const int band = kRulerPoints;
	// In the ruler's own points: along the preview, from the preview's edge.
	const int start = top ? 0 : band;
	const double length = top ? w->width() : w->height() - band;
	const double origin = (top ? view.x : view.y) / ratio;
	const double scale = view.scale / ratio;
	auto along = [&](double at) { return start + at; };
	p.fillRect(w->rect(), kRulerColor);
	if (video) {
		const double size = top ? ovi.base_width : ovi.base_height;
		const double from = std::max(0.0, origin), to = std::min(length, origin + size * scale);
		if (to > from) {
			if (top)
				p.fillRect(QRectF(along(from), 0, to - from, band), kRulerCanvasColor);
			else
				p.fillRect(QRectF(0, along(from), band, to - from), kRulerCanvasColor);
		}
	}
	p.setPen(kRulerLineColor);
	if (top)
		p.drawLine(0, band - 1, w->width(), band - 1);
	else
		p.drawLine(band - 1, band, band - 1, w->height());
	QFont font = p.font();
	font.setPixelSize(9);
	p.setFont(font);
	for (const guides::Mark &m : guides::rulerMarks(origin, scale, length, kLabelSpacingPoints)) {
		const double at = std::floor(along(m.position)) + 0.5;
		const double tick = m.labelled ? band * 0.55 : band * 0.25;
		p.setPen(kRulerMarkColor);
		if (top) {
			p.drawLine(QPointF(at, band - tick), QPointF(at, band));
			if (m.labelled)
				p.drawText(QPointF(at + 3, 10), QString::number(std::lround(m.value)));
		} else {
			p.drawLine(QPointF(band - tick, at), QPointF(band, at));
			if (m.labelled) {
				// Read from the bottom up, starting just below the mark, as on a vertical ruler.
				p.save();
				p.translate(10, at + 3);
				p.rotate(-90);
				const QString label = QString::number(std::lround(m.value));
				p.drawText(QPointF(-p.fontMetrics().horizontalAdvance(label), 0), label);
				p.restore();
			}
		}
	}
	// The user's guides, marked on the rulers in the accent.
	for (double g : top ? s.vertical : s.horizontal) {
		const double at = std::floor(along(origin + g * scale));
		if (at < start || at > start + length)
			continue;
		if (top)
			p.fillRect(QRectF(at - 1, 0, 3, band * 0.4), kRulerGuideColor);
		else
			p.fillRect(QRectF(0, at - 1, band * 0.4, 3), kRulerGuideColor);
	}
	if (!top)
		p.fillRect(QRect(0, 0, band, band), kRulerColor); // The corner where the rulers meet.
}

void PreviewGuides::draw(void *param, uint32_t cx, uint32_t cy)
{
	auto *self = static_cast<PreviewGuides *>(param);
	guides::Settings s;
	bool fixed, dragShown, dragVertical, dragAway;
	double scale, sx, sy, dragValue;
	int dragHidden;
	{
		std::lock_guard<std::mutex> guard(self->lock_);
		if (!self->settings_.show)
			return;
		s = self->settings_;
		fixed = self->fixed_;
		scale = self->scale_;
		sx = self->scrollXValue_;
		sy = self->scrollYValue_;
		dragShown = self->dragShown_;
		dragVertical = self->dragVertical_;
		dragValue = self->dragValue_;
		dragAway = self->dragAway_;
		dragHidden = self->dragHidden_;
	}
	obs_video_info ovi;
	if (!obs_get_video_info(&ovi))
		return;
	const guides::View view =
		guides::previewView(cx, cy, ovi.base_width, ovi.base_height, fixed, scale, sx, sy);
	{
		std::lock_guard<std::mutex> guard(self->lock_);
		self->view_ = view;
	}
	const double w = ovi.base_width, h = ovi.base_height;
	// The guide being moved is drawn where the pointer is, not at its old place.
	if (dragHidden >= 0) {
		std::vector<double> &list = dragVertical ? s.vertical : s.horizontal;
		if (dragHidden < (int)list.size())
			list.erase(list.begin() + dragHidden);
	}
	const guides::Lines grid = guides::gridLines(s, w, h);
	const guides::Lines lines = guides::guideLines(s, w, h);

	gs_effect_t *solid = obs_get_base_effect(OBS_EFFECT_SOLID);
	gs_viewport_push();
	gs_projection_push();
	gs_set_viewport(0, 0, (int)cx, (int)cy);
	gs_ortho(0.0f, (float)cx, 0.0f, (float)cy, -100.0f, 100.0f);
	gs_blend_state_push();
	gs_enable_blending(true);
	gs_blend_function(GS_BLEND_SRCALPHA, GS_BLEND_INVSRCALPHA);
	const float left = (float)view.x, top = (float)view.y;
	const float width = (float)(w * view.scale), height = (float)(h * view.scale);
	// One display pixel, on the pixel the canvas position falls in.
	auto atX = [&](double x) { return std::floor(left + (float)(x * view.scale)); };
	auto atY = [&](double y) { return std::floor(top + (float)(y * view.scale)); };
	auto drawSet = [&](const guides::Lines &set, uint32_t color) {
		for (double x : set.x)
			fill(solid, color, atX(x), top, 1.0f, height);
		for (double y : set.y)
			fill(solid, color, left, atY(y), width, 1.0f);
	};
	drawSet(grid, kGridColor);
	drawSet(lines, kGuideColor);
	for (const align::Rect &r : guides::safeAreas(s, w, h))
		outline(solid, kSafeColor, atX(r.left), atY(r.top), atX(r.right) - atX(r.left) + 1.0f,
			atY(r.bottom) - atY(r.top) + 1.0f);
	if (dragShown) {
		// Across the whole display: it may be on its way in from the ruler.
		const uint32_t color = dragAway ? kAwayColor : kDragColor;
		if (dragVertical)
			fill(solid, color, atX(dragValue), 0.0f, 1.0f, (float)cy);
		else
			fill(solid, color, 0.0f, atY(dragValue), (float)cx, 1.0f);
	}
	gs_blend_state_pop();
	gs_projection_pop();
	gs_viewport_pop();
}

void PreviewGuides::locate(QMouseEvent *event, double &px, double &py, double &canvasX, double &canvasY) const
{
	std::lock_guard<std::mutex> guard(lock_);
	const QPointF p = preview_->mapFromGlobal(event->globalPosition());
	px = p.x() * ratio_;
	py = p.y() * ratio_;
	const double scale = std::max(view_.scale, 1e-6);
	canvasX = (px - view_.x) / scale;
	canvasY = (py - view_.y) / scale;
}

std::vector<align::Rect> PreviewGuides::otherBoxes(const std::vector<const void *> &skip) const
{
	obs_source_t *scene = sceneitems::editedScene();
	std::vector<sceneitems::Element> all = sceneitems::visible(scene);
	obs_source_release(scene);
	std::vector<align::Rect> boxes;
	for (const auto &e : all)
		if (std::find(skip.begin(), skip.end(), (const void *)e.item) == skip.end())
			boxes.push_back(e.content);
	sceneitems::releaseAll(all);
	return boxes;
}

bool PreviewGuides::eventFilter(QObject *watched, QEvent *event)
{
	const bool ruler = watched == topRuler_ || watched == leftRuler_;
	if (!preview_ || (watched != preview_ && !ruler))
		return false;
	const QEvent::Type type = event->type();
	if (!ruler && (type == QEvent::Resize || type == QEvent::Move)) {
		placeRulers();
		return false;
	}
	if (type == QEvent::Leave && cursorSet_) {
		preview_->unsetCursor();
		cursorSet_ = false;
		return false;
	}
	if (type != QEvent::MouseButtonPress && type != QEvent::MouseButtonRelease && type != QEvent::MouseMove)
		return false;
	auto *mouse = static_cast<QMouseEvent *>(event);
	if (type == QEvent::MouseMove) {
		if (drag_ != Drag::None)
			return moveGuide(mouse);
		if (!ruler && elementDrag_ && (mouse->buttons() & Qt::LeftButton))
			return dragElement(mouse);
		if (!ruler)
			hover(mouse);
		return ruler;
	}
	if (mouse->button() != Qt::LeftButton)
		return ruler;
	if (type == QEvent::MouseButtonPress) {
		if (pressGuide(watched, mouse))
			return true;
		recordPoses();
		return false;
	}
	if (drag_ != Drag::None)
		return releaseGuide(mouse);
	// OBS's own step for the drag, made on this release, holds the place it snapped to.
	endElementDrag();
	return ruler;
}

void PreviewGuides::recordPoses()
{
	pressed_.clear();
	endElementDrag();
	{
		std::lock_guard<std::mutex> guard(lock_);
		if (!settings_.snap)
			return;
	}
	obs_source_t *scene = sceneitems::editedScene();
	obs_scene_t *s = scene ? obs_scene_from_source(scene) : nullptr;
	std::unordered_map<const void *, std::array<double, 5>> poses;
	if (s)
		obs_scene_enum_items(s, poseItem, &poses);
	obs_source_release(scene);
	for (const auto &[item, p] : poses)
		pressed_[item] = {p[0], p[1], p[2], p[3], p[4]};
	elementDrag_ = !pressed_.empty();
}

void PreviewGuides::endElementDrag()
{
	sceneitems::releaseAll(shifted_);
	shifted_.clear();
	applied_ = {};
	elementDrag_ = false;
	linesFound_ = false;
	dragLines_ = {};
}

bool PreviewGuides::dragElement(QMouseEvent *event)
{
	// Put back, moved by OBS and snapped as one step under the scene's lock, which its drawing
	// takes too: a frame drawn between the steps showed the element unsnapped, and near a line it
	// flickered between the two places.
	obs_source_t *scene = sceneitems::editedScene();
	struct Step {
		PreviewGuides *self;
		QMouseEvent *event;
		obs_source_t *scene;
	} step{this, event, scene};
	if (obs_scene_t *s = scene ? obs_scene_from_source(scene) : nullptr)
		obs_scene_atomic_update(
			s,
			[](void *data, obs_scene_t *) {
				auto *st = static_cast<Step *>(data);
				st->self->moveAndSnap(st->event, st->scene);
			},
			&step);
	else
		moveAndSnap(event, nullptr);
	obs_source_release(scene);
	return true;
}

void PreviewGuides::moveAndSnap(QMouseEvent *event, obs_source_t *scene)
{
	// Back to where OBS left them, so that its move starts from its own place.
	sceneitems::shift(shifted_, {-applied_.dx, -applied_.dy});
	sceneitems::releaseAll(shifted_);
	shifted_.clear();
	applied_ = {};
	// OBS moves the elements first (called directly: this filter is not run again).
	static_cast<QObject *>(preview_.data())->event(event);
	guides::Settings s;
	double viewScale, ratio;
	{
		std::lock_guard<std::mutex> guard(lock_);
		s = settings_;
		viewScale = view_.scale;
		ratio = ratio_;
	}
	// With Ctrl (Cmd on a Mac) held, as for OBS's own snapping: no snap.
	if (!s.snap || (event->modifiers() & Qt::ControlModifier))
		return;
	// Measured where OBS has just put them, not where the last frame drew them: with the old
	// boxes the snap was off by the last move, and the element jumped back and forth.
	sceneitems::refreshTransforms(scene);
	std::vector<sceneitems::Element> elements = sceneitems::selected(scene);
	// Dragged: moved, at the same size and rotation. The selection moves as one block.
	std::vector<sceneitems::Element> dragged;
	std::vector<const void *> skip;
	align::Rect block{};
	for (auto &e : elements) {
		const auto found = pressed_.find(e.item);
		bool take = found != pressed_.end() && !e.locked;
		if (take) {
			vec2 pos, scale;
			obs_sceneitem_get_pos(e.item, &pos);
			obs_sceneitem_get_scale(e.item, &scale);
			const Pose &p = found->second;
			const bool moved = std::fabs(pos.x - p.x) > 0.01 || std::fabs(pos.y - p.y) > 0.01;
			const bool same = std::fabs(scale.x - p.sx) < 1e-6 && std::fabs(scale.y - p.sy) < 1e-6 &&
					  std::fabs(obs_sceneitem_get_rot(e.item) - p.rot) < 1e-6;
			take = moved && same;
		}
		if (!take) {
			std::vector<sceneitems::Element> one{e};
			sceneitems::releaseAll(one);
			continue;
		}
		const align::Rect r = e.content;
		block = dragged.empty() ? r : block.united(r);
		skip.push_back(e.item);
		if (e.group)
			skip.push_back(e.group); // Not to itself, nor to the group it is in.
		dragged.push_back(e);
	}
	if (dragged.empty())
		return;
	if (!linesFound_) {
		obs_video_info ovi;
		if (obs_get_video_info(&ovi))
			dragLines_ = guides::snapLines(s, ovi.base_width, ovi.base_height,
						       s.snapItems ? otherBoxes(skip) : std::vector<align::Rect>{});
		linesFound_ = true;
	}
	// The threshold is in screen points; viewScale is display pixels per canvas pixel.
	const double threshold = s.threshold * ratio / std::max(viewScale, 0.01);
	const align::Move m = guides::snap(block, dragLines_, threshold);
	sceneitems::shift(dragged, m);
	if (!m.isZero())
		sceneitems::refreshTransforms(scene); // Drawn snapped from the next frame on.
	shifted_ = std::move(dragged);
	applied_ = m;
}

void PreviewGuides::hover(QMouseEvent *event)
{
	guides::Settings s;
	double ratio, scale;
	{
		std::lock_guard<std::mutex> guard(lock_);
		s = settings_;
		ratio = ratio_;
		scale = std::max(view_.scale, 1e-6);
	}
	Qt::CursorShape shape = Qt::ArrowCursor;
	bool ours = false;
	if (s.show && event->buttons() == Qt::NoButton) {
		double px, py, x, y;
		locate(event, px, py, x, y);
		(void)px;
		(void)py;
		const double grab = kGrabPoints * ratio / scale;
		if (!s.locked && guides::nearestGuide(s.vertical, x, grab) >= 0) {
			shape = Qt::SplitHCursor;
			ours = true;
		} else if (!s.locked && guides::nearestGuide(s.horizontal, y, grab) >= 0) {
			shape = Qt::SplitVCursor;
			ours = true;
		}
	}
	if (ours) {
		preview_->setCursor(shape);
		cursorSet_ = true;
	} else if (cursorSet_) {
		preview_->unsetCursor();
		cursorSet_ = false;
	}
}

bool PreviewGuides::pressGuide(QObject *from, QMouseEvent *event)
{
	guides::Settings s;
	double ratio, scale;
	{
		std::lock_guard<std::mutex> guard(lock_);
		s = settings_;
		ratio = ratio_;
		scale = std::max(view_.scale, 1e-6);
	}
	if (!s.show)
		return false;
	double px, py, x, y;
	locate(event, px, py, x, y);
	Drag drag = Drag::None;
	int index = -1;
	if (from == leftRuler_ && py < 0)
		return true; // The corner: nothing to do.
	if (from == topRuler_)
		drag = Drag::NewHorizontal;
	else if (from == leftRuler_)
		drag = Drag::NewVertical;
	else if (!s.locked) {
		const double grab = kGrabPoints * ratio / scale;
		if ((index = guides::nearestGuide(s.vertical, x, grab)) >= 0)
			drag = Drag::Vertical;
		else if ((index = guides::nearestGuide(s.horizontal, y, grab)) >= 0)
			drag = Drag::Horizontal;
	}
	if (drag == Drag::None)
		return false;
	drag_ = drag;
	dragIndex_ = index;
	const bool vertical = drag == Drag::NewVertical || drag == Drag::Vertical;
	// A guide meets what an element would, other guides included, when Snap is on.
	dragTargets_.clear();
	if (s.snap) {
		guides::Settings others = s;
		if (index >= 0) {
			std::vector<double> &list = vertical ? others.vertical : others.horizontal;
			list.erase(list.begin() + index);
		}
		obs_video_info ovi;
		if (obs_get_video_info(&ovi)) {
			const guides::Lines l =
				guides::snapLines(others, ovi.base_width, ovi.base_height, otherBoxes({}));
			dragTargets_ = vertical ? l.x : l.y;
		}
	}
	{
		std::lock_guard<std::mutex> guard(lock_);
		dragShown_ = true;
		dragVertical_ = vertical;
		dragHidden_ = index;
		dragValue_ = vertical ? x : y;
		dragAway_ = drag == Drag::NewVertical || drag == Drag::NewHorizontal;
	}
	preview_->setCursor(vertical ? Qt::SplitHCursor : Qt::SplitVCursor);
	cursorSet_ = true;
	return true;
}

bool PreviewGuides::moveGuide(QMouseEvent *event)
{
	double px, py, x, y;
	locate(event, px, py, x, y);
	obs_video_info ovi;
	if (!obs_get_video_info(&ovi))
		return true;
	std::lock_guard<std::mutex> guard(lock_);
	const double threshold = settings_.threshold * ratio_ / std::max(view_.scale, 1e-6);
	const bool vertical = dragVertical_;
	double value = vertical ? x : y;
	const double snapped = guides::snapValue(value, dragTargets_, threshold);
	value = snapped != value ? snapped : std::round(value);
	dragValue_ = value;
	// Back on a ruler, or off the canvas: the guide goes away when released.
	const double size = vertical ? ovi.base_width : ovi.base_height;
	dragAway_ = (vertical ? px < 0 : py < 0) || value < 0 || value > size;
	return true;
}

bool PreviewGuides::releaseGuide(QMouseEvent *event)
{
	moveGuide(event);
	guides::Settings s;
	bool away;
	double value;
	{
		std::lock_guard<std::mutex> guard(lock_);
		away = dragAway_;
		value = dragValue_;
		dragShown_ = false;
		dragHidden_ = -1;
		s = settings_;
	}
	const bool vertical = drag_ == Drag::NewVertical || drag_ == Drag::Vertical;
	std::vector<double> &list = vertical ? s.vertical : s.horizontal;
	const bool moving = drag_ == Drag::Vertical || drag_ == Drag::Horizontal;
	bool changed = false;
	if (moving && dragIndex_ >= 0 && dragIndex_ < (int)list.size()) {
		list.erase(list.begin() + dragIndex_);
		changed = true;
	}
	if (!away) {
		list.push_back(value);
		changed = true;
	}
	drag_ = Drag::None;
	dragIndex_ = -1;
	dragTargets_.clear();
	if (changed) {
		// Tidy, as the panel writes them: sorted, each once.
		s.vertical = guides::parseList(guides::formatList(s.vertical));
		s.horizontal = guides::parseList(guides::formatList(s.horizontal));
		setSettings(s);
		Q_EMIT guidesEdited(s.vertical, s.horizontal);
	}
	hover(event);
	return true;
}

} // namespace simpletools
