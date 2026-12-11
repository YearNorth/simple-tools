// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "ui/align-dock.hpp"

#include "model/arrange.hpp"
#include "obs/scene-items.hpp"
#include "obs/style-presets.hpp"
#include "ui/about.hpp"
#include "ui/guides-section.hpp"
#include "ui/icons.hpp"
#include "ui/look.hpp"
#include "ui/category-page.hpp"

#include <obs-frontend-api.h>
#include <obs-module.h>
#include <util/platform.h>

#include <QAbstractSpinBox>
#include <QButtonGroup>
#include <QCoreApplication>
#include <QDialog>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLayout>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSpinBox>
#include <QWheelEvent>
#include <QStackedWidget>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>

#include <optional>

namespace simpletools {

namespace {

QString text(const char *key)
{
	return QString::fromUtf8(obs_module_text(key));
}


constexpr const char *kSettingsFile = "panel.json";

struct LayoutChoice {
	const char *icon;
	const char *key;
	arrange::Layout layout;
};
const LayoutChoice kLayouts[] = {
	{icons::layoutGrid, "Dock.Arrange.Grid", arrange::Layout::Grid},
	{icons::layoutRow, "Dock.Arrange.Row", arrange::Layout::Row},
	{icons::layoutColumn, "Dock.Arrange.Column", arrange::Layout::Column},
	{icons::layoutMain, "Dock.Arrange.MainAndColumn", arrange::Layout::MainAndColumn},
	{icons::layoutMainRight, "Dock.Arrange.ColumnAndMain", arrange::Layout::ColumnAndMain},
};

struct ReferenceChoice {
	const char *icon;
	const char *key;
	int reference;
};
const ReferenceChoice kReferences[] = {
	{icons::canvas, "Dock.Reference.Canvas", 0},
	{icons::selection, "Dock.Reference.Selection", 1},
	{icons::margins, "Dock.Reference.Margins", 2},
};

// A command with an icon and its name.
QPushButton *textButton(const char *icon, const QString &label, const QString &description)
{
	auto *b = new QPushButton(look::lineIcon(icon), label);
	b->setToolTip(description);
	b->setIconSize(QSize(16, 16));
	b->setFixedHeight(28);
	return b;
}

// Widgets kept together on one line of a flow.
QWidget *group(std::initializer_list<QWidget *> widgets, int spacing = 2)
{
	auto *box = new QWidget;
	auto *row = new QHBoxLayout(box);
	row->setContentsMargins(0, 0, 0, 0);
	row->setSpacing(spacing);
	for (QWidget *w : widgets)
		row->addWidget(w);
	row->addStretch(1); // Together on the left, not spread over the row.
	return box;
}

} // namespace

AlignDock::AlignDock(QWidget *parent) : QWidget(parent)
{
	setObjectName("simpleTools");
	setStyleSheet(look::styleSheet());
	// As the suite's panels: one button per category, each opening its settings as a page in the
	// panel's place, which stays open while the operator works. Nothing scrolls.
	// Everything in an area that scrolls vertically when the panel is short: a page taller than the
	// panel scrolls inside it, and OBS's window never grows to make room.
	auto *outer = new QVBoxLayout(this);
	outer->setContentsMargins(0, 0, 0, 0);
	scroll_ = new QScrollArea;
	scroll_->setFrameShape(QFrame::NoFrame);
	scroll_->setWidgetResizable(true);
	scroll_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	outer->addWidget(scroll_);
	// The scene and how many elements are selected, in its own box anchored at the bottom: always
	// in the same place, whatever page is open and however far it is scrolled.
	status_ = new QLabel;
	status_->setObjectName("selection");
	status_->setWordWrap(true);
	outer->addWidget(status_);
	auto *content = new QWidget;
	auto *layout = new QVBoxLayout(content);
	layout->setContentsMargins(8, 6, 8, 8);
	layout->setSpacing(6);
	const QString nl = QStringLiteral("\n");

	// Align: the reference, its margin and the six alignments.
	auto *alignPage = new CategoryPage(text("Dock.Align"));
	reference_ = new QButtonGroup(this);
	auto *references = new QWidget;
	auto *referenceRow = new QHBoxLayout(references);
	referenceRow->setContentsMargins(0, 0, 0, 0);
	referenceRow->setSpacing(2);
	const QString referenceTip = nl + text("Dock.Reference.Tip");
	// Icons, to fit a narrow panel, and the name of the one chosen after them.
	for (const ReferenceChoice &c : kReferences) {
		auto *b = look::toggleButton(c.icon, text("Dock.Reference") + QStringLiteral(": ") + text(c.key) + referenceTip,
					     text(c.key).left(1));
		reference_->addButton(b, (int)c.reference);
		referenceRow->addWidget(b);
	}
	reference_->setExclusive(true);
	referenceName_ = new QLabel;
	referenceName_->setObjectName("muted");
	referenceRow->addSpacing(4);
	referenceRow->addWidget(referenceName_);
	referenceRow->addStretch(1);
	reference_->button((int)Reference::Canvas)->setChecked(true);
	alignPage->addRow(text("Dock.Reference"), references);
	margin_ = new QSpinBox;
	margin_->setRange(0, 2000);
	margin_->setValue(40);
	margin_->setSuffix(QStringLiteral(" px"));
	margin_->setMaximumWidth(120);
	margin_->setToolTip(text("Dock.Margin.Tip"));
	// Always there, active with Margins only: the window keeps its shape when the reference changes.
	marginLabel_ = alignPage->addRow(text("Dock.Margin"), margin_);
	struct AlignCommand {
		const char *icon;
		const char *key;
		align::Edge edge;
	};
	const AlignCommand alignCommands[] = {
		{icons::alignLeft, "Dock.Align.Left", align::Edge::Left},
		{icons::alignCenterX, "Dock.Align.CenterX", align::Edge::CenterX},
		{icons::alignRight, "Dock.Align.Right", align::Edge::Right},
		{icons::alignTop, "Dock.Align.Top", align::Edge::Top},
		{icons::alignCenterY, "Dock.Align.CenterY", align::Edge::CenterY},
		{icons::alignBottom, "Dock.Align.Bottom", align::Edge::Bottom},
	};
	auto *aligns = new QWidget;
	auto *aligning = new QHBoxLayout(aligns);
	aligning->setContentsMargins(0, 0, 0, 0);
	aligning->setSpacing(2);
	for (const AlignCommand &c : alignCommands) {
		const QString name = text(c.key);
		auto *button = look::iconButton(c.icon, name, name.left(1));
		const align::Edge edge = c.edge;
		connect(button, &QPushButton::clicked, this, [this, edge, name] { align(edge, name); });
		alignButtons_.append(button);
		if (alignButtons_.size() == 4)
			aligning->addSpacing(8);
		aligning->addWidget(button);
	}
	aligning->addStretch(1);
	alignPage->addRow(text("Dock.Align"), aligns);

	// Arrange: distribute, same size, the layouts and the space between them.
	auto *arrangePage = new CategoryPage(text("Dock.Arrange"));
	const QString acrossName = text("Dock.Distribute.Horizontal");
	auto *across = look::iconButton(icons::distributeX, acrossName, QStringLiteral("H"));
	connect(across, &QPushButton::clicked, this,
		[this, acrossName] { distribute(align::Axis::Horizontal, acrossName); });
	const QString downName = text("Dock.Distribute.Vertical");
	auto *down = look::iconButton(icons::distributeY, downName, QStringLiteral("V"));
	connect(down, &QPushButton::clicked, this, [this, downName] { distribute(align::Axis::Vertical, downName); });
	distributeButtons_ = {across, down};
	arrangePage->addRow(text("Dock.Distribute"), group({across, down}));
	const QString widthName = text("Dock.Size.Width");
	auto *width = look::iconButton(icons::sameWidth, widthName + nl + text("Dock.Size.Tip"), QStringLiteral("W"));
	connect(width, &QPushButton::clicked, this, [this, widthName] { matchSize(align::Axis::Horizontal, widthName); });
	const QString heightName = text("Dock.Size.Height");
	auto *height = look::iconButton(icons::sameHeight, heightName + nl + text("Dock.Size.Tip"), QStringLiteral("H"));
	connect(height, &QPushButton::clicked, this, [this, heightName] { matchSize(align::Axis::Vertical, heightName); });
	sizeButtons_ = {width, height};
	arrangePage->addRow(text("Dock.Size"), group({width, height}));
	// Crop to proportions: short text buttons, the usual ratios, and one that takes the crop away.
	struct AspectChoice {
		const char *label;
		double ratio;
	};
	const AspectChoice aspects[] = {{"16:9", 16.0 / 9.0}, {"4:3", 4.0 / 3.0}, {"1:1", 1.0}, {"4:5", 4.0 / 5.0}, {"9:16", 9.0 / 16.0}};
	auto *aspectsBox = new QWidget;
	auto *aspectsRow = new QHBoxLayout(aspectsBox);
	aspectsRow->setContentsMargins(0, 0, 0, 0);
	aspectsRow->setSpacing(2);
	const QString aspectTip = nl + text("Dock.Aspect.Tip");
	for (const AspectChoice &c : aspects) {
		const QString label = QString::fromLatin1(c.label);
		const QString name = text("Dock.Aspect.Name").arg(label);
		auto *button = look::textToggle(label, name + aspectTip);
		button->setCheckable(false);
		const double ratio = c.ratio;
		connect(button, &QPushButton::clicked, this, [this, ratio, name] { cropTo(ratio, name); });
		cropButtons_.append(button);
		aspectsRow->addWidget(button);
	}
	const QString fullName = text("Dock.Aspect.Full");
	auto *full = look::iconButton(look::icon::reset, fullName + nl + text("Dock.Aspect.Full.Tip"), QStringLiteral("x"));
	connect(full, &QPushButton::clicked, this, [this, fullName] { cropTo(0, fullName); });
	cropButtons_.append(full);
	aspectsRow->addSpacing(4);
	aspectsRow->addWidget(full);
	aspectsRow->addStretch(1);
	arrangePage->addRow(text("Dock.Aspect"), aspectsBox);
	const QString arrangeTip = nl + text("Dock.Arrange.Tip");
	auto *layoutsBox = new QWidget;
	auto *layoutsRow = new QHBoxLayout(layoutsBox);
	layoutsRow->setContentsMargins(0, 0, 0, 0);
	layoutsRow->setSpacing(2);
	for (const LayoutChoice &c : kLayouts) {
		const QString name = text(c.key);
		auto *button = look::iconButton(c.icon, name + arrangeTip, name.left(1));
		const arrange::Layout chosen = c.layout;
		connect(button, &QPushButton::clicked, this, [this, chosen, name] { arrange(chosen, name); });
		arrangeButtons_.append(button);
		layoutsRow->addWidget(button);
	}
	layoutsRow->addStretch(1);
	arrangePage->addRow(text("Dock.Arrange.Layout"), layoutsBox);
	gap_ = new QSpinBox;
	gap_->setRange(0, 2000);
	gap_->setValue(20);
	gap_->setSuffix(QStringLiteral(" px"));
	gap_->setMaximumWidth(120);
	gap_->setToolTip(text("Dock.Gap.Tip"));
	arrangePage->addRow(text("Dock.Spacing"), gap_);

	// Copy and paste: the style, and the transform as in OBS's menu.
	auto *copyPage = new CategoryPage(text("Dock.Copy"));
	copyButton_ = textButton(icons::copy, text("Dock.Style.Copy"), text("Dock.Style.Copy.Tip"));
	connect(copyButton_, &QPushButton::clicked, this, &AlignDock::copyStyle);
	pasteButton_ = textButton(icons::paste, text("Dock.Style.Paste"), text("Dock.Style.Paste.Tip"));
	connect(pasteButton_, &QPushButton::clicked, this, &AlignDock::pasteStyle);
	copyPage->addSubtitle(text("Dock.Style"));
	copyPage->addWide(group({copyButton_, pasteButton_}, 6));
	copyTransformButton_ = textButton(icons::copy, text("Dock.Style.Copy"), text("Dock.Transform.Copy.Tip"));
	connect(copyTransformButton_, &QPushButton::clicked, this, &AlignDock::copyTransform);
	pasteTransformButton_ = textButton(icons::paste, text("Dock.Style.Paste"), text("Dock.Transform.Paste.Tip"));
	connect(pasteTransformButton_, &QPushButton::clicked, this, &AlignDock::pasteTransform);
	copyPage->addSubtitle(text("Dock.Transform"));
	copyPage->addWide(group({copyTransformButton_, pasteTransformButton_}, 6));

	// Grid and guides, with snap, and the eye that shows them.
	auto *guidesPage = new CategoryPage(text("Dock.Guides"));
	guides_ = new GuidesSection(this);
	connect(guides_, &GuidesSection::changed, this, [this] { save(); });
	guides_->fill(guidesPage);

	// The first page: one button per category, one under the other, and information on the right.
	// Each category opens as a page in the panel's place, and its x comes back here.
	stack_ = new QStackedWidget;
	auto *home = new QWidget;
	auto *header = new QHBoxLayout(home);
	header->setContentsMargins(0, 0, 0, 0);
	header->setSpacing(6);
	auto *categoriesBox = new QWidget;
	auto *categories = new QVBoxLayout(categoriesBox);
	categories->setSpacing(4);
	categories->setContentsMargins(0, 0, 0, 0);
	stack_->addWidget(home);
	auto category = [&](const char *icon, const char *key, CategoryPage *page) {
		const QString name = text(key);
		QPushButton *b = nullptr;
		QWidget *row = categoryRow(icon, name, text("Dock.OpenTip").arg(name), &b);
		stack_->addWidget(page);
		connect(b, &QPushButton::clicked, this, [this, page] {
			stack_->setCurrentWidget(page);
			page->setFocus();
		});
		page->onClose = [this] { stack_->setCurrentIndex(0); };
		categories->addWidget(row);
	};
	category(icons::alignLeft, "Dock.Align", alignPage);
	category(icons::layoutGrid, "Dock.Arrange", arrangePage);
	category(icons::copy, "Dock.Copy", copyPage);
	category(icons::guides, "Dock.Guides.Short", guidesPage);
	header->addWidget(categoriesBox, 1, Qt::AlignTop);
	auto *about = look::iconButton(look::icon::info, text("About.Button.Tip"), QStringLiteral("i"));
	connect(about, &QPushButton::clicked, this, &AlignDock::showAbout);
	header->addWidget(about, 0, Qt::AlignTop);
	layout->addWidget(stack_);
	// The panel as tall as the page shown, not as the tallest: the others do not count.
	connect(stack_, &QStackedWidget::currentChanged, this, [this](int shown) {
		for (int i = 0; i < stack_->count(); i++)
			stack_->widget(i)->setSizePolicy(i == shown ? QSizePolicy::Preferred : QSizePolicy::Ignored,
							 i == shown ? QSizePolicy::Preferred : QSizePolicy::Ignored);
		stack_->updateGeometry();
	});
	stack_->setCurrentIndex(1);
	stack_->setCurrentIndex(0);

	note_ = new QLabel;
	note_->setObjectName("notice");
	note_->setWordWrap(true);
	note_->setTextFormat(Qt::PlainText);
	note_->hide();
	layout->addWidget(note_);
	noteTimer_ = new QTimer(this);
	noteTimer_->setSingleShot(true);
	noteTimer_->setInterval(5000);
	connect(noteTimer_, &QTimer::timeout, note_, &QLabel::hide);
	layout->addStretch(1);
	scroll_->setWidget(content);
	// A fixed minimum: as wide as the widest page, as tall as a few rows, whatever page is open.
	int widest = 0;
	for (int i = 0; i < stack_->count(); i++)
		widest = std::max(widest, stack_->widget(i)->minimumSizeHint().width());
	scroll_->setMinimumSize(widest + 16 + scroll_->verticalScrollBar()->sizeHint().width(), 80);
	// The wheel scrolls the panel; a number changes with it only after a click in its field.
	for (QAbstractSpinBox *spin : content->findChildren<QAbstractSpinBox *>()) {
		spin->setFocusPolicy(Qt::StrongFocus);
		spin->installEventFilter(this);
	}

	load();
	connect(reference_, &QButtonGroup::idToggled, this, [this](int, bool on) {
		if (!on)
			return;
		updateVisibility();
		save();
		refresh();
	});
	for (QSpinBox *spin : {margin_, gap_})
		connect(spin, &QSpinBox::valueChanged, this, [this] { save(); });
	updateVisibility();

	// OBS has no signal for the selection of a group's contents: the panel looks again often, and
	// only while it is shown.
	poll_ = new QTimer(this);
	poll_->setInterval(250);
	connect(poll_, &QTimer::timeout, this, [this] {
		if (isVisible())
			refresh();
	});
	poll_->start();
	refresh();
}

bool AlignDock::eventFilter(QObject *watched, QEvent *event)
{
	if (event->type() == QEvent::Wheel) {
		auto *spin = qobject_cast<QAbstractSpinBox *>(watched);
		if (spin && !spin->hasFocus()) {
			QCoreApplication::sendEvent(scroll_->viewport(), event);
			return true;
		}
	}
	return QWidget::eventFilter(watched, event);
}

void AlignDock::shutdown()
{
	if (poll_)
		poll_->stop();
	if (guides_)
		guides_->detach();
}

void AlignDock::attachPreview()
{
	guides_->attachPreview();
}

AlignDock::Reference AlignDock::reference() const
{
	return (Reference)std::clamp(reference_->checkedId(), 0, (int)Reference::Margins);
}

align::Rect AlignDock::canvas() const
{
	obs_video_info ovi;
	if (!obs_get_video_info(&ovi))
		return {0, 0, 1920, 1080};
	return {0, 0, (double)ovi.base_width, (double)ovi.base_height};
}

void AlignDock::updateVisibility()
{
	const bool margins = reference() == Reference::Margins;
	marginLabel_->setEnabled(margins);
	margin_->setEnabled(margins);
	for (const ReferenceChoice &c : kReferences)
		if (c.reference == (int)reference())
			referenceName_->setText(text(c.key));
}

void AlignDock::refresh()
{
	obs_source_t *scene = sceneitems::editedScene();
	std::vector<sceneitems::Element> elements = sceneitems::selected(scene);
	const QString sceneName = scene ? QString::fromUtf8(obs_source_get_name(scene)) : QString();
	obs_source_release(scene);
	const int count = (int)elements.size();
	int locked = 0;
	for (const auto &e : elements)
		locked += e.locked ? 1 : 0;
	sceneitems::releaseAll(elements);

	for (QPushButton *b : alignButtons_)
		b->setEnabled(count > 0);
	for (QPushButton *b : distributeButtons_)
		b->setEnabled(count > 1);
	for (QPushButton *b : arrangeButtons_)
		b->setEnabled(count > 0);
	for (QPushButton *b : sizeButtons_)
		b->setEnabled(count > 1);
	for (QPushButton *b : cropButtons_)
		b->setEnabled(count > 0);
	copyButton_->setEnabled(count == 1);
	pasteButton_->setEnabled(count > 0 && !copied_.empty());
	copyTransformButton_->setEnabled(count == 1);
	pasteTransformButton_->setEnabled(count > 0 && copiedTransform_.has_value());

	QString status;
	if (sceneName.isEmpty())
		status = text("Dock.Status.NoScene");
	else if (count == 0)
		status = text("Dock.Status.None").arg(sceneName);
	else if (count == 1)
		status = text("Dock.Status.One").arg(sceneName);
	else
		status = text("Dock.Status.Many").arg(count).arg(sceneName);
	if (locked > 0)
		status += QLatin1Char(' ') + text("Dock.Status.Locked").arg(locked);
	status_->setText(status);
}

void AlignDock::align(align::Edge edge, const QString &action)
{
	obs_source_t *scene = sceneitems::editedScene();
	std::vector<sceneitems::Element> elements = sceneitems::selected(scene);
	obs_source_release(scene);
	if (elements.empty())
		return;

	const std::vector<align::Rect> rects = boxes(elements);
	align::Rect target = canvas();
	switch (reference()) {
	case Reference::Canvas:
		break;
	case Reference::Margins:
		target = target.inset(margin_->value());
		break;
	case Reference::Selection:
		// One element alone has no selection to align to: it goes to the canvas.
		if (rects.size() > 1)
			target = align::bounding(rects);
		break;
	}

	const std::vector<align::Move> moves = align::alignTo(rects, target, edge);
	sceneitems::move(elements, moves, QStringLiteral("SimpleTools: ") + action);
	sceneitems::releaseAll(elements);
	refresh();
}

void AlignDock::distribute(align::Axis axis, const QString &action)
{
	obs_source_t *scene = sceneitems::editedScene();
	std::vector<sceneitems::Element> elements = sceneitems::selected(scene);
	obs_source_release(scene);
	if (elements.size() < 2) {
		sceneitems::releaseAll(elements);
		return;
	}
	const std::vector<align::Rect> rects = boxes(elements);
	std::optional<align::Rect> span;
	if (reference() == Reference::Canvas)
		span = canvas();
	else if (reference() == Reference::Margins)
		span = canvas().inset(margin_->value());
	// The same space between the elements, from the first to the last (with Canvas or Margins, from
	// one edge to the other).
	sceneitems::move(elements, align::distribute(rects, axis, std::nullopt, span), QStringLiteral("SimpleTools: ") + action);
	sceneitems::releaseAll(elements);
	refresh();
}

std::vector<align::Rect> AlignDock::boxes(const std::vector<sceneitems::Element> &elements) const
{
	// The content: the source without the room the Style filter adds for its shadow and glow.
	std::vector<align::Rect> rects;
	for (const auto &e : elements)
		rects.push_back(e.content);
	return rects;
}

std::vector<obs_source_t *> AlignDock::sources(const std::vector<sceneitems::Element> &elements)
{
	std::vector<obs_source_t *> result;
	for (const auto &e : elements) {
		obs_source_t *source = obs_sceneitem_get_source(e.item);
		if (source && std::find(result.begin(), result.end(), source) == result.end())
			result.push_back(source);
	}
	return result;
}

void AlignDock::note(const QString &message)
{
	note_->setText(message);
	note_->show();
	noteTimer_->start();
}

void AlignDock::arrange(arrange::Layout layout, const QString &action)
{
	obs_source_t *scene = sceneitems::editedScene();
	std::vector<sceneitems::Element> elements = sceneitems::selected(scene);
	obs_source_release(scene);
	const std::vector<align::Rect> rects = boxes(elements);

	// The area the layout fills: the reference of Align to.
	align::Rect area = canvas();
	if (reference() == Reference::Margins)
		area = area.inset(margin_->value());
	else if (reference() == Reference::Selection && rects.size() > 1)
		area = align::bounding(rects);

	if (!elements.empty()) {
		const auto changes = arrange::arrange(rects, layout, area, gap_->value());
		sceneitems::transform(elements, changes, true, QStringLiteral("SimpleTools: ") + action);
	}
	sceneitems::releaseAll(elements);
	refresh();
}

void AlignDock::matchSize(align::Axis axis, const QString &action)
{
	obs_source_t *scene = sceneitems::editedScene();
	std::vector<sceneitems::Element> elements = sceneitems::selected(scene);
	obs_source_release(scene);
	if (elements.size() < 2) {
		sceneitems::releaseAll(elements);
		return;
	}
	const std::vector<align::Rect> rects = boxes(elements);
	// The size of the largest.
	const int from = arrange::largest(rects);
	const align::Rect &r = rects[(size_t)from];
	auto changes = arrange::matchSize(rects, axis, axis == align::Axis::Horizontal ? r.width() : r.height());
	changes[(size_t)from] = {};
	sceneitems::transform(elements, changes, true, QStringLiteral("SimpleTools: ") + action);
	sceneitems::releaseAll(elements);
	refresh();
}

void AlignDock::cropTo(double ratio, const QString &action)
{
	obs_source_t *scene = sceneitems::editedScene();
	std::vector<sceneitems::Element> elements = sceneitems::selected(scene);
	if (!elements.empty())
		sceneitems::cropTo(scene, elements, ratio, QStringLiteral("SimpleTools: ") + action);
	obs_source_release(scene);
	sceneitems::releaseAll(elements);
	refresh();
}

void AlignDock::copyStyle()
{
	obs_source_t *scene = sceneitems::editedScene();
	std::vector<sceneitems::Element> elements = sceneitems::selected(scene);
	obs_source_release(scene);
	if (elements.size() != 1) {
		note(text("Dock.Note.SelectOne"));
	} else {
		const std::string style = stylepresets::styleOf(obs_sceneitem_get_source(elements[0].item));
		if (style.empty()) {
			note(text("Dock.Note.NoStyle").arg(elements[0].name));
		} else {
			copied_ = style;
			note(text("Dock.Note.Copied").arg(elements[0].name));
		}
	}
	sceneitems::releaseAll(elements);
	refresh();
}

void AlignDock::pasteStyle()
{
	obs_source_t *scene = sceneitems::editedScene();
	std::vector<sceneitems::Element> elements = sceneitems::selected(scene);
	obs_source_release(scene);
	const int changed = stylepresets::apply(sources(elements), copied_,
						QStringLiteral("SimpleTools: ") + text("Dock.Style.Paste"));
	sceneitems::releaseAll(elements);
	if (changed > 0)
		note(changed == 1 ? text("Dock.Note.StyledOne") : text("Dock.Note.Styled").arg(changed));
	refresh();
}

void AlignDock::copyTransform()
{
	obs_source_t *scene = sceneitems::editedScene();
	std::vector<sceneitems::Element> elements = sceneitems::selected(scene);
	obs_source_release(scene);
	if (elements.size() != 1) {
		note(text("Dock.Note.SelectOne"));
	} else {
		copiedTransform_ = sceneitems::transformOf(elements[0].item);
		note(text("Dock.Note.TransformCopied").arg(elements[0].name));
	}
	sceneitems::releaseAll(elements);
	refresh();
}

void AlignDock::pasteTransform()
{
	if (!copiedTransform_)
		return;
	obs_source_t *scene = sceneitems::editedScene();
	std::vector<sceneitems::Element> elements = sceneitems::selected(scene);
	sceneitems::pasteTransform(scene, elements, *copiedTransform_,
				   QStringLiteral("SimpleTools: ") + text("Dock.Transform.Paste"));
	obs_source_release(scene);
	sceneitems::releaseAll(elements);
	refresh();
}

void AlignDock::showAbout()
{
	about::Product product;
	product.name = QStringLiteral("SimpleTools");
	product.version = QStringLiteral(SIMPLETOOLS_VERSION);
	product.testedObs = QStringLiteral(SIMPLETOOLS_TESTED_OBS);
	product.runningObs = QString::fromUtf8(obs_get_version_string());
	product.sourceUrl = QStringLiteral("https://github.com/YearNorth/simple-tools");
	product.styleSheet = look::styleSheet();
	QDialog *dialog = about::createDialog(this, product);
	dialog->setAttribute(Qt::WA_DeleteOnClose);
	dialog->open();
}

void AlignDock::load()
{
	char *path = obs_module_config_path(kSettingsFile);
	obs_data_t *data = path ? obs_data_create_from_json_file(path) : nullptr;
	bfree(path);
	if (!data)
		return;
	loading_ = true;
	if (QAbstractButton *r = reference_->button((int)obs_data_get_int(data, "reference")))
		r->setChecked(true);
	if (obs_data_has_user_value(data, "margin"))
		margin_->setValue((int)obs_data_get_int(data, "margin"));
	if (obs_data_has_user_value(data, "gap"))
		gap_->setValue((int)obs_data_get_int(data, "gap"));
	if (obs_data_t *g = obs_data_get_obj(data, "guides")) {
		guides_->load(g);
		obs_data_release(g);
	}
	obs_data_release(data);
	loading_ = false;
}

void AlignDock::save() const
{
	if (loading_)
		return;
	char *folder = obs_module_config_path("");
	if (folder)
		os_mkdirs(folder);
	bfree(folder);
	char *path = obs_module_config_path(kSettingsFile);
	if (!path)
		return;
	obs_data_t *data = obs_data_create();
	obs_data_set_int(data, "version", 1);
	obs_data_set_int(data, "reference", (int)reference());
	obs_data_set_int(data, "margin", margin_->value());
	obs_data_set_int(data, "gap", gap_->value());
	obs_data_t *g = obs_data_create();
	guides_->save(g);
	obs_data_set_obj(data, "guides", g);
	obs_data_release(g);
	obs_data_save_json_safe(data, path, "tmp", "bak");
	obs_data_release(data);
	bfree(path);
}

} // namespace simpletools
