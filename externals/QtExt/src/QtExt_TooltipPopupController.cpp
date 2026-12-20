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

#include "QtExt_TooltipPopupController.h"

#include <QApplication>
#include <QElapsedTimer>
#include <QScreen>
#include <QTimer>
#include <QWidget>

#include "QtExt_TooltipPopup.h"

namespace QtExt {

/*! Popups hidden less than this many milliseconds ago let the next popup show without delay. */
static const int QUICK_SWITCH_MS = 400;

/*! Measures the time since any popup was last hidden. */
static QElapsedTimer s_sinceLastHide;

TooltipPopupController::TooltipPopupController(QObject * parent) :
	QObject(parent)
{
}


TooltipPopupController::~TooltipPopupController() {
	// Popup is a top-level window with no Qt parent, so it must be deleted manually.
	delete m_popup;
}


void TooltipPopupController::setContent(const QString & richText) {
	m_content = richText;
	if (m_popup != nullptr && m_popup->isVisible())
		m_popup->setContent(m_content);
}


void TooltipPopupController::scheduleShow(QWidget * anchor, const QPoint & globalPos, int delayMs) {
	if (m_content.isEmpty())
		return;
	m_anchor = anchor;
	m_globalPos = globalPos;

	if (m_popup == nullptr) {
		m_popup = new TooltipPopup();
		m_showTimer = new QTimer(this);
		m_showTimer->setSingleShot(true);
		connect(m_showTimer, &QTimer::timeout, this, &TooltipPopupController::showNow);
	}

	// If already visible, just refresh content — don't restart the delay.
	if (m_popup->isVisible()) {
		m_popup->setContent(m_content);
		return;
	}

	if (s_sinceLastHide.isValid() && s_sinceLastHide.elapsed() < QUICK_SWITCH_MS)
		delayMs = 0;
	m_showTimer->stop();
	m_showTimer->setInterval(delayMs);
	m_showTimer->start();
}


void TooltipPopupController::hide() {
	if (m_showTimer != nullptr)
		m_showTimer->stop();
	if (m_popup != nullptr && m_popup->isVisible()) {
		m_popup->hide();
		s_sinceLastHide.start();
	}
}


// *** PRIVATE FUNCTIONS ***


void TooltipPopupController::showNow() {
	if (m_popup == nullptr || m_content.isEmpty())
		return;

	m_popup->setContent(m_content);
	m_popup->updateStyle();
	m_popup->adjustSize();

	// Position below the left edge of the anchor widget
	QPoint pos = m_globalPos + QPoint(0, 20);
	if (m_anchor != nullptr) {
		// align the card, not its shadow margin, with the anchor
		const int m = TooltipPopup::shadowMargin();
		pos = m_anchor->mapToGlobal(QPoint(-m, m_anchor->height() + 4 - m));
	}

	// Keep popup on screen
	QScreen *screen = QApplication::screenAt(pos);
	if (screen != nullptr) {
		QRect screenRect = screen->availableGeometry();
		if (pos.x() + m_popup->width() > screenRect.right())
			pos.setX(screenRect.right() - m_popup->width());
		if (pos.y() + m_popup->height() > screenRect.bottom()) {
			if (m_anchor != nullptr)
				pos = m_anchor->mapToGlobal(QPoint(-TooltipPopup::shadowMargin(),
												   -m_popup->height() - 4 + TooltipPopup::shadowMargin()));
			else
				pos.setY(m_globalPos.y() - m_popup->height() - 4 + TooltipPopup::shadowMargin());
		}
	}

	m_popup->move(pos);
	m_popup->show();
}

} // namespace QtExt
