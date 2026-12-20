/*	QtExt - Qt-based utility classes and functions (extends Qt library)

	Copyright (c) 2014-today, Institut für Bauklimatik, TU Dresden, Germany

	Primary authors:
	  Heiko Fechner    <heiko.fechner -[at]- tu-dresden.de>
	  Andreas Nicolai

	This program is free software: you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation, either version 3 of the License, or
	(at your option) any later version.

	This program is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
	GNU General Public License for more details.

	You should have received a copy of the GNU General Public License
	along with this program.  If not, see <http://www.gnu.org/licenses/>.

	Dieses Programm ist Freie Software: Sie können es unter den Bedingungen
	der GNU General Public License, wie von der Free Software Foundation,
	Version 3 der Lizenz oder (nach Ihrer Wahl) jeder neueren
	veröffentlichten Version, weiter verteilen und/oder modifizieren.

	Dieses Programm wird in der Hoffnung bereitgestellt, dass es nützlich sein wird, jedoch
	OHNE JEDE GEWÄHR,; sogar ohne die implizite
	Gewähr der MARKTFÄHIGKEIT oder EIGNUNG FÜR EINEN BESTIMMTEN ZWECK.
	Siehe die GNU General Public License für weitere Einzelheiten.

	Sie sollten eine Kopie der GNU General Public License zusammen mit diesem
	Programm erhalten haben. Wenn nicht, siehe <https://www.gnu.org/licenses/>.
*/

#include "QtExt_SegmentedControl.h"

#include <QAbstractButton>
#include <QButtonGroup>
#include <QEasingCurve>
#include <QHBoxLayout>
#include <QPainter>
#include <QStyle>
#include <QStyleOption>
#include <QVariantAnimation>

#include "QtExt_Style.h"

namespace QtExt {

namespace {

/*! Corner radius of the track, matches the rounding of buttons and line edits in the Phantom style. */
const qreal TRACK_RADIUS = 4.0;
/*! Gap between track border and thumb, the thumb radius shrinks accordingly to stay concentric. */
const int TRACK_PADDING = 2;
const qreal THUMB_RADIUS = 3.0;
/*! Duration of the thumb slide in ms. */
const int SLIDE_DURATION = 160;

/*! Share of the text color in the background of a hovered and of a pressed segment. */
const double HOVER_TINT = 0.07;
const double PRESSED_TINT = 0.12;

QPalette::ColorGroup colorGroup(const QWidget * w) {
	return w->isEnabled() ? QPalette::Normal : QPalette::Disabled;
}

/*! Single segment. Being a button it brings focus handling, arrow keys, tooltips and accessibility.
	The track and the thumb are painted by the SegmentedControl underneath, the segment only adds
	hover feedback, focus ring, icon and text.
*/
class Segment : public QAbstractButton {
public:
	Segment(const QString & text, const QIcon & icon) {
		setText(text);
		setIcon(icon);
		setCheckable(true);
		setAttribute(Qt::WA_Hover);
		setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
		const int iconExtent = style()->pixelMetric(QStyle::PM_SmallIconSize, nullptr, this);
		setIconSize(QSize(iconExtent, iconExtent));
	}

	/*! True if the owning control is vertical: icon above the text. */
	bool isVertical() const {
		const SegmentedControl * c = qobject_cast<const SegmentedControl *>(parentWidget());
		return c != nullptr && c->orientation() == Qt::Vertical;
	}

	/*! Text rectangle of a vertical segment with the given font metrics. The text is not wrapped automatically, only
		at explicit line breaks ('\n'), so that it keeps its lines when it turns bold as current segment. */
	QRect verticalTextRect(const QFontMetrics & metrics) const {
		return metrics.boundingRect(QRect(), Qt::AlignHCenter, text());
	}

