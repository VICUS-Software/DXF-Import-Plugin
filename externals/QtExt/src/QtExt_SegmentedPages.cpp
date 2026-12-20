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

#include "QtExt_SegmentedPages.h"

#include <QStackedLayout>
#include <QVBoxLayout>

#include "QtExt_SegmentedControl.h"

namespace QtExt {

namespace {

/*! Stacked layout that takes all sizes from the current page.
	QStackedLayout uses the largest page for size hint, minimum size and height for width, and it does not
	reimplement expandingDirections(), so that every QStackedWidget expands regardless of its pages.
*/
class PageLayout : public QStackedLayout {
public:
	explicit PageLayout(QWidget * parent) :
		QStackedLayout(parent)
	{
		setContentsMargins(0, 0, 0, 0);
	}

	QSize sizeHint() const override {
		const QLayoutItem * item = currentItem();
		return item != nullptr ? item->sizeHint() : QSize(0, 0);
	}

	QSize minimumSize() const override {
		const QLayoutItem * item = currentItem();
		return item != nullptr ? item->minimumSize() : QSize(0, 0);
	}

	Qt::Orientations expandingDirections() const override {
		const QLayoutItem * item = currentItem();
		return item != nullptr ? item->expandingDirections() : Qt::Orientations();
	}

	bool hasHeightForWidth() const override {
		const QLayoutItem * item = currentItem();
		return item != nullptr && item->hasHeightForWidth();
	}

	int heightForWidth(int width) const override {
		const QLayoutItem * item = currentItem();
		return item != nullptr ? item->heightForWidth(width) : -1;
	}

private:
	QLayoutItem * currentItem() const {
		const int index = currentIndex();
		return index < 0 ? nullptr : itemAt(index);
	}
};

} // namespace


SegmentedPages::SegmentedPages(QWidget * parent) :
	QWidget(parent),
	m_segments(new SegmentedControl(this)),
	m_pageContainer(new QWidget(this))
{
	new PageLayout(m_pageContainer);
	QVBoxLayout * lay = new QVBoxLayout(this);
	lay->setContentsMargins(0, 0, 0, 0);
	lay->addWidget(m_segments);
	lay->addWidget(m_pageContainer);
	m_segments->setVisible(false);

	connect(m_segments, &SegmentedControl::currentIndexChanged, this, &SegmentedPages::onSegmentChanged);
	connect(m_segments, &SegmentedControl::segmentClicked, this, &SegmentedPages::segmentClicked);
}


int SegmentedPages::addPage(QWidget * page, const QString & text, const QIcon & icon) {
	Q_ASSERT(page != nullptr);
	const int index = m_segments->addSegment(text, icon);
	QStackedLayout * pages = static_cast<QStackedLayout *>(m_pageContainer->layout());
	pages->addWidget(page);
	Q_ASSERT(pages->indexOf(page) == index);
	m_segmentVisible.push_back(true);
	updateSegmentBarVisibility();
	m_pageContainer->updateGeometry();
	return index;
}


int SegmentedPages::count() const {
	return m_segments->count();
}


int SegmentedPages::currentIndex() const {
	return m_segments->currentIndex();
}


QWidget * SegmentedPages::currentWidget() const {
	return static_cast<QStackedLayout *>(m_pageContainer->layout())->currentWidget();
}


QWidget * SegmentedPages::widget(int index) const {
	return static_cast<QStackedLayout *>(m_pageContainer->layout())->widget(index);
}


int SegmentedPages::indexOf(const QWidget * page) const {
	return static_cast<QStackedLayout *>(m_pageContainer->layout())->indexOf(page);
}


void SegmentedPages::setSegmentText(int index, const QString & text) {
	m_segments->setSegmentText(index, text);
}


void SegmentedPages::setSegmentIcon(int index, const QIcon & icon) {
	m_segments->setSegmentIcon(index, icon);
}


void SegmentedPages::setSegmentToolTip(int index, const QString & toolTip) {
	m_segments->setSegmentToolTip(index, toolTip);
}


void SegmentedPages::setSegmentEnabled(int index, bool enabled) {
	m_segments->setSegmentEnabled(index, enabled);
}


void SegmentedPages::setSegmentVisible(int index, bool visible) {
	if (index < 0 || index >= count())
		return;
	m_segmentVisible[(size_t)index] = visible;
	m_segments->setSegmentVisible(index, visible);
	updateSegmentBarVisibility();
}


void SegmentedPages::setCurrentIndex(int index) {
	// the segment drives the page, see onSegmentChanged()
	m_segments->setCurrentIndex(index);
}


void SegmentedPages::onSegmentChanged(int index) {
	QStackedLayout * pages = static_cast<QStackedLayout *>(m_pageContainer->layout());
	pages->setCurrentIndex(index);
	// the sizes depend on the current page, the parent layouts must ask again
	pages->invalidate();
	m_pageContainer->updateGeometry();
	emit currentChanged(index);
}


void SegmentedPages::updateSegmentBarVisibility() {
	int visibleCount = 0;
	for (bool visible : m_segmentVisible)
		if (visible)
			++visibleCount;
	m_segments->setVisible(visibleCount > 1);
}

} // namespace QtExt
