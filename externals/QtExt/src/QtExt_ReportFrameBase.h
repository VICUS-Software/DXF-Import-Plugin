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

#ifndef QtExt_ReportFrameBaseH
#define QtExt_ReportFrameBaseH

#include <QRectF>

#include <memory>
#include <vector>

#include "QtExt_global.h"
#include "QtExt_ReportFrameItemBase.h"
#include "QtExt_ReportStyle.h"

class QTextDocument;
class QPaintDevice;
class QPainter;

namespace QtExt {

class Report;

/*! Abstract base class for report frames.*/
class QtExt_EXPORT ReportFrameBase {
public:
	/*! Only constructor.
		\param report Reference to report (owner).
		\param textDocument Current text document responsible for rendering text.
	*/
	ReportFrameBase(	Report* report,
						QTextDocument* textDocument);

	/*! Destructor.
		Implemented because this class is a abstract base class.
	*/
	virtual ~ReportFrameBase();

	/*! Delete all internal subframes clear the corresponding vector.*/
	void clearSubFrames();

	/*! Prepares frame for drawing. Updates the m_wholeFrameRect.
		\param paintDevice Paint device in order to calculate correct sizes.
		\param width Maximum possible width for drawing.
		Base version of update create a new wholeFrameRect based on the existing item list.
	*/
	virtual void update(QPaintDevice* paintDevice, double width);

	/*! Renders the complete frame with the given painter.
		\param p Painter for drawing.
		\param frame External frame for drawing (maximum width, height and position).
	*/
	virtual void print(QPainter * p, const QRectF & frame);

	/*! Returns the whole frame rect necessary for drawing.
		The size of the frame will be calculated by calling update for the given maximum width.
	*/
	QRectF	wholeFrameRect() const { return m_wholeFrameRect; }

	/*! Add a item to the item list.
		\return Number of items in frame after adding this one.
	*/
	size_t addItem(ReportFrameItemBase* item);

	/*! Add an item and let its role decide the space it keeps to its neighbours.

		The spacing is not passed in: it follows from what the block is, so that the whole report keeps
		one rhythm and a new item cannot invent a distance of its own. \sa ReportStyle::spacing()

		\param item The item, constructed without a space before or after.
		\param role What the item is in the rhythm of the report.
		\param paintDevice Paint device the report is laid out for.
		\return Number of items in frame after adding this one.
	*/
	size_t addItem(ReportFrameItemBase* item, ReportStyle::BlockRole role, QPaintDevice * paintDevice);

	/*! Add a two items to the item list which should be drawn side by side with given distance.
		\param itemLeft Item on left side
		\param dist Distance between the two items
		\param itemRight Item on the right side
		\return Number of items in frame after adding this one.
		The function will set the x and y positions automatically. The user must set the right width of the items.
	*/
	size_t addItems(ReportFrameItemBase* itemLeft, int dist, ReportFrameItemBase* itemRight);

	/*! Add two items drawn side by side and let their role decide the space the pair keeps.

		The pair is one block in the rhythm: the space above it is opened by the left item, the space
		below closed by the right one, so the two halves cannot drift apart. \sa addItem()

		\param itemLeft Item on the left, constructed without a space before or after.
		\param dist Distance between the two items.
		\param itemRight Item on the right, constructed without a space before or after.
		\param role What the pair is in the rhythm of the report.
		\param paintDevice Paint device the report is laid out for.
		\return Number of items in frame after adding them.
	*/
	size_t addItems(ReportFrameItemBase* itemLeft, int dist, ReportFrameItemBase* itemRight,
					ReportStyle::BlockRole role, QPaintDevice * paintDevice);

	/*! Removes all items of the frame.
		Frames that build their items in update() must call this first - update() is called
		on every layout pass, and the preview re-lays out on zoom, font or visibility changes.*/
	void clearItems() { m_items.clear(); }

	/*! Number of all items in the frame.*/
	size_t itemCount() const { return m_items.size(); }

	/*! Item with the given index. Index indicates sequence of items in frame.*/
	ReportFrameItemBase* item(size_t index);

