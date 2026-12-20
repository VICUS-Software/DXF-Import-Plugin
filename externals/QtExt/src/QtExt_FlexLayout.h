/*	QtExt - Qt-based utility classes and functions (extends Qt library)

	Copyright (c) 2026 - VICUS Software GmbH

	Primary authors:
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

#ifndef QtExt_FlexLayoutH
#define QtExt_FlexLayoutH

#include <vector>

#include <QWidget>

#include "QtExt_global.h"

class QScrollArea;

namespace QtExt {

/*! A container widget that arranges fixed-size child widgets in a scrollable,
	flow-based layout. Widgets are never resized; each widget occupies exactly
	its sizeHint() area.

	Two flow directions are supported:

	- \c LeftToRight: widgets are placed left to right. When the next widget
	  would exceed the available viewport width a new row is started. The row
	  height equals the maximum sizeHint height of all widgets in that row.
	  The content width always equals the viewport width (no horizontal scroll
	  bar). A vertical scroll bar appears when the total row height exceeds the
	  visible height.

	- \c TopToBottom: widgets are placed top to bottom. When the next widget
	  would exceed the available viewport height a new column is started. The
	  column width equals the maximum sizeHint width of all widgets in that
	  column. The content height always equals the viewport height (no vertical
	  scroll bar). A horizontal scroll bar appears when the total column width
	  exceeds the visible width.

	nullptr and invisible widgets are skipped during layout.
*/
class QtExt_EXPORT FlexLayout : public QWidget {
	Q_OBJECT

public:
	/*! Controls the primary flow direction of the layout. */
	enum FlowDirection {
		LeftToRight,	///< Fills rows left to right, wraps into next row; vertical scrollbar on demand.
		TopToBottom		///< Fills columns top to bottom, wraps into next column; horizontal scrollbar on demand.
	};

	explicit FlexLayout(QWidget *parent = nullptr);

	/*! Returns size needed for FlexLayout when using the current width/height based on flow direction. */
	virtual QSize sizeHint() const override;

	/*! Sets the flow direction and triggers a relayout. */
	void setFlowDirection(FlowDirection dir);

	/*! Returns the current flow direction. */
	FlowDirection flowDirection() const;

	/*! Appends \a w to the layout. Ownership is transferred to FlexLayout. */
	void addWidget(QWidget *w);

	/*! Removes all managed widgets and deletes them. */
	void clearWidgets();

	/*! Removes widget \a w from the layout and deletes it.
		Does nothing if \a w is not managed by this layout. */
	void removeWidget(QWidget *w);

	/*! Removes the slot at index \a i: deletes the widget if non-null, then erases the slot.
		All slots with index > i are shifted down by one. */
	void removeWidgetAt(int i);

	/*! Replaces the widget pointer at slot \a i with \a w (may be nullptr to mark the
		slot as detached). The old pointer is NOT deleted; the caller takes ownership. */
	void setWidget(int i, QWidget *w);

	/*! Returns the total number of managed slots (includes undocked and invisible widgets). */
	int widgetCount() const;

	/*! Returns the number of currently visible managed widgets (excludes nullptr and invisible). */
	int visibleWidgetCount() const;

	/*! Returns the managed widget pointer at index \a i (may be nullptr). */
	QWidget * widget(int i) const;

protected:
	void resizeEvent(QResizeEvent *event) override;

private:
	// Data structure that stores data for an individual item.
	struct Item {
		QWidget *w;
		int      ww; // sizeHint width
		int      wh; // sizeHint height
		int      posX;
		int      posY;
	};

	/*! Recalculates geometry for all managed child widgets. */
	void calculateLayout(QList<Item> & items, unsigned int & contentWidth, unsigned int & contentHeight) const;
	/*! Applies geometry for all managed child widgets. */
	void updateLayout();

	/*! Current flow direction. */
	FlowDirection				m_flowDirection = LeftToRight;

	/*! Scroll area providing scrolling when content overflows. */
	QScrollArea					*m_scrollArea = nullptr;

	/*! Content widget placed inside the scroll area; direct parent of all
		managed child widgets. */
	QWidget						*m_content = nullptr;

	/*! Managed child widgets. nullptr entries represent detached (undocked) slots. */
	std::vector<QWidget *>		m_widgets;


};

} // namespace QtExt

#endif // QtExt_FlexLayoutH