	/*! Sized for the bold text of the current segment, so that the width never jumps. */
	QSize sizeHint() const override {
		QFont boldFont = font();
		boldFont.setBold(true);
		const QFontMetrics metrics(boldFont);
		if (isVertical()) {
			const QRect textRect = verticalTextRect(metrics);
			const int w = qMax(textRect.width(), iconSize().width());
			const int h = iconSize().height() + (text().isEmpty() ? 0 : iconGap()/2 + textRect.height());
			const int pad = qMax(4, fontMetrics().height()/4);
			return QSize(w + 2*pad, h + 2*pad + 2);
		}
		QSize contents(metrics.horizontalAdvance(text()), metrics.height());
		if (!icon().isNull()) {
			contents.rwidth() += iconSize().width() + iconGap();
			contents.setHeight(qMax(contents.height(), iconSize().height()));
		}
		const int hPadding = 2*fontMetrics().averageCharWidth();
		const int vPadding = qMax(4, fontMetrics().height()/4);
		return contents + QSize(2*hPadding, 2*vPadding);
	}

	QSize minimumSizeHint() const override {
		return sizeHint();
	}

protected:
	void paintEvent(QPaintEvent *) override {
		QPainter painter(this);
		painter.setRenderHint(QPainter::Antialiasing);
		const QPalette & pal = palette();
		const QPalette::ColorGroup cg = colorGroup(this);
		const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);

		// hover/press feedback for segments that are not current, the current one sits on the thumb
		if (!isChecked() && isEnabled() && (isDown() || underMouse())) {
			const QColor window = pal.color(cg, QPalette::Window);
			painter.setPen(Qt::NoPen);
			if (isVertical()) {
				// like the hover of tool bar buttons: neutral translucent veil
				QColor veil = pal.color(cg, QPalette::WindowText);
				veil.setAlphaF(window.lightnessF() < 0.5 ? (isDown() ? 0.10f : 0.06f) : (isDown() ? 0.08f : 0.05f));
				painter.setBrush(veil);
			}
			else if (window.lightnessF() < 0.5) {
				// dark theme: a faint light veil on the track, clearly below the raised current segment
				const QColor track = Style::mixColors(window, QColor(0, 0, 0), 0.10);
				painter.setBrush(Style::mixColors(track, pal.color(cg, QPalette::Text), isDown() ? 0.10 : 0.06));
			}
			else
				painter.setBrush(Style::mixColors(pal.color(cg, QPalette::Button), pal.color(cg, QPalette::Text), isDown() ? PRESSED_TINT : HOVER_TINT));
			painter.drawRoundedRect(r, THUMB_RADIUS, THUMB_RADIUS);
		}

		if (hasFocus() && window()->testAttribute(Qt::WA_KeyboardFocusChange)) {
			painter.setPen(QPen(pal.color(cg, QPalette::Highlight), 1.5));
			painter.setBrush(Qt::NoBrush);
			painter.drawRoundedRect(r.adjusted(1, 1, -1, -1), THUMB_RADIUS - 1, THUMB_RADIUS - 1);
		}