	/*! Height the items of this frame have taken so far.

		An item drawn beside its neighbour does not advance the y position and is left out, the same rule
		update() measures the frame by. Used to tell what a frame has left of its page.
	*/
	double usedHeight() const;

	/*! Takes the leading space off the first item because this frame begins a page.

		A heading carries the distance that sets it apart from what stands above it. At the top of a page
		there is nothing above it, and printing the distance anyway pushes the first line down by a different
		amount on every page - a chapter that opens its own page starts higher than one that was pushed onto
		the next by a page break.

		Called by Report::updateFrames() after it has placed the frame, so it rebuilds nothing: it only takes
		the space off the first visible item and off the frame height. update() builds the items anew on every
		pass and restores the space with them.
	*/
	void dropLeadingSpace();

	/*! Returns semantic blocks for all visible items in this frame.*/
	std::vector<SemanticBlock> semanticBlocks() const;

	/*! True if the frame prints the table of contents of the report.
		An exporter whose format indexes the document itself replaces such a frame with a field of its
		own, because the page numbers the frame carries are the ones of the printed report. */
	virtual bool isTableOfContents() const { return false; }

	/*! Title the table of contents is printed under, empty unless isTableOfContents(). */
	virtual QString contentsTitle() const { return QString(); }

	/*! Entries of that table of contents, empty unless isTableOfContents(). */
	virtual std::vector<SemanticContentsEntry> contentsEntries() const {
		return std::vector<SemanticContentsEntry>();
	}

	/*! Calculates the number of possible subframes in case the frame can be divided.
		If the frame is indivisible it returns 1.
		\param paintDevice Paint device used for height calculations.
		\param heightFirst Rest height of the first page
		\param heightRest Height of all other pages (whole page height).
		\return Number of subframes.
	*/
	virtual unsigned int numberOfSubFrames(QPaintDevice* paintDevice, double heightFirst, double heightRest) const;

	/*! Calculates the number of possible subframes in case the frame can be divided.
		If the frame is divisible it returns a vector of subframes.
		If the frame is indivisible it returns only the main frame.
		\param paintDevice Paint device used for height calculations.
		\param heightFirst Rest height of the first page
		\param heightRest Height of all other pages (normally whole page height).
		\return List of generated subframes.
	*/
	virtual std::vector<ReportFrameBase*> subFrames(QPaintDevice* paintDevice, double heightFirst, double heightRest);

	/*! If true this frame will always be on a new page.*/
	bool			m_onNewPage;

	/*! This flag marks if a report should be hidden or not in the report manager class. */
	bool			m_isHidden;

	/*! Returns whether item rectangles are visualized.
		\return True if item rectangles are drawn.
	*/
	bool drawItemRect() const;

	/*! Enables or disables visualization of item rectangles.
		\param newDrawItemRect New visualization state.
	*/
	void setDrawItemRect(bool newDrawItemRect);

protected:
	/*! Space a block of the given role keeps here: what ReportStyle states for it, collapsed against
		the block it follows. \sa addItem()
	*/
	ReportStyle::BlockSpacing resolveSpacing(ReportStyle::BlockRole role, QPaintDevice * paintDevice);

	Report*												m_report;				///< Reference to report.
	QTextDocument*										m_textDocument;			///< Pointer to text document object responsible for rendering text and images.
	QRectF												m_wholeFrameRect;		///< Rectangle of the whole area.
	std::vector<std::shared_ptr<ReportFrameItemBase>>	m_items;				///< List of items to be drawn.
	std::vector<ReportFrameBase*>						m_currentSubFrames;		///< Subframes created by subFrames().
	bool												m_drawItemRect = false;	///< If true item rectangles are visualized.

	/*! Create a list of frame numbers that fits in the given page heights.
		\param paintDevice Used paint device. Necessary for height calculations
		\param heightFirst Rest height of the current page
		\param heightRest Height of an empty page
		The vector contains the numbers of the last frame that fits on a page.
		It must contain at least the number of the last subframe.
		A subframe consists of all items between two page breaks.
	*/
	std::vector<size_t> lastItemOnPageList(QPaintDevice* paintDevice, double heightFirst, double heightRest) const;
};

} // namespace QtExt

#endif // QtExt_ReportFrameBaseH
