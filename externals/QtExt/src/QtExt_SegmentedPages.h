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

#ifndef QtExt_SegmentedPagesH
#define QtExt_SegmentedPagesH

#include <QIcon>
#include <QString>
#include <QWidget>

#include <vector>

#include "QtExt_global.h"

namespace QtExt {

class SegmentedControl;

/*! Pages with a segmented control on top to switch between them, one segment per page.

	Unlike QStackedWidget, only the current page determines size hint, minimum size, height for width and whether
	the widget expands. A short page therefore leaves no empty space that the tallest page would need, and the
	widget only takes extra space if the current page expands (e.g. contains a table or a vertical spacer).

	Segments can be hidden, e.g. to show only the sub-modes of the current tool. The segment bar is hidden
	automatically when less than two segments are visible. The current page may have a hidden segment.
*/
class QtExt_EXPORT SegmentedPages : public QWidget {
	Q_OBJECT
	Q_PROPERTY(int currentIndex READ currentIndex WRITE setCurrentIndex NOTIFY currentChanged)
public:
	explicit SegmentedPages(QWidget * parent = nullptr);

	/*! Appends a page with its segment and returns its index. The widget takes ownership of the page.
		The first page becomes current without signal.
	*/
	int addPage(QWidget * page, const QString & text, const QIcon & icon = QIcon());

	/*! Returns the number of pages. */
	int count() const;

	/*! Returns the index of the current page, -1 if there are no pages. */
	int currentIndex() const;

	/*! Returns the current page, nullptr if there are no pages. */
	QWidget * currentWidget() const;

	/*! Returns the page with the given index, nullptr for invalid indexes. */
	QWidget * widget(int index) const;

	/*! Returns the index of the page, -1 if it is not a page of this widget. */
	int indexOf(const QWidget * page) const;

	/*! Changes the segment text, needed for run-time switching of the language. */
	void setSegmentText(int index, const QString & text);

	/*! Changes the segment icon. */
	void setSegmentIcon(int index, const QIcon & icon);

	/*! Sets the tooltip of a segment. */
	void setSegmentToolTip(int index, const QString & toolTip);

	/*! Disabled segments cannot be clicked, the page itself and its enabled state are not affected. */
	void setSegmentEnabled(int index, bool enabled);

	/*! Hidden segments take no space, the page can still be made current with setCurrentIndex(). */
	void setSegmentVisible(int index, bool visible);

public slots:
	/*! Shows a page, also one with a hidden or disabled segment. Invalid indexes are ignored. */
	void setCurrentIndex(int index);

signals:
	/*! Emitted when the current page changes, by a click or by setCurrentIndex(). */
	void currentChanged(int index);

	/*! Emitted when the user clicks a segment (also the current one), after currentChanged(). */
	void segmentClicked(int index);

private:
	/*! Shows the page of the current segment and recomputes the size. */
	void onSegmentChanged(int index);

	/*! Shows the segment bar only if there is a choice. */
	void updateSegmentBarVisibility();

	/*! Segment bar. */
	SegmentedControl	*m_segments = nullptr;
	/*! Holds the pages, its layout sizes it by the current page only. */
	QWidget				*m_pageContainer = nullptr;
	/*! Visibility of the segments, the segment bar is hidden with less than two. */
	std::vector<bool>	m_segmentVisible;
};

} // namespace QtExt


#endif // QtExt_SegmentedPagesH
