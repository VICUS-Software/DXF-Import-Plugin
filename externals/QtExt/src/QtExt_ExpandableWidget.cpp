#include "QtExt_ExpandableWidget.h"

#include <QGridLayout>
#include <QFormLayout>
#include <QPainter>
#include <QPainterPath>
#include <QShowEvent>
#include <QVariantAnimation>

#include "QtExt_Style.h"

namespace QtExt {

namespace {

/*! Duration of the chevron rotation in ms. */
const int CHEVRON_DURATION = 160;
/*! Share of the window text color in the frame around an expanded section. */
const double FRAME_TINT = 0.20;
/*! Share of the window text color in the divider line between title and content of an expanded section. */
const double DIVIDER_TINT = 0.14;
/*! Corner radius of the frame, matches the rounding of buttons and line edits in the Phantom style. */
const qreal FRAME_RADIUS = 4.0;
/*! Distance between frame and header/content in [px]. */
const int FRAME_PADDING = 12;
/*! Opacity of the chevron when the mouse is not over the header. */
const float CHEVRON_OPACITY = 0.55f;

/*! Header of the ExpandableWidget: a small muted chevron (like the branch indicators of tree views)
	followed by the semibold title, drawn without background so that it reads as a heading and not as
	a button. On hover the chevron takes the full text color; it rotates by 90 degrees when expanding. Being a checkable button it brings focus handling,
	space key toggling and accessibility.
*/
class ExpandableHeader : public QAbstractButton {
public:
	explicit ExpandableHeader(QWidget * parent) :
		QAbstractButton(parent)
	{
		setCheckable(true);
		setAttribute(Qt::WA_Hover);
		setCursor(Qt::PointingHandCursor);
		setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
		// as strong as the section headings inside the content (bold, one point larger)
		QFont titleFont = font();
		titleFont.setBold(true);
		if (titleFont.pointSizeF() > 0)
			titleFont.setPointSizeF(titleFont.pointSizeF() + 1);
		setFont(titleFont);

		m_animation = new QVariantAnimation(this);
		m_animation->setDuration(CHEVRON_DURATION);
		m_animation->setEasingCurve(QEasingCurve::InOutQuad);
		QObject::connect(m_animation, &QVariantAnimation::valueChanged, this, [this](const QVariant & value) {
			m_angle = value.toDouble();
			update();
		});
		QObject::connect(this, &QAbstractButton::toggled, this, [this](bool checked) {
			m_animation->stop();
			m_animation->setStartValue(m_angle);
			m_animation->setEndValue(checked ? 90.0 : 0.0);
			m_animation->start();
		});
	}

	/*! Sets the chevron angle without animation, used for the initial state. */
	void setCheckedNoAnimation(bool checked) {
		blockSignals(true);
		setChecked(checked);
		blockSignals(false);
		m_angle = checked ? 90.0 : 0.0;
		update();
	}

	/*! Horizontal offset of the title text, the content is indented by the same amount. */
	int textOffset() const {
		return chevronBoxWidth() + fontMetrics().averageCharWidth();
	}

	QSize sizeHint() const override {
		const QFontMetrics metrics = fontMetrics();
		// +2: horizontalAdvance() is rounded, without margin the text may get elided at exactly this width
		return QSize(textOffset() + metrics.horizontalAdvance(text()) + 2, metrics.height() + 2*verticalPadding());
	}