		QFont textFont = font();
		textFont.setBold(isChecked());
		painter.setFont(textFont);
		const QFontMetrics metrics(textFont);
		const QRect ri = rect();
		QColor textColor = pal.color(cg, QPalette::ButtonText);
		// non-current segments are slightly subdued, so the current one stands out also by contrast
		if (!isChecked() && isEnabled())
			textColor = Style::mixColors(pal.color(cg, QPalette::Base), textColor, 0.85);
		if (isVertical()) {
			// icon above the text, both centered
			const QRect textRect = verticalTextRect(metrics);
			const int contentHeight = iconSize().height() + (text().isEmpty() ? 0 : iconGap()/2 + textRect.height());
			int y = ri.top() + (ri.height() - contentHeight)/2;
			if (!icon().isNull()) {
				const QRect iconRect(ri.left() + (ri.width() - iconSize().width())/2, y, iconSize().width(), iconSize().height());
				icon().paint(&painter, iconRect, Qt::AlignCenter, isEnabled() ? QIcon::Normal : QIcon::Disabled);
			}
			y += iconSize().height() + iconGap()/2;
			painter.setPen(textColor);
			painter.drawText(QRect(ri.left(), y, ri.width(), textRect.height()), Qt::AlignHCenter | Qt::AlignTop, text());
			paintProgress(painter);
			return;
		}
		const int textWidth = metrics.horizontalAdvance(text());
		const bool hasIcon = !icon().isNull();
		const int contentWidth = textWidth + (hasIcon ? iconSize().width() + iconGap() : 0);
		int x = ri.left() + (ri.width() - contentWidth)/2;
		if (hasIcon) {
			const QRect iconRect(x, ri.top() + (ri.height() - iconSize().height())/2, iconSize().width(), iconSize().height());
			icon().paint(&painter, iconRect, Qt::AlignCenter, isEnabled() ? QIcon::Normal : QIcon::Disabled);
			x += iconSize().width() + iconGap();
		}
		painter.setPen(textColor);
		painter.drawText(QRect(x, ri.top(), textWidth, ri.height()), Qt::AlignCenter | Qt::TextSingleLine, text());
		paintProgress(painter);
	}

private:
	/*! Paints the progress bar at the bottom of the segment, see SegmentedControl::setSegmentProgress(). */
	void paintProgress(QPainter & painter) const {
		if (m_progress < 0)
			return;
		const QPalette & pal = palette();
		const QPalette::ColorGroup cg = colorGroup(this);
		const QColor window = pal.color(cg, QPalette::Window);
		const QColor windowText = pal.color(cg, QPalette::WindowText);
		// thin bar in the bottom padding: neutral track, filled part in the accent color
		const qreal thickness = 3.0;
		const QRectF r = rect();
		const qreal inset = qMax(6.0, r.width()*0.12);
		const QRectF bar(r.left() + inset, r.bottom() + 1 - 2.0 - thickness, r.width() - 2*inset, thickness);
		painter.setPen(Qt::NoPen);
		painter.setBrush(Style::mixColors(window, windowText, window.lightnessF() < 0.5 ? 0.22 : 0.16));
		painter.drawRoundedRect(bar, thickness/2.0, thickness/2.0);
		if (m_progress > 0) {
			painter.setBrush(pal.color(cg, QPalette::Highlight));
			painter.drawRoundedRect(QRectF(bar.left(), bar.top(), bar.width()*m_progress/100.0, thickness),
									thickness/2.0, thickness/2.0);
		}
	}

public:
	/*! Progress in percent, -1: no progress bar. */
	int m_progress = -1;

private:
	int iconGap() const {
		return fontMetrics().averageCharWidth();
	}
};

} // namespace


SegmentedControl::SegmentedControl(QWidget * parent) :
	QWidget(parent),
	m_group(new QButtonGroup(this)),
	m_animation(new QVariantAnimation(this))
{
	QHBoxLayout * lay = new QHBoxLayout(this);
	lay->setContentsMargins(TRACK_PADDING, TRACK_PADDING, TRACK_PADDING, TRACK_PADDING);
	lay->setSpacing(0);
	setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

	m_animation->setStartValue(0.0);
	m_animation->setEndValue(1.0);
	m_animation->setDuration(SLIDE_DURATION);
	m_animation->setEasingCurve(QEasingCurve::OutCubic);
	connect(m_animation, &QVariantAnimation::valueChanged, this, [this]() { update(); });
	connect(m_animation, &QVariantAnimation::finished, this, [this]() {
		m_previousIndex = -1;
		update();
	});

	m_group->setExclusive(true);
	connect(m_group, &QButtonGroup::idClicked, this, &SegmentedControl::segmentClicked);
	connect(m_group, &QButtonGroup::idToggled, this, [this](int id, bool checked) {
		if (!checked) {
			// slide only when visible, a hidden control just jumps to the new segment
			m_previousIndex = isVisible() ? id : -1;
			return;
		}
		m_animation->stop();
		if (m_previousIndex != -1)
			m_animation->start();
		update();
		emit currentIndexChanged(id);
	});
}


int SegmentedControl::addSegment(const QString & text, const QIcon & icon) {
	const int index = count();
	Segment * segment = new Segment(text, icon);
	segment->setChecked(index == 0);
	m_group->addButton(segment, index);
	if (m_iconSize.isValid())
		segment->setIconSize(m_iconSize);
	static_cast<QBoxLayout *>(layout())->addWidget(segment, 1); // equal stretch keeps the segments equally wide
	return index;
}


