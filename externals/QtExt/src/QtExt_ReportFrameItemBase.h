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

#ifndef QtExt_ReportFrameItemBaseH
#define QtExt_ReportFrameItemBaseH

#include <QByteArray>
#include <QColor>
#include <QRectF>
#include <QString>
#include <QStringList>

#include <string>
#include <utility>
#include <vector>

#include "QtExt_global.h"
#include "QtExt_Table.h"

class QPainter;
class QPaintDevice;

namespace QtExt {

/*! Type of semantic content exported from a report frame item. */
enum class SemanticBlockType {
	Unsupported,	///< Item has no dedicated semantic export support.
	Text,			///< Textual content block.
	Table,			///< Table content block.
	Chart,			///< Chart image block.
	Figure,			///< Figure or sketch image block.
	PageBreak		///< Explicit page break marker.
};

/*! The cover page of a report: the coloured band at the top of the sheet with the title block on it, the
	figure below it and the project, the result and the facts at the foot of the page.

	Handed over as data, not as ready-made markup: every format expresses a shaded area differently,
	and the colours that read on the band are not the ones that read on the page. An exporter that
	cannot paint an area ignores it and prints the title as ordinary text. See ReportFrameItemCover,
	which paints the same cover for the printed report.
*/
struct QtExt_EXPORT SemanticCoverBand {
	QColor		m_color;							///< Colour of the band; invalid means there is none.
	double		m_heightMM				= 0;		///< Height of the band in the printed cover in [mm].
	QColor		m_ruleColor;						///< Colour of the rule along the lower edge.
	double		m_ruleMM				= 0;		///< Height of that rule in [mm].
	double		m_paddingMM				= 0;		///< Inset of the text from the top edge of the band.

	/*! Logo in the top left corner of the band, ready to print: the customer logo on its white plate or, without
		one, our own logo in white. */
	QByteArray	m_logoPng;
	double		m_logoWidthMM			= 0;		///< Printed width of that logo in [mm].

	QString		m_reportType;						///< Kind of report above the title, plain text.
	QColor		m_reportTypeColor;					///< Colour the kind of report reads in on the band.
	double		m_reportTypePointSize	= 0;		///< Size of the kind of report in [pt].
	QString		m_title;							///< Report title, may carry HTML entities.
	QColor		m_titleColor;						///< Colour the title reads in on the band.
	double		m_titlePointSize		= 0;		///< Title size in [pt].
	QStringList	m_subtitleLines;					///< Subtitle lines, may carry HTML entities.
	QColor		m_subtitleColor;					///< Colour the subtitle reads in on the band.
	double		m_subtitlePointSize		= 0;		///< Subtitle size in [pt].

	QByteArray	m_figurePng;						///< Figure below the band, empty for none.
	double		m_figureWidthMM			= 0;		///< Printed width of the figure in [mm].
	double		m_figureHeightMM		= 0;		///< Printed height of the figure in [mm].

