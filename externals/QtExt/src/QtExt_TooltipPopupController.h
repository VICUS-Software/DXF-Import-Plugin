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

#ifndef QtExt_TooltipPopupControllerH
#define QtExt_TooltipPopupControllerH

#include <QObject>
#include <QPoint>
#include <QPointer>
#include <QString>

#include "QtExt_global.h"

class QTimer;
class QWidget;

namespace QtExt {

class TooltipPopup;

/*! Shared controller for the custom TooltipPopup hover behavior.
	Owns the popup widget and the show-delay timer so TooltipLabel,
	TooltipCheckBox and TableCellIcon don't each re-implement the lifecycle.

	Typical usage inside a QWidget subclass:
	\code
	bool MyWidget::event(QEvent *event) {
		if (event->type() == QEvent::Enter)
			m_tooltipCtrl.scheduleShow(this, QCursor::pos());
		else if (event->type() == QEvent::Leave)
			m_tooltipCtrl.hide();
		return QWidget::event(event);
	}
	\endcode
*/
class QtExt_EXPORT TooltipPopupController : public QObject {
	Q_OBJECT
public:
	explicit TooltipPopupController(QObject * parent = nullptr);
	~TooltipPopupController() override;

	/*! Sets the rich-text content shown by the popup. Empty disables the popup. */
	void setContent(const QString & richText);
	/*! Returns the current rich-text content. */
	const QString & content() const { return m_content; }
	/*! Returns true when no content is set (popup would be a no-op). */
	bool isEmpty() const { return m_content.isEmpty(); }

	/*! Schedules showing the popup below the left edge of anchor after delayMs milliseconds
		(globalPos is used when anchor is null). If another popup was hidden just before, it is
		shown without delay, so moving between labels switches popups immediately. If the popup
		is already visible, its content is refreshed without restarting the timer. When it would
		overflow the screen bottom, it is shown above anchor instead.
	*/
	void scheduleShow(QWidget * anchor, const QPoint & globalPos, int delayMs = 350);
	/*! Hides the popup and cancels any pending show. */
	void hide();

private:
	/*! Called by m_showTimer to create/position/show the popup. */
	void showNow();

	QString						m_content;
	QPoint						m_globalPos;
	QPointer<QWidget>			m_anchor;
	TooltipPopup				*m_popup = nullptr;
	QTimer						*m_showTimer = nullptr;
};

} // namespace QtExt

#endif // QtExt_TooltipPopupControllerH