	QSize minimumSizeHint() const override {
		const QFontMetrics metrics = fontMetrics();
		return QSize(textOffset() + metrics.horizontalAdvance(QStringLiteral("...")) + 2, sizeHint().height());
	}

protected:
	void paintEvent(QPaintEvent *) override {
		QPainter painter(this);
		painter.setRenderHint(QPainter::Antialiasing);
		const QPalette & pal = palette();
		const QPalette::ColorGroup cg = isEnabled() ? QPalette::Normal : QPalette::Disabled;
		const QColor textColor = pal.color(cg, QPalette::WindowText);
		QColor chevronColor = textColor;
		if (!(isEnabled() && underMouse()))
			chevronColor.setAlphaF(CHEVRON_OPACITY);

		const QFontMetrics metrics = fontMetrics();
		const QRect r = rect();
		const qreal centerY = r.top() + r.height()/2.0;

		// chevron, rotated around its center
		const qreal size = metrics.height()*0.36;
		QPainterPath chevron;
		chevron.moveTo(-0.25*size, -0.5*size);
		chevron.lineTo( 0.25*size,  0.0);
		chevron.lineTo(-0.25*size,  0.5*size);
		painter.save();
		painter.translate(chevronBoxWidth()/2.0, centerY);
		painter.rotate(m_angle);
		painter.setPen(QPen(chevronColor, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
		painter.setBrush(Qt::NoBrush);
		painter.drawPath(chevron);
		painter.restore();

		// title, elided only if it really does not fit
		const int textX = textOffset();
		const int available = qMax(0, r.width() - textX);
		const int fullWidth = metrics.horizontalAdvance(text());
		const QString shownText = fullWidth <= available ? text() : metrics.elidedText(text(), Qt::ElideRight, available);
		const int textWidth = qMin(fullWidth, available);
		painter.setPen(textColor);
		painter.drawText(QRect(textX, r.top(), available, r.height()), Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine, shownText);

		// focus ring around chevron and title, only for keyboard navigation
		if (hasFocus() && window()->testAttribute(Qt::WA_KeyboardFocusChange)) {
			painter.setPen(QPen(pal.color(cg, QPalette::Highlight), 1.5));
			painter.drawRoundedRect(QRectF(0.75, 0.75, qMin(textX + textWidth + 3, r.width()) - 1.5, r.height() - 1.5), 4, 4);
		}
	}

private:
	int chevronBoxWidth() const {
		return fontMetrics().height();
	}

	int verticalPadding() const {
		return qMax(3, fontMetrics().height()/5);
	}

	/*! Rotates the chevron when expanding/collapsing. */
	QVariantAnimation	*m_animation = nullptr;
	/*! Current chevron angle in degrees, 0 = pointing right (collapsed), 90 = pointing down (expanded). */
	qreal				m_angle = 0.0;
};

} // namespace


ExpandableWidget::ExpandableWidget(QWidget *parent)
	: QWidget(parent)
{
	// Layout initialization is deferred to initLayout() so that
	// Qt Designer can place children via setupUi() first.
}


void ExpandableWidget::initLayout() {
	if (m_initialized)
		return;
	m_initialized = true;

	// --- Collect any children placed by Qt Designer before we create our own layout ---
	// If setupUi() set a layout on us, take it and its children out first.
	// We preserve the designer layout structure (QGridLayout, QFormLayout, etc.) intact.
	QLayout *designerLayout = layout();
	QWidget *designerContainer = nullptr;
	if (designerLayout != nullptr) {
		designerContainer = new QWidget(this);

		// Check if it's a QGridLayout — preserve row/col positions
		QGridLayout *srcGrid = qobject_cast<QGridLayout*>(designerLayout);
		if (srcGrid != nullptr) {
			QGridLayout *newGrid = new QGridLayout(designerContainer);
			newGrid->setContentsMargins(0, 0, 0, 0);
			while (srcGrid->count() > 0) {
				int row, col, rowSpan, colSpan;
				srcGrid->getItemPosition(0, &row, &col, &rowSpan, &colSpan);
				QLayoutItem *item = srcGrid->takeAt(0);
				if (item->widget()) {
					newGrid->addWidget(item->widget(), row, col, rowSpan, colSpan);
					delete item; // addWidget creates a new QLayoutItem; free the wrapper (widget is unaffected)
				}
				else if (item->layout()) {
					// NOTE: for nested layouts, 'item' IS the layout (QLayout extends QLayoutItem).
					// Deleting 'item' would destroy the layout we just reparented. Do not delete.
					newGrid->addLayout(item->layout(), row, col, rowSpan, colSpan);
				}
				else {
					newGrid->addItem(item, row, col, rowSpan, colSpan); // takes ownership
				}
			}
		}
		else {
			// QVBoxLayout, QHBoxLayout, QFormLayout — linear transfer preserves order.
			// Nested layouts (e.g. a QGridLayout inside a QVBoxLayout) are kept intact.
			QVBoxLayout *wrapperLayout = new QVBoxLayout(designerContainer);
			wrapperLayout->setContentsMargins(0, 0, 0, 0);
			wrapperLayout->setSpacing(0);
			while (QLayoutItem *item = designerLayout->takeAt(0)) {
				if (item->widget()) {
					wrapperLayout->addWidget(item->widget());
					delete item; // addWidget creates a new QLayoutItem; free the wrapper (widget is unaffected)
				}
				else if (item->layout()) {
					// NOTE: for nested layouts, 'item' IS the layout itself. Do not delete.
					wrapperLayout->addLayout(item->layout());
				}
				else {
					wrapperLayout->addItem(item); // takes ownership
				}
			}
		}
		delete designerLayout;
	}

	// --- Create Widgets ---
	ExpandableHeader *header = new ExpandableHeader(this);
	header->setText(m_title);
	header->setCheckedNoAnimation(m_isExpanded);
	m_toggleButton = header;
	// m_titleLabel = new QLabel(m_title, this);
	m_contentArea = new QFrame(this);

	// m_titleLabel->setStyleSheet("font-weight: bold;");
	// m_titleLabel->setCursor(Qt::PointingHandCursor);
	// m_titleLabel->installEventFilter(this);

	// Content area without own frame, indented to the title; a frame around header and content of an
	// expanded section (see paintEvent()) shows what belongs to it
	m_contentArea->setFrameShape(QFrame::NoFrame);
	m_contentArea->setVisible(m_isExpanded);
	m_contentArea->setLayout(new QVBoxLayout());
	// content starts at the left edge of the chevron, same distance to the frame on both sides
	m_contentArea->layout()->setContentsMargins(0, FRAME_PADDING, 0, 0);
	m_contentArea->setMaximumHeight(m_isExpanded ? QWIDGETSIZE_MAX : 0);

	// --- Create Layouts ---
	m_headerLayout = new QHBoxLayout();
	m_mainLayout = new QVBoxLayout(this);

	// --- Assemble Layouts ---
	m_headerLayout->addWidget(m_toggleButton);
	// m_headerLayout->addWidget(m_titleLabel);
	m_headerLayout->addStretch();

	m_mainLayout->addLayout(m_headerLayout);
	m_mainLayout->addWidget(m_contentArea, 1);
	m_bottomSpacer = new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding);
	if (!m_isExpanded)
		m_mainLayout->addItem(m_bottomSpacer);