int SegmentedControl::count() const {
	return m_group->buttons().size();
}


int SegmentedControl::currentIndex() const {
	return m_group->checkedId();
}


void SegmentedControl::setSegmentText(int index, const QString & text) {
	if (QAbstractButton * segment = m_group->button(index))
		segment->setText(text);
}


void SegmentedControl::setSegmentIcon(int index, const QIcon & icon) {
	if (QAbstractButton * segment = m_group->button(index))
		segment->setIcon(icon);
}


void SegmentedControl::setSegmentToolTip(int index, const QString & toolTip) {
	if (QAbstractButton * segment = m_group->button(index))
		segment->setToolTip(toolTip);
}


void SegmentedControl::setSegmentEnabled(int index, bool enabled) {
	if (QAbstractButton * segment = m_group->button(index))
		segment->setEnabled(enabled);
}


void SegmentedControl::setSegmentVisible(int index, bool visible) {
	if (QAbstractButton * segment = m_group->button(index)) {
		segment->setVisible(visible);
		updateGeometry(); // the vertical control shrinks/grows with the visible segments
		update(); // separators and thumb depend on the visible segments
	}
}


void SegmentedControl::setSegmentProgress(int index, int percent) {
	Segment * segment = static_cast<Segment *>(m_group->button(index));
	if (segment == nullptr)
		return;
	const int value = percent < 0 ? -1 : qBound(0, percent, 100);
	if (segment->m_progress == value)
		return;
	segment->m_progress = value;
	segment->update();
}


void SegmentedControl::setOrientation(Qt::Orientation orientation) {
	m_orientation = orientation;
	static_cast<QBoxLayout *>(layout())->setDirection(orientation == Qt::Vertical ? QBoxLayout::TopToBottom
																			   : QBoxLayout::LeftToRight);
	// vertical: exactly as high as the visible segments, hidden segments leave no gaps
	setSizePolicy(orientation == Qt::Vertical ? QSizePolicy::Fixed : QSizePolicy::Preferred, QSizePolicy::Fixed);
	// segments keep their size policy (Preferred, Fixed) in both orientations, only their size hint changes
	for (QAbstractButton * segment : m_group->buttons())
		segment->updateGeometry();
	updateGeometry();
	update();
}


void SegmentedControl::setIconSize(const QSize & size) {
	m_iconSize = size;
	for (QAbstractButton * segment : m_group->buttons()) {
		segment->setIconSize(size);
		segment->updateGeometry();
	}
	updateGeometry();
}


void SegmentedControl::setCurrentIndex(int index) {
	if (QAbstractButton * segment = m_group->button(index))
		segment->setChecked(true);
}