	QColor		m_textColor;						///< Colour of the text on the white page.
	QColor		m_mutedColor;						///< Colour of the labels of the facts.
	QString		m_project;							///< Name of the project, plain text.
	QColor		m_projectColor;						///< Colour of the project name.
	double		m_projectPointSize		= 0;		///< Size of the project name in [pt].
	QString		m_resultVerdict;					///< Verdict of a check, e.g. "Not met"; empty for none.
	QString		m_resultText;						///< Sentence behind the verdict, plain text.
	QColor		m_resultColor;						///< Colour of the verdict.
	double		m_resultPointSize		= 0;		///< Size of the verdict in [pt].
	double		m_resultTextPointSize	= 0;		///< Size of the sentence behind it in [pt].
	/*! Label and value of the facts at the foot of the page, plain text, laid out in m_factColumns columns. */
	std::vector<std::pair<QString, QString> >	m_facts;
	unsigned int	m_factColumns		= 3;		///< Columns of the fact grid.
	double		m_factLabelPointSize	= 0;		///< Size of a fact label in [pt].
	double		m_factValuePointSize	= 0;		///< Size of a fact value in [pt].
};

/*! One entry of a table of contents.

	Handed over as data so that an exporter whose format indexes the document itself can build its own
	field: the page numbers of the printed report do not survive the reflow of an exported document.
*/
struct QtExt_EXPORT SemanticContentsEntry {
	unsigned int	m_level = 1;	///< Outline level of the heading, 1 for a chapter.
	QString			m_text;			///< Number and title of the heading, the way the contents print it.
	unsigned int	m_page = 0;		///< Page the heading starts on in the printed report.
};

/*! Semantic export payload generated from a report frame item. */
struct QtExt_EXPORT SemanticBlock {
	SemanticBlockType	m_type = SemanticBlockType::Unsupported;	///< Semantic block type.
	QString				m_subType;	///< Optional subtype (e.g. "ReportFrameItemTable").
	QString				m_text;		///< Optional textual payload (e.g. plain text).
	QString				m_html;		///< Optional HTML payload.
	TableExportModel		m_table;	///< Optional table payload.
	QString				m_imagePath;	///< Optional image path for chart/sketch exports.
	QByteArray			m_imagePng;	///< Optional PNG payload for chart/sketch exports.
	/*! Optional SVG payload of the same content. Exporters that can embed vector graphics use it
		instead of the raster, which keeps the axis labels of a diagram real, selectable text. */
	QByteArray			m_imageSvg;
	QString				m_caption;	///< Optional caption for image/text/table blocks.
	/*! Printed content size in device pixels of the layout paint device, empty when unknown.
		This is the only reliable size source for an exporter - the pixel count of m_imagePng is
		the source resolution, not the printed size. */
	QSizeF				m_drawnSizeDevicePx;
	double				m_spaceBeforeDevicePx = 0;	///< Vertical space before the item in device pixels.
	double				m_spaceAfterDevicePx = 0;	///< Vertical space after the item in device pixels.
	/*! True if the printed report places the next block beside this one instead of below it -
		a network map shares its line with the colour bar or the legend table. */
	bool				m_besideNext = false;
	/*! The cover this block describes, see SemanticCoverBand; its colour is invalid on every other block.
		The description carries the whole cover, so the blocks of the same frame marked m_inCoverBand are
		already part of it. */
	SemanticCoverBand	m_coverBand;
	/*! True if the content of this block is already part of the cover described by another block of the
		frame. An exporter that built the cover from that description skips it, one that ignored the
		description prints it as ordinary content. */
	bool				m_inCoverBand = false;
};

/*! Abstract base class for items contained in report frames. */
class QtExt_EXPORT ReportFrameItemBase
{
public:
	/*! Constructor.
		\param paintDevice Paint device used for geometry calculations and rendering.
		\param width Available item width.
		\param spaceAfter Space inserted after the item.
		\param spaceBefore Space inserted before the item.
		\param canPageBreakAfter If true a page break may follow this item.
	*/
	ReportFrameItemBase(QPaintDevice* paintDevice, double width, double spaceAfter = 0, double spaceBefore = 0, bool canPageBreakAfter = false);

	/*! Virtual, because the frames own their items through shared_ptr<ReportFrameItemBase>, which is
		created from a base class pointer in addItem() and therefore deletes through the base class. */
	virtual ~ReportFrameItemBase();

	/*! Create a surrounding rect based on the current settings and the given paintDevice and width.
		This base version create a rect with the whole width and the height based on space before and after.
		The currentRect must be calculated from each derived class before calling this function by implementing setCurrentRect().
	*/
	QRectF rect();

	/*! Set the start position - draw item by using drawItem() function - set end position.
		The drawItem function must be implemented by each derived class.
	*/
	void draw(QPainter* painter, QPointF& pos);

	/*! Set the visibility of the item. A non visible item will not be considered in frame calculation and will not be printed by the parent report frame.*/
	void setVisible(bool visible);

