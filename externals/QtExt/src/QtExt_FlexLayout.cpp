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

#include "QtExt_FlexLayout.h"

#include <algorithm>

#include <QResizeEvent>
#include <QScrollArea>
#include <QVBoxLayout>

namespace QtExt {

FlexLayout::FlexLayout(QWidget *parent) :
	QWidget(parent)
{
	m_content    = new QWidget;

	m_scrollArea = new QScrollArea(this);
	m_scrollArea->setFrameShape(QFrame::NoFrame);
	m_scrollArea->setWidgetResizable(false);
	m_scrollArea->setWidget(m_content);

	// Scroll bar policies are adjusted in updateLayout() when the flow
	// direction is first applied; initialise to the LeftToRight defaults.
	m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	m_scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

	QVBoxLayout *layout = new QVBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(0);
	layout->addWidget(m_scrollArea);
}


void FlexLayout::setFlowDirection(FlowDirection dir) {
	if (m_flowDirection == dir)
		return;
	m_flowDirection = dir;
	updateLayout();
}


FlexLayout::FlowDirection FlexLayout::flowDirection() const {
	return m_flowDirection;
}


void FlexLayout::addWidget(QWidget *w) {
	w->setParent(m_content);
	m_widgets.push_back(w);
	w->show();
	updateLayout();
}


void FlexLayout::clearWidgets() {
	for (QWidget *w : m_widgets)
		delete w;
	m_widgets.clear();
	updateLayout();
}


void FlexLayout::removeWidget(QWidget *w) {
	auto it = std::find(m_widgets.begin(), m_widgets.end(), w);
	if (it == m_widgets.end())
		return;
	m_widgets.erase(it);
	delete w;
	updateLayout();
}


void FlexLayout::removeWidgetAt(int i) {
	QWidget *w = m_widgets[(std::size_t)i];
	delete w; // nullptr-safe
	m_widgets.erase(m_widgets.begin() + i);
	updateLayout();
}


void FlexLayout::setWidget(int i, QWidget *w) {
	m_widgets[(std::size_t)i] = w;
	updateLayout();
}


int FlexLayout::widgetCount() const {
	return (int)m_widgets.size();
}


int FlexLayout::visibleWidgetCount() const {
	int count = 0;
	for (QWidget *w : m_widgets) {
		if (w != nullptr && w->isVisibleTo(this))
			++count;
	}
	return count;
}


QWidget * FlexLayout::widget(int i) const {
	return m_widgets[(std::size_t)i];
}


void FlexLayout::resizeEvent(QResizeEvent *event) {
	QWidget::resizeEvent(event);
	updateLayout();
}


void FlexLayout::calculateLayout(QList<Item> & items, unsigned int & contentWidth, unsigned int & contentHeight) const {
	items.reserve(m_widgets.size());
	for (QWidget *w : m_widgets) {
		if (w == nullptr || !w->isVisibleTo(this))
			continue;
		QSize sh = w->size();
		QSize sh2 = w->minimumSize();
		sh.setWidth( std::max(sh.width(), sh2.width()));
		sh.setHeight( std::max(sh.height(), sh2.height()));
		items.push_back({w, std::max(sh.width(), 1), std::max(sh.height(), 1), 0, 0});
	}

	if (m_flowDirection == LeftToRight) {
		// No horizontal scroll bar; content width == viewport width.
		m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
		m_scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

		// get content width of parent widget
		QWidget * p = (QWidget*)parent();
		int W = p->contentsRect().width(); //m_scrollArea->viewport()->width();
		if (W <= 0)
			return;

		contentWidth = W;
		if (items.empty()) {
			contentHeight = 0;
			return;
		}

		// First pass: assign each item to a row and compute row heights.
		// A new row is started whenever the next widget would not fit on the
		// current row (unless the row is still empty, in which case the widget
		// always occupies a full row regardless of its width).
		int x         = 0;
		int y         = 0;
		int rowHeight = 0;

		// Collect (x, y) positions for each item in the same pass.
		for (int i = 0; i < items.size(); ++i) {
			Item &item = items[i];

			// Start a new row if the widget does not fit and the row is not empty.
			if (x > 0 && x + item.ww > W) {
				y         += rowHeight + 6;
				x         = 0;
				rowHeight = 0;
			}

			item.posX  = x;
			item.posY  = y;
			x         += item.ww + 6;
			rowHeight  = std::max(rowHeight, item.wh);
		}
		contentWidth = W;
		int totalHeight = y + rowHeight;
		contentHeight = totalHeight;

	}
	else { // TopToBottom
		// No vertical scroll bar; content height == viewport height.
		m_scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
		m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);

		int H = m_scrollArea->viewport()->height();
		if (H <= 0)
			return;

		contentHeight = H;
		if (items.empty()) {
			contentWidth = 0;
			return;
		}

		// First pass: assign each item to a column and compute column widths.
		// A new column is started whenever the next widget would not fit in the
		// current column (unless the column is still empty).
		int x        = 0;
		int y        = 0;
		int colWidth = 0;

		for (int i = 0; i < items.size(); ++i) {
			Item &item = items[i];

			// Start a new column if the widget does not fit and the column is not empty.
			if (y > 0 && y + item.wh > H) {
				x        += colWidth + 6;
				y        = 0;
				colWidth = 0;
			}

			item.posX   = x;
			item.posY   = y;
			y           += item.wh + 6;
			colWidth   = std::max(colWidth, item.ww);
		}
		int totalWidth = x + colWidth;
		contentWidth = totalWidth;
	}
}


void FlexLayout::updateLayout() {
	QList<Item> items;
	unsigned int W,H;
	calculateLayout(items, W, H);
	m_content->resize(W, H);
	for (int i = 0; i < items.size(); ++i)
		items[i].w->setGeometry(items[i].posX, items[i].posY, items[i].ww, items[i].wh);
}


QSize FlexLayout::sizeHint() const {
	// QSize s = QWidget::sizeHint();
	QList<Item> items;
	unsigned int W,H;
	calculateLayout(items, W, H);
	return QSize(W+2,H+2);
}


} // namespace QtExt
