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

#ifndef QtExt_TableCellIconH
#define QtExt_TableCellIconH

#include <QString>
#include <QWidget>

#include "QtExt_global.h"
#include "QtExt_TooltipPopupController.h"

class QTableWidget;

namespace QtExt {

/*! A small icon widget designed for use as a cell widget inside QTableWidget.
	Automatically detects its parent table and switches between normal and
	selected icon variants when the row selection changes.

	Call setNormalIcon() and setSelectedIcon() once at startup and on every
	theme change with appropriate resource paths. SVG paths are recommended
	for crisp rendering at any DPI; PNG paths also work and @2x variants are
	picked up automatically via QIcon.

	Optionally supports a rich-text tooltip popup on hover (reuses TooltipPopup).

	Usage:
	\code
	// On startup / theme change:
	QtExt::TableCellIcon::setNormalIcon("qrc:/gfx/tooltiplabel_question_light.svg");
	QtExt::TableCellIcon::setSelectedIcon("qrc:/gfx/tooltiplabel_question_dark.svg");

	// Per cell:
	auto *icon = new QtExt::TableCellIcon(this);
	icon->setTooltipText(tr("<b>Help</b><br>Some description..."));
	table->setCellWidget(row, col, icon);
	\endcode
*/
class QtExt_EXPORT TableCellIcon : public QWidget {
	Q_OBJECT
public:
	explicit TableCellIcon(QWidget * parent = nullptr);

	/*! Sets the icon resource path used in normal (unselected) state.
		Call once on startup and on each theme change.
	*/
	static void setNormalIcon(const QString & resourcePath);

	/*! Sets the icon resource path used when the parent table row is selected.
		Call once on startup and on each theme change.
	*/
	static void setSelectedIcon(const QString & resourcePath);

	/*! Sets the rich-text tooltip shown on hover. */
	void setTooltipText(const QString & text);

	/*! Returns the tooltip (rich) text. */
	const QString & tooltipText() const { return m_tooltipCtrl.content(); }

protected:
	void paintEvent(QPaintEvent * event) override;
	void showEvent(QShowEvent * event) override;
	bool event(QEvent * event) override;

private:
	/*! Returns true if this widget's row in the parent table is currently selected. */
	bool isRowSelected() const;

	/*! Icon resource path for normal state (shared by all instances). */
	static QString				m_normalIcon;
	/*! Icon resource path for selected state (shared by all instances). */
	static QString				m_selectedIcon;

	/*! Owns the hover tooltip popup and its show timer. */
	TooltipPopupController		m_tooltipCtrl;
	/*! Cached pointer to the parent QTableWidget (found in showEvent). */
	QTableWidget				*m_parentTable = nullptr;
};

} // namespace QtExt

#endif // QtExt_TableCellIconH