	// room for the divider between title and content (see paintEvent()): half the padding above the
	// divider, the full padding below it (top margin of the content area, see initLayout())
	m_mainLayout->setSpacing(FRAME_PADDING/2);

	m_expandedSizePolicy = sizePolicy();
	updateCollapsedSize();

	// --- Connect Signals and Slots ---
	connect(m_toggleButton, &QAbstractButton::toggled, this, &ExpandableWidget::onToggled);

	// --- If designer placed children, add their container to content area ---
	if (designerContainer != nullptr)
		m_contentArea->layout()->addWidget(designerContainer);
}


void ExpandableWidget::setContentWidget(QWidget *widget) {
	initLayout();

	// If there's an old widget, delete it
	QLayoutItem *item;
	while ((item = m_contentArea->layout()->takeAt(0)) != nullptr) {
		delete item->widget();
		delete item;
	}

	// Add the new widget to the content area's layout
	if (widget)
		m_contentArea->layout()->addWidget(widget);
}


QString ExpandableWidget::title() const {
	return m_title;
}


void ExpandableWidget::setTitle(const QString &title) {
	m_title = title;
	initLayout();
	m_toggleButton->setText(title);
}


void ExpandableWidget::setTitleFont(const QFont &font) {
	initLayout();
	m_toggleButton->setFont(font);
}


void ExpandableWidget::addHeaderWidget(QWidget *widget) {
	initLayout();
	m_headerLayout->addWidget(widget);  // after the stretch, hence right-aligned
}


void ExpandableWidget::setExpanded(bool expanded) {
	m_isExpanded = expanded;
	if (m_initialized && m_toggleButton != nullptr) {
		if (m_toggleButton->isChecked() != expanded)
			m_toggleButton->setChecked(expanded); // triggers onToggled() → animates
	}
}


void ExpandableWidget::setAnimationDuration(int ms) {
	m_animationDuration = ms;
}


bool ExpandableWidget::isExpanded() const {
	return m_isExpanded;
}


void ExpandableWidget::showEvent(QShowEvent *event) {
	initLayout();
	QWidget::showEvent(event);
}


void ExpandableWidget::paintEvent(QPaintEvent *) {
	// collapsed: plain heading, the frame only marks an expanded section
	if (m_toggleButton == nullptr || m_contentArea == nullptr || !m_contentArea->isVisible() || m_contentArea->height() <= 0)
		return;
	const QPalette::ColorGroup cg = isEnabled() ? QPalette::Normal : QPalette::Disabled;
	const int bottom = m_contentArea->geometry().bottom() + m_mainLayout->contentsMargins().bottom();
	const QRectF frame = QRectF(0, 0, width(), bottom + 1).adjusted(0.5, 0.5, -0.5, -0.5);
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	const QColor window = palette().color(cg, QPalette::Window);
	painter.setPen(QPen(Style::mixColors(window, palette().color(cg, QPalette::WindowText), FRAME_TINT), 1));
	// no fill of its own: a tinted section moves its background towards the colors of buttons and fields
	// (lifted) or looks heavy (recessed), frame and divider mark the section
	painter.setBrush(Qt::NoBrush);
	painter.drawRoundedRect(frame, FRAME_RADIUS, FRAME_RADIUS);
	// divider between title and content, indented like the content
	const qreal dividerY = m_contentArea->geometry().top() + 0.5;
	painter.setPen(QPen(Style::mixColors(window, palette().color(cg, QPalette::WindowText), DIVIDER_TINT), 1));
	painter.drawLine(QPointF(m_contentArea->geometry().left(), dividerY), QPointF(m_contentArea->geometry().right() + 1, dividerY));
}


bool ExpandableWidget::eventFilter(QObject *watched, QEvent *event) {
	// if (watched == m_titleLabel && event->type() == QEvent::MouseButtonPress) {
	// 	m_toggleButton->toggle();
	// 	return true;
	// }
	return QWidget::eventFilter(watched, event);
}


void ExpandableWidget::updateCollapsedSize() {
	// collapsed: only as high as the title (no extra space from the parent layout), small bottom margin;
	// expanded: the size policy given by the user and room for the frame
	if (m_isExpanded)
		setSizePolicy(m_expandedSizePolicy);
	else
		setSizePolicy(m_expandedSizePolicy.horizontalPolicy(), QSizePolicy::Maximum);
	// top and side margins are the same in both states, so that the header does not move when toggling
	m_mainLayout->setContentsMargins(FRAME_PADDING, FRAME_PADDING/2, FRAME_PADDING,
									 m_isExpanded ? FRAME_PADDING : FRAME_PADDING/2);
}


void ExpandableWidget::onToggled(bool checked) {
	m_isExpanded = checked;

	// Stop any previous animation that might be running
	if (m_animation != nullptr) {
		m_animation->stop();
		// stop() does not emit finished(), so the cleanup lambda never runs.
		// Finalize the interrupted animation state here to keep spacer/visibility consistent.
		// The old animation was going in the opposite direction of 'checked'.
		if (!checked) {
			// Was expanding → finished lambda would have removed spacer and set max height.
			// Undo the expand preparation: spacer stays in layout (correct for collapse).
			m_contentArea->setMaximumHeight(0);
		}
		else {
			// Was collapsing → finished lambda would have hidden content.
			// Content is still visible which is correct for the upcoming expand.
			// Remove spacer that the collapse branch added (line below re-adds it only for collapse).
			m_mainLayout->removeItem(m_bottomSpacer);
		}
		m_animation->deleteLater();
		m_animation = nullptr;
	}

	updateCollapsedSize();
	if (checked) {
		// Make content area visible before expanding animation starts
		m_contentArea->setVisible(true);
	}
	else {
		// Re-add bottom spacer immediately so header stays at top during collapse.
		// removeItem is a no-op if the spacer is not in the layout.
		m_mainLayout->removeItem(m_bottomSpacer);
		m_mainLayout->addItem(m_bottomSpacer);
	}

	// Determine the start and end heights for the animation
	int contentHeight = m_contentArea->sizeHint().height();
	int startHeight = checked ? 0 : contentHeight;
	int endHeight = checked ? contentHeight : 0;

	// Create and configure the animation
	m_animation = new QPropertyAnimation(m_contentArea, "maximumHeight", this);
	m_animation->setDuration(m_animationDuration);
	m_animation->setStartValue(startHeight);
	m_animation->setEndValue(endHeight);
	m_animation->setEasingCurve(QEasingCurve::InOutQuad);
	// the guide line is painted by this widget and follows the growing/shrinking content
	connect(m_animation, &QPropertyAnimation::valueChanged, this, [this]() { update(); });

	// When animation finishes, clean up and toggle spacer
	connect(m_animation, &QPropertyAnimation::finished, this, [this, checked]() {
		if (checked) {
			// Remove height constraint so content can resize freely
			m_contentArea->setMaximumHeight(QWIDGETSIZE_MAX);
			// Remove bottom spacer so content area can stretch
			m_mainLayout->removeItem(m_bottomSpacer);
			emit expanded();
		}
		else {
			m_contentArea->setVisible(false);
			update(); // remove the guide line
			emit collapsed();
		}
		m_animation = nullptr;
	});

	m_animation->start(QAbstractAnimation::DeleteWhenStopped);
}

} // namespace QtExt
