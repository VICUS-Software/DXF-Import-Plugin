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

#ifndef QtExt_TooltipEventFilterH
#define QtExt_TooltipEventFilterH

#include <QObject>
#include <QPoint>
#include <QPointer>

#include "QtExt_global.h"
#include "QtExt_TooltipPopupController.h"

class QWidget;

namespace QtExt {

/*! Application-wide event filter that shows ordinary widget tooltips (QWidget::toolTip(), e.g. of
	buttons and tool bar buttons) in the TooltipPopup card instead of the native QToolTip.
	Widgets without a widget tooltip that handle tooltip events themselves (item views, tab bars,
	menus, charts calling QToolTip::showText()) keep using QToolTip.

	Install once after the QApplication has been created:
	\code
	qApp->installEventFilter(new QtExt::TooltipEventFilter(qApp));
	\endcode
*/
class QtExt_EXPORT TooltipEventFilter : public QObject {
	Q_OBJECT
public:
	explicit TooltipEventFilter(QObject * parent = nullptr);

	/*! Replaces QEvent::ToolTip handling of widgets with a tooltip and hides the popup on
		leave, click, key press, wheel and window deactivation.
	*/
	bool eventFilter(QObject * watched, QEvent * event) override;

private:
	/*! Hides the popup and forgets the widget. */
	void hideTip();
	/*! Converts plain-text tooltips to rich text (escaped, line breaks kept); rich text is returned unchanged. */
	static QString toRichText(const QString & toolTip);

	/*! Buttons up to this height get the popup below their left edge, all other widgets at the cursor. */
	static constexpr int	MAX_ANCHOR_HEIGHT = 60;
	/*! A popup shown at the cursor is hidden once the mouse moved further than this (manhattan length). */
	static constexpr int	MAX_CURSOR_MOVE = 12;

	/*! Shows the popup. */
	TooltipPopupController	m_ctrl;
	/*! Widget whose tooltip is currently shown/scheduled. */
	QPointer<QWidget>		m_widget;
	/*! True while a popup is shown or scheduled. */
	bool					m_active = false;
	/*! True if the popup is positioned at the cursor (not anchored below the widget). */
	bool					m_atCursor = false;
	/*! Global cursor position when the popup was requested. */
	QPoint					m_globalPos;
};

} // namespace QtExt

#endif // QtExt_TooltipEventFilterH
