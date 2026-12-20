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

#include <fstream>

#include "QtExt_ReportFrameBase.h"

#include <algorithm>

#include "QtExt_Report.h"
#include "QtExt_TextProperties.h"
#include "QtExt_Logger.h"

namespace QtExt {

ReportFrameBase::ReportFrameBase(	Report* report, QTextDocument* textDocument ) :
	m_onNewPage(false),
	m_isHidden(false),
	m_report(report),
	m_textDocument(textDocument)
{
}

ReportFrameBase::~ReportFrameBase() {
	clearSubFrames();
}

void ReportFrameBase::clearSubFrames() {
	for(ReportFrameBase* subFrame : m_currentSubFrames) {
		delete subFrame;
	}
	m_currentSubFrames.clear();
}

void ReportFrameBase::update(QPaintDevice* , double width) {
	Logger::instance() << std::string("Frame: ") + typeid(*this).name();
	qreal height = 0;
	for(auto& item : m_items) {
		if(item->isVisible()) {
			// rect() also sizes the item for drawing, so it is asked for every item; but an item drawn side by
			// side with the next one shares its height (see addItems()) and one drawn over others takes none
			const double itemHeight = item->rect().height();
			if (!item->noYStep())
				height += itemHeight;
			Logger::instance() << item->posText();
		}
	}
	m_wholeFrameRect = QRectF(0, 0, width, height);
}

void ReportFrameBase::print(QPainter * p, const QRectF & frame) {
	QPointF pos = frame.topLeft();
	for(auto& item : m_items) {
		if(item->isVisible())
			item->draw(p, pos);
	}
}

size_t ReportFrameBase::addItem(ReportFrameItemBase* item) {
	item->setDrawItemRect(m_drawItemRect);
	m_items.push_back(std::shared_ptr<ReportFrameItemBase>(item));
	return m_items.size() - 1;
}

ReportStyle::BlockSpacing ReportFrameBase::resolveSpacing(ReportStyle::BlockRole role, QPaintDevice * paintDevice) {
	ReportStyle::BlockSpacing space =
			ReportStyle::spacing(role, m_report->m_textProperties, *m_textDocument, paintDevice);

	// the block this one follows - an item drawn beside the next one does not advance the page and is
	// therefore not what this item stands under
	ReportFrameItemBase * previous = nullptr;
	for (auto it = m_items.rbegin(); it != m_items.rend(); ++it) {
		if (!(*it)->isVisible() || (*it)->noYStep())
			continue;
		previous = it->get();
		break;
	}
	if (previous == nullptr)
		return space;

	// Two distances never add up: where a block that keeps a space above follows one that keeps a space
	// below, the larger of the two stands, not their sum. Added together, the gap before a heading would
	// depend on what happens to precede it, and the same heading would sit differently on every page.
	if (space.m_before > 0) {
		space.m_before = std::max(space.m_before, previous->spaceAfter());
		previous->setSpaceAfter(0);
	}

	// A note explains the block above it, so it binds to that block: the gap that block keeps to an
	// unrelated one is too much between the two. Handled here because only the frame knows what stands
	// before an item - the item itself cannot.
	if (role == ReportStyle::BR_Note)
		previous->setSpaceAfter(ReportStyle::BOUND_GAP_FACTOR*previous->spaceAfter());

	return space;
}


size_t ReportFrameBase::addItem(ReportFrameItemBase* item, ReportStyle::BlockRole role, QPaintDevice * paintDevice) {
	const ReportStyle::BlockSpacing space = resolveSpacing(role, paintDevice);
	item->setSpaceBefore(space.m_before);
	item->setSpaceAfter(space.m_after);
	return addItem(item);
}


size_t ReportFrameBase::addItems(ReportFrameItemBase* itemLeft, int dist, ReportFrameItemBase* itemRight,
								 ReportStyle::BlockRole role, QPaintDevice * paintDevice) {
	const ReportStyle::BlockSpacing space = resolveSpacing(role, paintDevice);
	// The pair is one block: the left item is drawn beside the right one and does not advance the page,
	// so it opens the gap above and the right item closes the one below.
	itemLeft->setSpaceBefore(space.m_before);
	itemLeft->setSpaceAfter(0);
	itemRight->setSpaceBefore(0);
	itemRight->setSpaceAfter(space.m_after);

	return addItems(itemLeft, dist, itemRight);
}


size_t ReportFrameBase::addItems(ReportFrameItemBase* itemLeft, int dist, ReportFrameItemBase* itemRight) {
	itemLeft->setDrawItemRect(m_drawItemRect);
	itemRight->setDrawItemRect(m_drawItemRect);
	itemLeft->setNoYStep(true);

	// Both halves are drawn from the same y, but only the right one steps the page on. Where the left is
	// the taller of the two, its overhang is added below the right one - without it whatever follows the
	// pair is laid over the last rows of the left item.
	const double leftHeight = itemLeft->rect().height() - itemLeft->spaceBefore() - itemLeft->spaceAfter();
	const double rightHeight = itemRight->rect().height() - itemRight->spaceBefore() - itemRight->spaceAfter();
	if (leftHeight > rightHeight)
		itemRight->setSpaceAfter(itemRight->spaceAfter() + leftHeight - rightHeight);

	m_items.push_back(std::shared_ptr<ReportFrameItemBase>(itemLeft));
	itemRight->setXPos(itemLeft->rect().width() + dist);
	m_items.push_back(std::shared_ptr<ReportFrameItemBase>(itemRight));
	return m_items.size() - 1;
}

void ReportFrameBase::dropLeadingSpace() {
	for(auto& item : m_items) {
		if(!item->isVisible())
			continue;

		// only the first visible item begins the page; an item that shares its line with the next one
		// (addItems()) is that one as well - it is drawn first
		const double leading = item->spaceBefore();
		if(leading > 0) {
			item->setSpaceBefore(0);
			m_wholeFrameRect.setHeight(std::max(0.0, m_wholeFrameRect.height() - leading));
		}
		return;
	}
}

ReportFrameItemBase* ReportFrameBase::item(size_t index) {
	Q_ASSERT(index < m_items.size());
	return m_items[index].get();
}

double ReportFrameBase::usedHeight() const {
	double used = 0;
	for (const std::shared_ptr<ReportFrameItemBase> & item : m_items) {
		if (!item->noYStep())
			used += item->rect().height();
	}
	return used;
}

std::vector<SemanticBlock> ReportFrameBase::semanticBlocks() const {
	std::vector<SemanticBlock> blocks;
	for(const auto & item : m_items) {
		if(!item->isVisible())
			continue;
		const size_t firstNew = blocks.size();
		item->appendSemanticBlocks(blocks);
		// Stamp the printed geometry onto whatever the item appended. m_currentRect is up to date
		// here because update() asked every item for its rect() before the export collects.
		for(size_t i = firstNew; i < blocks.size(); ++i) {
			blocks[i].m_drawnSizeDevicePx = item->contentRect().size();
			blocks[i].m_spaceBeforeDevicePx = item->spaceBefore();
			blocks[i].m_spaceAfterDevicePx = item->spaceAfter();
			blocks[i].m_besideNext = item->noYStep();
		}
	}
	return blocks;
}

unsigned int ReportFrameBase::numberOfSubFrames(QPaintDevice* paintDevice, double heightFirst, double heightRest) const {
	return (unsigned int)lastItemOnPageList(paintDevice, heightFirst, heightRest).size();
}

std::vector<ReportFrameBase*> ReportFrameBase::subFrames(QPaintDevice* paintDevice, double heightFirst, double heightRest) {
	clearSubFrames();
	std::vector<size_t> liop = lastItemOnPageList(paintDevice, heightFirst, heightRest);
	if(liop.size() == 1)
		return m_currentSubFrames;

	size_t start = 0;
	for(size_t index : liop) {
		ReportFrameBase* frame = new ReportFrameBase(m_report, m_textDocument);
		for(size_t i=start; i<=index; ++i) {
			frame->m_items.push_back(m_items[i]);
		}
		m_currentSubFrames.push_back(frame);
		start = index + 1;
	}
	return m_currentSubFrames;
}

bool ReportFrameBase::drawItemRect() const {
	return m_drawItemRect;
}

void ReportFrameBase::setDrawItemRect(bool newDrawItemRect) {
	m_drawItemRect = newDrawItemRect;
	for(auto item : m_items) {
		item->setDrawItemRect(m_drawItemRect);
	}
}

std::vector<size_t> ReportFrameBase::lastItemOnPageList(QPaintDevice* , double heightFirst, double heightRest) const {
	// create list of heights of sections between possible page breaks
	// such a section can be called subframe
	double currentHeight = 0;
	double totalHeight = 0;
	std::vector<qreal> itemHeights(m_items.size());
	for(size_t i =0; i<m_items.size(); ++i) {
		// an item drawn side by side with the next one shares its height, see addItems()
		itemHeights[i] = m_items[i]->noYStep() ? 0 : m_items[i]->rect().height();
	}

	std::vector<std::pair<double,size_t>> heightList;
	for(size_t i =0; i<m_items.size(); ++i) {
		qreal currItemHeight = itemHeights[i];
		currentHeight += currItemHeight;
		totalHeight += currItemHeight;
		if(m_items[i]->canPageBreakAfter()) {
			heightList.push_back({currentHeight,i});
			currentHeight = 0;
		}
	}

	// height list can be empty if no page break exist
	// in this case we have only one frame block
	if(heightList.empty()) {
		heightList.push_back({totalHeight, m_items.size() - 1});
	}
	else {
		// Check if all frames are added to height list
		// if not, add all missing frame heights
		if(heightList.back().second < m_items.size() - 1) {
			double lastHeight = 0;
			for(size_t i=heightList.back().second+1; i<m_items.size(); ++i)
				lastHeight += itemHeights[i];
			heightList.push_back({lastHeight,m_items.size()-1});
		}
	}

	// if we have only one height or the total subframe block fits in the currently available height.
	// return the number of the last subframe
	if(heightList.size() == 1 || totalHeight <= heightFirst)
		return std::vector<size_t>(1, m_items.size() - 1);

	// find out how many subframes fits on the available size of the current page
	// the first page have a different free area
	std::vector<size_t> lastItemOnPage;
	bool firstPage = true;
	currentHeight = 0;   // contains height of the current set of subframes
	for(size_t i=0; i<heightList.size(); ++i) {
		std::pair<double,size_t>& hi = heightList[i];
		currentHeight += hi.first; // add height of the current subframe to current height
		if(i==0 && hi.first >= heightFirst)
			firstPage = false;
		// check for first page - avalable height is
		if(firstPage ) {
			// height of the current set of subframes is bigger than available height
			if(currentHeight >= heightFirst) {
				// its the first subframe - add only this
				if(i==0) {
					lastItemOnPage.push_back(hi.second);
					currentHeight = 0;
				}
				// we have a set of subframes - add all except the last one
				// and set the current height to the last one
				else {
					lastItemOnPage.push_back(heightList[i-1].second);
					currentHeight = hi.first;
				}
				// the first page is filled - go further to other pages
				firstPage = false;
			}
		}
		// first page is filled check for other pages
		else {
			if(currentHeight >= heightRest) {
				if(i==0) {
					lastItemOnPage.push_back(hi.second);
					currentHeight = 0;
				}
				else {
					lastItemOnPage.push_back(heightList[i-1].second);
					currentHeight = hi.first;
				}
			}
		}
	}
	if(lastItemOnPage.empty() || lastItemOnPage.back() < heightList.back().second)
		lastItemOnPage.push_back(heightList.back().second);

	return lastItemOnPage;
}


} // namespace QtExt {
