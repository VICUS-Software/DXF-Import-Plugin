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

#include "QtExt_TooltipEventFilter.h"

#include <QAbstractButton>
#include <QHelpEvent>
#include <QMouseEvent>
#include <QTextDocument>
#include <QWidget>

namespace QtExt {

TooltipEventFilter::TooltipEventFilter(QObject * parent) :
	QObject(parent)
{
}


bool TooltipEventFilter::eventFilter(QObject * watched, QEvent * event) {
	switch (event->type()) {
		case QEvent::ToolTip : {
			QWidget * w = qobject_cast<QWidget *>(watched);
			// widgets without own tooltip either let the event propagate to their parent or show
			// their own (item) tooltips via QToolTip - leave both to Qt
			if (w == nullptr || w->toolTip().isEmpty())
				return false;
			QHelpEvent * he = static_cast<QHelpEvent *>(event);
			// popup already shown for this widget: Qt re-sends tooltip events when the mouse rests again
			if (w == m_widget && !m_atCursor)
				return true;
			m_ctrl.hide();
			m_active = true;
			m_widget = w;
			m_globalPos = he->globalPos();
			m_atCursor = qobject_cast<QAbstractButton *>(w) == nullptr || w->height() > MAX_ANCHOR_HEIGHT;
			m_ctrl.setContent(toRichText(w->toolTip()));
			// QEvent::ToolTip already arrives after Qt's tooltip delay, so show without further delay
			m_ctrl.scheduleShow(m_atCursor ? nullptr : w, m_globalPos, 0);
			return true;
		}

		case QEvent::ToolTipChange :
			if (watched == m_widget) {
				if (m_widget->toolTip().isEmpty())
					hideTip();
				else
					m_ctrl.setContent(toRichText(m_widget->toolTip()));
			}
		break;

		case QEvent::MouseMove :
			// also hides the popup of a widget deleted meanwhile
			if (m_active && (m_widget == nullptr || (m_atCursor &&
				(static_cast<QMouseEvent *>(event)->globalPosition().toPoint() - m_globalPos).manhattanLength() > MAX_CURSOR_MOVE)))
			{
				hideTip();
			}
		break;

		case QEvent::Leave :
		case QEvent::Hide :
		case QEvent::EnabledChange :
			if (watched == m_widget)
				hideTip();
		break;

		case QEvent::MouseButtonPress :
		case QEvent::MouseButtonDblClick :
		case QEvent::Wheel :
		case QEvent::KeyPress :
		case QEvent::WindowDeactivate :
		case QEvent::ApplicationDeactivate :
			if (m_active)
				hideTip();
		break;

		default : ;
	}
	return false;
}


// *** PRIVATE FUNCTIONS ***

void TooltipEventFilter::hideTip() {
	m_ctrl.hide();
	m_active = false;
	m_widget = nullptr;
}


QString TooltipEventFilter::toRichText(const QString & toolTip) {
	if (Qt::mightBeRichText(toolTip))
		return toolTip;
	return toolTip.toHtmlEscaped().replace('\n', "<br>");
}

} // namespace QtExt