void SegmentedControl::paintEvent(QPaintEvent *) {
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	const QPalette & pal = palette();
	const QPalette::ColorGroup cg = colorGroup(this);
	const QColor window = pal.color(cg, QPalette::Window);
	const QColor windowText = pal.color(cg, QPalette::WindowText);
	const bool isDark = window.lightnessF() < 0.5;

	// vertical: faint track, the current segment is raised like in the horizontal control and has an accent bar
	// at the left edge
	if (m_orientation == Qt::Vertical) {
		// faint track, so that the segments read as one group
		painter.setPen(QPen(Style::mixColors(window, windowText, isDark ? 0.10 : 0.12), 1));
		painter.setBrush(isDark ? Style::mixColors(window, QColor(0, 0, 0), 0.08) : Style::mixColors(window, windowText, 0.03));
		painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), TRACK_RADIUS, TRACK_RADIUS);
		const QRectF thumb = thumbRect();
		if (thumb.isValid()) {
			// raised like the current segment of a horizontal control, plus the accent bar
			paintRaisedThumb(painter, thumb.toAlignedRect());
			const qreal thickness = 2.0;
			painter.setPen(Qt::NoPen);
			const qreal length = qMax(16.0, thumb.height()*0.4);
			painter.setBrush(pal.color(cg, QPalette::Highlight));
			painter.drawRoundedRect(QRectF(thumb.left() + 4.0, thumb.center().y() - length/2.0, thickness, length),
									thickness/2.0, thickness/2.0);
		}
		return;
	}

	// track: slightly recessed, neutral (no accent color)
	const QRectF track = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
	painter.setPen(Style::mixColors(window, windowText, isDark ? 0.06 : 0.16)); // same contrast to the track in both themes (about 1.25:1)
	painter.setBrush(isDark ? Style::mixColors(window, QColor(0, 0, 0), 0.10) : Style::mixColors(window, windowText, 0.06));
	painter.drawRoundedRect(track, TRACK_RADIUS, TRACK_RADIUS);

	// separators between neighbors, omitted next to the thumb (also next to its start while sliding)
	const int current = currentIndex();
	QAbstractButton * left = nullptr;
	painter.setPen(QPen(pal.color(cg, QPalette::Mid), 1));
	for (int i = 0; i < count(); ++i) {
		QAbstractButton * right = m_group->button(i);
		if (right->isHidden())
			continue;
		if (left != nullptr) {
			const int leftId = m_group->id(left);
			const bool nextToThumb = leftId == current || i == current || leftId == m_previousIndex || i == m_previousIndex;
			if (!nextToThumb) {
				const QRect g = right->geometry();
				const qreal x = g.left() + 0.5;
				const qreal inset = g.height()*0.28;
				painter.drawLine(QPointF(x, g.top() + inset), QPointF(x, g.bottom() + 1 - inset));
			}
		}
		left = right;
	}

	// thumb behind the current segment: a regular push button of the style, raised out of the
	// track (white in a bright theme), so it always matches the buttons
	const QRectF thumb = thumbRect();
	if (thumb.isValid())
		paintRaisedThumb(painter, thumb.toAlignedRect());
}



void SegmentedControl::paintRaisedThumb(QPainter & painter, const QRect & r) const {
	const QPalette & pal = palette();
	const QPalette::ColorGroup cg = colorGroup(this);
	const QColor windowText = pal.color(cg, QPalette::WindowText);
	const bool isDark = pal.color(cg, QPalette::Window).lightnessF() < 0.5;
	QStyleOptionButton opt;
	opt.initFrom(this);
	opt.state &= ~(QStyle::State_MouseOver | QStyle::State_HasFocus);
	opt.rect = r;
	// raised: the lightest surface of the control (white in a bright theme)
	if (isDark)
		opt.palette.setColor(QPalette::Button, Style::mixColors(pal.color(cg, QPalette::Button), windowText, 0.14));
	else
		opt.palette.setColor(QPalette::Button, pal.color(cg, QPalette::Base));
	style()->drawPrimitive(QStyle::PE_PanelButtonCommand, &opt, &painter, nullptr);
	// dark theme: the edge as clear as in the bright theme
	if (isDark) {
		painter.setPen(QPen(Style::mixColors(opt.palette.color(QPalette::Button), windowText, 0.20), 1));
		painter.setBrush(Qt::NoBrush);
		painter.drawRoundedRect(QRectF(r).adjusted(0.5, 0.5, -0.5, -1.5), TRACK_RADIUS, TRACK_RADIUS);
	}
}


QRectF SegmentedControl::thumbRect() const {
	QAbstractButton * target = m_group->button(currentIndex());
	if (target == nullptr || target->isHidden())
		return QRectF();
	const QRectF to = target->geometry();
	QAbstractButton * source = m_group->button(m_previousIndex);
	if (source == nullptr || source->isHidden() || m_animation->state() != QAbstractAnimation::Running)
		return to;
	const QRectF from = source->geometry();
	const qreal t = m_animation->currentValue().toReal();
	if (m_orientation == Qt::Vertical)
		return QRectF(to.left(), from.top() + (to.top() - from.top())*t,
					  to.width(), from.height() + (to.height() - from.height())*t);
	return QRectF(from.left() + (to.left() - from.left())*t, to.top(),
				  from.width() + (to.width() - from.width())*t, to.height());
}

} // namespace QtExt
