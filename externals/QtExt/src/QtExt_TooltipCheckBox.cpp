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

#include "QtExt_TooltipCheckBox.h"

#include <QCursor>
#include <QEvent>
#include <QFontMetrics>
#include <QIcon>
#include <QPainter>
#include <QShowEvent>
#include <QStyle>
#include <QStyleOptionButton>

namespace QtExt {

// ---------------------------------------------------------------------------
// TooltipCheckBox
// ---------------------------------------------------------------------------

QString TooltipCheckBox::m_iconResource = "qrc:/gfx/tooltiplabel_info_light.png";
QString TooltipCheckBox::m_hoverIconResource;

/*! Icon size in logical pixels. */
static const int ICON_SIZE = 16;
/*! Spacing between text and icon in pixels. */
static const int ICON_SPACING = 4;


TooltipCheckBox::TooltipCheckBox(QWidget * parent) :
	QCheckBox(parent)
{
}


TooltipCheckBox::TooltipCheckBox(const QString & text, QWidget * parent) :
	QCheckBox(text, parent),
	m_plainText(text)
{
}


void TooltipCheckBox::setIconResource(const QString & resourcePath) {
	m_iconResource = resourcePath;
}


void TooltipCheckBox::setHoverIconResource(const QString & resourcePath) {
	m_hoverIconResource = resourcePath;
}


void TooltipCheckBox::setText(const QString & text) {
	m_plainText = text;
	QCheckBox::setText(text);
	update();
}


void TooltipCheckBox::setTooltipText(const QString & text) {
	m_tooltipCtrl.setContent(text);
	if (!m_tooltipCtrl.isEmpty() && m_iconPixmap.isNull())
		refreshIconPixmap();
	updateGeometry();
	update();
}


QSize TooltipCheckBox::sizeHint() const {
	QSize s = QCheckBox::sizeHint();
	s.setWidth(s.width() + iconAreaWidth());
	return s;
}


QSize TooltipCheckBox::minimumSizeHint() const {
	QSize s = QCheckBox::minimumSizeHint();
	s.setWidth(s.width() + iconAreaWidth());
	return s;
}


// *** PROTECTED FUNCTIONS ***


void TooltipCheckBox::showEvent(QShowEvent * event) {
	if (!m_initialized) {
		m_initialized = true;
		if (m_plainText.isEmpty())
			m_plainText = QCheckBox::text();
		if (!m_tooltipCtrl.isEmpty() && m_iconPixmap.isNull())
			refreshIconPixmap();
	}
	QCheckBox::showEvent(event);
}


void TooltipCheckBox::paintEvent(QPaintEvent * event) {
	// Let QCheckBox paint itself normally (indicator + text)
	QCheckBox::paintEvent(event);

	// If no tooltip set, nothing to add
	if (m_tooltipCtrl.isEmpty() || m_iconPixmap.isNull())
		return;

	// Compute where the text ends
	QStyleOptionButton opt;
	initStyleOption(&opt);

	// Get the rect that the style uses for the text (excludes indicator)
	QRect textRect = style()->subElementRect(QStyle::SE_CheckBoxContents, &opt, this);

	// Measure the actual text width
	QFontMetrics fm(font());
	int textWidth = fm.horizontalAdvance(text());
	// an icon of the check box is drawn in front of the text, the style leaves 4 px between icon and text
	if (!icon().isNull())
		textWidth += iconSize().width() + 4;

	// Icon position: right after the text, with spacing, vertically centered
	int iconX = textRect.left() + textWidth + ICON_SPACING;
	int iconY = textRect.top() + (textRect.height() - ICON_SIZE) / 2;

	// Draw the icon
	QPainter p(this);
	p.setRenderHint(QPainter::SmoothPixmapTransform);
	const QPixmap & pm = (underMouse() && !m_hoverIconPixmap.isNull()) ? m_hoverIconPixmap : m_iconPixmap;
	p.drawPixmap(iconX, iconY, ICON_SIZE, ICON_SIZE, pm);
}


bool TooltipCheckBox::event(QEvent * event) {
	switch (event->type()) {
		case QEvent::Enter:
			m_tooltipCtrl.scheduleShow(this, QCursor::pos());
			update();
		break;
		case QEvent::Leave:
			m_tooltipCtrl.hide();
			update();
		break;
		default:
		break;
	}
	return QCheckBox::event(event);
}


// *** PRIVATE FUNCTIONS ***


int TooltipCheckBox::iconAreaWidth() const {
	if (m_tooltipCtrl.isEmpty() || m_iconPixmap.isNull())
		return 0;
	return ICON_SPACING + ICON_SIZE;
}


/*! Loads a "qrc:" or ":" icon resource as pixmap of ICON_SIZE at the given device pixel ratio. */
static QPixmap iconPixmap(QString path, qreal dpr) {
	if (path.startsWith("qrc:"))
		path = path.mid(3);
	// QIcon auto-resolves @2x PNG variants and SVG, so the pixmap stays
	// crisp on HiDPI displays when we request it at (ICON_SIZE * dpr).
	QIcon icon(path);
	if (icon.isNull())
		return QPixmap();
	QPixmap pm = icon.pixmap(QSize(ICON_SIZE, ICON_SIZE) * dpr);
	if (!pm.isNull())
		pm.setDevicePixelRatio(dpr);
	return pm;
}


void TooltipCheckBox::refreshIconPixmap() {
	const qreal dpr = devicePixelRatioF();
	m_iconPixmap = iconPixmap(m_iconResource, dpr);
	m_hoverIconPixmap = m_hoverIconResource.isEmpty() ? QPixmap() : iconPixmap(m_hoverIconResource, dpr);
}

} // namespace QtExt
