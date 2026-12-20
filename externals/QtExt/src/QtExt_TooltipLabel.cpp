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

#include "QtExt_TooltipLabel.h"

#include <QCursor>
#include <QEvent>
#include <QPainter>
#include <QPixmap>
#include <QShowEvent>
#include <QTextDocument>
#include <QUrl>

namespace QtExt {

// ---------------------------------------------------------------------------
// TooltipLabel
// ---------------------------------------------------------------------------

QString TooltipLabel::m_iconResource = "qrc:/gfx/tooltiplabel_info_light.png";
QString TooltipLabel::m_hoverIconResource;

/*! Icon size in logical pixels. */
static const int ICON_SIZE = 16;
/*! Gap between the text and the icon in logical pixels. */
static const int ICON_GAP = 4;
/*! Name of the icon image in the document of the label (see provideIcon()). */
static const char * const ICON_RESOURCE_NAME = "tooltiplabel-icon";


TooltipLabel::TooltipLabel(QWidget * parent) :
	QLabel(parent)
{
}


TooltipLabel::TooltipLabel(const QString & text, QWidget * parent) :
	QLabel(text, parent)
{
}


void TooltipLabel::setIconResource(const QString & resourcePath) {
	m_iconResource = resourcePath;
}


void TooltipLabel::setHoverIconResource(const QString & resourcePath) {
	m_hoverIconResource = resourcePath;
}


void TooltipLabel::setText(const QString & text) {
	m_plainText = text;
	if (m_initialized)
		updateDecoration();
	else
		QLabel::setText(text);
}


void TooltipLabel::setTooltipText(const QString & text) {
	m_tooltipCtrl.setContent(text);
	if (m_initialized)
		updateDecoration();
}


void TooltipLabel::setIcon(const QIcon & icon) {
	m_icon = icon;
	updateLeadingIconSpace();
	update();
}


QSize TooltipLabel::sizeHint() const {
	QSize hint = QLabel::sizeHint();
	// not yet decorated (see showEvent()): add the icon and the gap of decoratedText()
	if (!m_initialized && !m_tooltipCtrl.isEmpty())
		hint.rwidth() += QLabel::text().isEmpty() ? ICON_SIZE : ICON_SIZE + ICON_GAP;
	return hint;
}


// *** PROTECTED FUNCTIONS ***


void TooltipLabel::showEvent(QShowEvent * event) {
	if (!m_initialized) {
		m_initialized = true;
		if (m_plainText.isEmpty())
			m_plainText = QLabel::text();
		setTextFormat(Qt::RichText);
		updateDecoration();
	}
	QLabel::showEvent(event);
}


bool TooltipLabel::event(QEvent * event) {
	switch (event->type()) {
		case QEvent::Enter:
			m_tooltipCtrl.scheduleShow(this, QCursor::pos());
			m_hovered = true;
			if (m_initialized)
				updateDecoration();
		break;
		case QEvent::Leave:
			m_tooltipCtrl.hide();
			m_hovered = false;
			if (m_initialized)
				updateDecoration();
		break;
		case QEvent::DevicePixelRatioChange:
			// moved to a screen with another scale factor: icon in the new resolution
			if (m_initialized)
				updateDecoration();
		break;
		default:
		break;
	}
	return QLabel::event(event);
}


void TooltipLabel::paintEvent(QPaintEvent * event) {
	QLabel::paintEvent(event);
	if (m_icon.isNull())
		return;
	QPainter p(this);
	const int extent = leadingIconExtent();
	m_icon.paint(&p, QRect(0, (height() - extent)/2, extent, extent), Qt::AlignCenter,
				 isEnabled() ? QIcon::Normal : QIcon::Disabled);
}


void TooltipLabel::changeEvent(QEvent * event) {
	QLabel::changeEvent(event);
	if (!m_icon.isNull() && (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange))
		updateLeadingIconSpace();
}


// *** PRIVATE FUNCTIONS ***


void TooltipLabel::updateDecoration() {
	setTextFormat(Qt::RichText);
	if (m_plainText.isEmpty() && m_tooltipCtrl.isEmpty()) {
		QLabel::setText(QString());
		return;
	}
	if (m_tooltipCtrl.isEmpty()) {
		QLabel::setText(m_plainText);
		return;
	}
	QLabel::setText(decoratedText(m_plainText, ICON_RESOURCE_NAME));
	// without access to the document of the label, the rich text engine loads and scales the icon itself
	if (!provideIcon())
		QLabel::setText(decoratedText(m_plainText, currentIconResource()));
}


int TooltipLabel::leadingIconExtent() const {
	return fontMetrics().height()*5/4;
}


void TooltipLabel::updateLeadingIconSpace() {
	const int left = m_icon.isNull() ? 0 : leadingIconExtent() + fontMetrics().height()/2;
	if (contentsMargins().left() != left)
		setContentsMargins(left, 0, 0, 0);
}


const QString & TooltipLabel::currentIconResource() const {
	return (m_hovered && !m_hoverIconResource.isEmpty()) ? m_hoverIconResource : m_iconResource;
}


bool TooltipLabel::provideIcon() {
	// The rich text engine would pick the @2x image and draw it scaled to 16 px without smoothing, which looks
	// jagged with fractional scale factors (125 %, 150 %, e.g. on Windows). So the icon is added to the
	// document of the label as image with exactly 16 px in device pixels, drawn 1:1.
	QTextDocument * doc = findChild<QTextDocument*>();
	if (doc == nullptr)
		return false;
	QString path = currentIconResource();
	if (path.startsWith("qrc:"))
		path = path.mid(3);
	// ICON_SIZE * devicePixelRatio device pixels; QIcon picks the @2x variant and scales it down smoothly
	const QPixmap pm = QIcon(path).pixmap(QSize(ICON_SIZE, ICON_SIZE), devicePixelRatioF());
	if (pm.isNull())
		return false;
	doc->addResource(QTextDocument::ImageResource, QUrl(ICON_RESOURCE_NAME), QVariant(pm.toImage()));
	return true;
}


QString TooltipLabel::decoratedText(const QString & text, const QString & icon) const {
	if (text.isEmpty()) {
		// icon only, no text
		return QString("<img src=\"%1\" width=\"%2\" height=\"%2\">").arg(icon, QString::number(ICON_SIZE));
	}
	return QString(
		"<table cellspacing=\"0\" cellpadding=\"0\">"
		"<tr>"
		"<td style=\"vertical-align: middle;\">%1</td>"
		"<td style=\"vertical-align: middle; padding-left: %3px;\" width=\"%4\">"
		"<img src=\"%2\" width=\"%4\" height=\"%4\">"
		"</td>"
		"</tr>"
		"</table>").arg(text, icon, QString::number(ICON_GAP), QString::number(ICON_SIZE));
}

} // namespace QtExt