	/*! Return visibility of the item. This function will be used from the draw and rect calculation function in ReportFrameBase.*/
	bool isVisible() const { return m_visible; }

	/*! Set space before item.*/
	void setSpaceBefore(double spaceBefore) { m_spaceBefore = spaceBefore; }

	/*! Set space after item.*/
	void setSpaceAfter(double spaceAfter) { m_spaceAfter = spaceAfter; }

	/*! Set horizontal item position.
		\param pos Horizontal position inside the frame.
	*/
	void setXPos(double pos) { m_xPos = pos; }

	/*! Set flag if the item should'n perform a Y step in setEndPos.
		Can be used in order to draw items side by side.
	*/
	void setNoYStep(bool noYStep);

	/*! Return the flag set by setNoYStep(); an item drawn side by side with the next one.*/
	bool noYStep() const;

	/*! Return break capability after the item. If true a page break is possible.*/
	bool canPageBreakAfter() const { return m_canPageBreakAfter; }

	/*! Allows or forbids a page break after this item, for a frame that only knows whether its block may be
		torn apart once it has measured what is in it - a chapter that keeps its figure on the page of the
		text it belongs to. \sa ReportFrameItemBase() */
	void setCanPageBreakAfter(bool canPageBreakAfter) { m_canPageBreakAfter = canPageBreakAfter; }

	/*! Generates a description text for positions and sizes.
		\return Textual description of item geometry.
	*/
	virtual std::string	posText() const;

	/*! Appends semantic export blocks for this item.
		Base implementation appends one "Unsupported" block so exporters can
		represent unknown item types explicitly.
	*/
	virtual void appendSemanticBlocks(std::vector<SemanticBlock> & blocks) const;

	bool drawItemRect() const;
	void setDrawItemRect(bool newDrawItemRect);

	/*! Item content rectangle without before/after spacing, in device pixels of the paint device. */
	QRectF contentRect() const { return m_currentRect; }

	/*! Vertical spacing before the item in device pixels. */
	double spaceBefore() const { return m_spaceBefore; }

	/*! Vertical spacing after the item in device pixels. */
	double spaceAfter() const { return m_spaceAfter; }

protected:
	/*! Renders current item content into PNG bytes.
		\return True if rendering and PNG encoding succeeded.
	*/
	bool renderItemToPng(QByteArray & pngData) const;

	/*! Draw the item with the given painter at the given position.
		Function must be implemented in derived classes.
	*/
	virtual void drawItem(QPainter* painter, QPointF& pos) = 0;

	/*! Each derived class must calculate the rect of the complete content.
		This rect should not include space before and after.
	*/
	virtual void setCurrentRect() = 0;

	/*! Copies shared internal state into another item instance.
		\param item Target item receiving the internal state.
	*/
	void setInternals(ReportFrameItemBase* item) const;

	QPaintDevice*	m_paintDevice;		///< Paint device used for geometry calculations.
	QRectF			m_currentRect;		///< Item content rectangle without before/after spacing.
	double			m_width;			///< Available item width.
	bool			m_visible;			///< If false the item is skipped for layout and rendering.
	double			m_spaceBefore;		///< Vertical spacing before the item.
	double			m_spaceAfter;		///< Vertical spacing after the item.
	double			m_xPos;				///< Horizontal offset inside the frame.
	bool			m_canPageBreakAfter;	///< If true a page break may be inserted after the item.
	bool			m_noYStep = false;	///< If true drawing this item does not advance the y position.

private:

	/*! Set start position.
		\param pos Current drawing position, updated before rendering.
	*/
	void setStartPos(QPointF& pos);

	/*! Set end position.
		\param pos Current drawing position, updated after rendering.
	*/
	void setEndPos(QPointF& pos);

	double			m_oldXPos;		///< Previous x position restored after drawing.
	bool			m_drawItemRect = false;	///< If true item bounding rectangles are visualized.
};

} // namespace QtExt

#endif // QtExt_ReportFrameItemBaseH
