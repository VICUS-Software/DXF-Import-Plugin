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

#include "QtExt_HeadingLabel.h"

#include <QBoxLayout>
#include <QEvent>
#include <QFormLayout>
#include <QGridLayout>
#include <QPainter>
#include <QStackedLayout>

#include <cmath>

#include "QtExt_Style.h"

namespace QtExt {

namespace {

/*! Space above a heading (separates it from the content before). */
const int SPACE_ABOVE_LEVEL1 = 10;
const int SPACE_ABOVE_LEVEL2 = 6;
/*! Space below a heading. */
const int SPACE_BELOW_LEVEL1 = 6;
const int SPACE_BELOW_LEVEL2 = 3;
/*! Gap between the text and the line that continues to the right (level 1). */
const int LINE_GAP = 10;

/*! Position of a widget in a layout: not contained, contained at the top, contained below other items. */
enum LayoutPosition {
	LP_NotContained,
	LP_Top,
	LP_Below
};

/*! Returns whether the layout item at index i of the layout is placed at its top. */
bool isTopItem(QLayout * layout, int i) {
	if (qobject_cast<QStackedLayout*>(layout) != nullptr)
		return true; // every page starts at the top
	QGridLayout * grid = qobject_cast<QGridLayout*>(layout);
	if (grid != nullptr) {
		int row, col, rowSpan, colSpan;
		grid->getItemPosition(i, &row, &col, &rowSpan, &colSpan);
		return row == 0;
	}
	QFormLayout * form = qobject_cast<QFormLayout*>(layout);
	if (form != nullptr) {
		int row;
		QFormLayout::ItemRole role;
		form->getItemPosition(i, &row, &role);
		return row == 0;
	}
	QBoxLayout * box = qobject_cast<QBoxLayout*>(layout);
	if (box != nullptr && (box->direction() == QBoxLayout::LeftToRight || box->direction() == QBoxLayout::RightToLeft))
		return true; // side by side, all items start at the top
	return i == 0;
}

/*! Searches the widget in the layout and its nested layouts and returns its position. */
LayoutPosition positionInLayout(QLayout * layout, const QWidget * w) {
	for (int i = 0; i < layout->count(); ++i) {
		QLayoutItem * item = layout->itemAt(i);
		LayoutPosition pos = LP_NotContained;
		if (item->widget() == w)
			pos = LP_Top;
		else if (item->layout() != nullptr)
			pos = positionInLayout(item->layout(), w);
		if (pos == LP_NotContained)
			continue;
		if (pos == LP_Top && isTopItem(layout, i))
			return LP_Top;
		return LP_Below;
	}
	return LP_NotContained;
}

/*! Relative luminance (WCAG). */
double luminance(const QColor & c) {
	double ch[3] = { c.redF(), c.greenF(), c.blueF() };
	for (double & v : ch)
		v = v <= 0.03928 ? v/12.92 : std::pow((v + 0.055)/1.055, 2.4);
	return 0.2126*ch[0] + 0.7152*ch[1] + 0.0722*ch[2];
}

/*! Contrast ratio (WCAG), 1..21. */
double contrast(const QColor & a, const QColor & b) {
	const double la = luminance(a), lb = luminance(b);
	return (qMax(la, lb) + 0.05)/(qMin(la, lb) + 0.05);
}

/*! Color painted behind the widget: the background of the nearest ancestor (or the widget itself) that fills
	its background, otherwise the window color. */
QColor backgroundBehind(const QWidget * w) {
	for (const QWidget * p = w; p != nullptr; p = p->parentWidget()) {
		if (p->autoFillBackground() || p->isWindow())
			return p->palette().color(p->backgroundRole());
	}
	return w->palette().color(QPalette::Window);
}

} // namespace


HeadingLabel::HeadingLabel(QWidget * parent) :
	QLabel(parent)
{
	setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
}


void HeadingLabel::setLevel(int level) {
	m_level = level == 2 ? 2 : 1;
	updateGeometry();
	update();
}


QSize HeadingLabel::sizeHint() const {
	const QFontMetrics fm(headingFont());
	return QSize(fm.horizontalAdvance(text()) + 2, topSpace() + fm.height() + bottomSpace());
}


QSize HeadingLabel::minimumSizeHint() const {
	const QFontMetrics fm(headingFont());
	// may be elided down to a few characters
	return QSize(fm.horizontalAdvance(QStringLiteral("Mmm")), topSpace() + fm.height() + bottomSpace());
}


void HeadingLabel::paintEvent(QPaintEvent *) {
	QPainter p(this);
	const QFont f = headingFont();
	const QFontMetrics fm(f);
	const QPalette & pal = palette();
	// headings stay readable also in disabled sections, and keep a clear contrast to the actual background
	// (cards and panels may have their own color)
	const QColor background = backgroundBehind(this);
	QColor text = pal.color(QPalette::Normal, QPalette::WindowText);
	const QColor target = luminance(background) > 0.25 ? QColor(0, 0, 0) : QColor(255, 255, 255);
	for (int i = 1; i <= 10 && contrast(text, background) < 7.0; ++i)
		text = Style::mixColors(pal.color(QPalette::Normal, QPalette::WindowText), target, 0.1*i);
	const QRect textRect(0, topSpace(), width(), fm.height());
	const QString shown = fm.elidedText(this->text(), Qt::ElideRight, width());
	p.setFont(f);
	p.setPen(text);
	p.drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, shown);
	if (m_level == 1) {
		// fine line continuing right of the text, at the middle of the capital letters; same tint as the
		// other dividers (expandable widget, cards)
		const int x = fm.horizontalAdvance(shown) + LINE_GAP;
		if (x < width()) {
			const bool dark = background.lightnessF() < 0.5;
			const int baseline = textRect.top() + (textRect.height() - fm.height())/2 + fm.ascent();
			const int y = baseline - qRound(fm.capHeight()/2.0);
			p.fillRect(QRect(x, y, width() - x, 1), Style::mixColors(background, text, dark ? 0.16 : 0.18));
		}
	}
}


void HeadingLabel::changeEvent(QEvent * event) {
	// the space above depends on the position in the layout, which is known only after re-parenting
	if (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange ||
		event->type() == QEvent::ParentChange)
		updateGeometry();
	QLabel::changeEvent(event);
}


QFont HeadingLabel::headingFont() const {
	QFont f = font();
	f.setBold(true);
	if (m_level == 1)
		f.setPointSizeF(f.pointSizeF() + 0.5);
	return f;
}


int HeadingLabel::topSpace() const {
	// the space separates the heading from the content before, at the top of a page there is none
	if (isAtTop())
		return 0;
	return m_level == 1 ? SPACE_ABOVE_LEVEL1 : SPACE_ABOVE_LEVEL2;
}


bool HeadingLabel::isAtTop() const {
	const QWidget * w = this;
	while (!w->isWindow()) {
		QWidget * parent = w->parentWidget();
		if (parent == nullptr || parent->layout() == nullptr)
			return true; // page of a splitter, scroll area etc.
		// the central widget is the top of a main window's content, its tool and menu bars do not count
		if (parent->inherits("QMainWindow"))
			return true;
		LayoutPosition pos = positionInLayout(parent->layout(), w);
		if (pos == LP_Below)
			return false;
		if (pos == LP_NotContained)
			return true; // not managed by the parent's layout (e.g. scroll area content)
		w = parent;
	}
	return true;
}


int HeadingLabel::bottomSpace() const {
	return m_level == 1 ? SPACE_BELOW_LEVEL1 : SPACE_BELOW_LEVEL2;
}

} // namespace QtExt
