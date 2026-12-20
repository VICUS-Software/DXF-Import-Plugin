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

#ifndef QtExt_ReportStyleH
#define QtExt_ReportStyleH

#include "QtExt_global.h"

#include <vector>

#include <QColor>
#include <QFont>
#include <QPixmap>
#include <QString>
#include <QStringList>

class QPaintDevice;
class QPainter;
class QPointF;
class QRectF;
class QTextDocument;

namespace QtExt {

class Table;
class TextProperties;

/*! The colours a report is drawn with.

	One set for the report currently being laid out: the helpers of ReportStyle are static and the frames
	reach the colours through ReportStyle::palette() instead of carrying them through every call. Only one
	report is laid out at a time - a report dialog holds a single Report and a command line export builds one.

	The defaults are neutral greys. A branded report sets its own palette in the c'tor of its Report class;
	the VICUS reports take the values from VICUS_ReportColors.h.

	The table shading is meant to be a tint and not a saturated colour: the tables are borderless, so a strong
	band would be the only heavy element on the page and pull the eye away from the numbers. A band remains
	rather than no fill at all, because the header row is repeated when a table is split over pages and would
	otherwise be recognizable by its bold text only.
*/
struct QtExt_EXPORT ReportPalette {
	/*! Every heading, the table header text and the page header. One colour for all four heading levels: a
		shade derived from it is a colour nobody chose, and the levels are told apart by their size. */
	QColor		m_primary		= QColor(0x30,0x30,0x30);
	/*! Background band of a table header row, of a total row and of a group row - the rows that frame a
		table and the blocks within it. */
	QColor		m_tableHeader	= QColor(0xC8,0xC8,0xC8);
	/*! Background of every second data row. */
	QColor		m_tableRow		= QColor(0xF5,0xF5,0xF5);
	/*! Contrast colour: the rules of the page header and footer, the rule on the cover band and the lines
		under its title. Reads against the primary, which the other three do not - they are backgrounds and
		body tones. */
	QColor		m_accent		= QColor(0x70,0x70,0x70);

	/*! Lift m_primary and m_accent to ReportStyle::MIN_PAGE_CONTRAST against the white page when
		ReportStyle::setPalette() stores the set.

		These two are the colours a customer picks, and they are the only ones that meet the page as a
		foreground - a pale pick would print a heading or a rule that is not there. Off for a set whose
		colours are approved as they are: the VICUS house set is, see VICUS::reportPaletteFor(), its accent
		sits below the bar on purpose and lifting it would change every report printed so far.
	*/
	bool		m_correctForPage = true;
};

/*! Look of a report: its colours and the table and spacing helpers that draw with them.

	Everything here is static. It is the one place that decides what a table, a heading and the page header
	of a report look like, so that all reports of an application share one appearance.
*/
class QtExt_EXPORT ReportStyle {
public:

	/*! Pen width of the rule under the page header and above the page footer, in the same unit as the
		table frame widths. Thick enough to read as a band of the accent colour, not as a hairline. */
	static constexpr double HEADER_FOOTER_RULE_WIDTH = 1.2;

	/*! Contrast the two configured colours are lifted to against the white page, see
		ReportPalette::m_correctForPage.

		The 3 of a large element and not the 4.5 of body text: every heading of a report is large text by
		that definition and a rule is a graphic, and the 4.5 would darken a mid-tone corporate colour
		further than a customer would accept of the colour they picked.
	*/
	static constexpr double MIN_PAGE_CONTRAST = 3.0;

	/*! Vertical padding of a table cell, in the same units as the cell spacing.

		Kept to the top and bottom only: a horizontal margin widens every column and would push the
		wide appendix tables past the text width.
	*/
	static constexpr double TABLE_ROW_PADDING = 2.0;
	/*! Width of the rule under the header rows and above a total row, in table line units. */
	static constexpr double TABLE_HEADER_RULE = 1.0;
	/*! Width of the hairline between data rows, in table line units. */
	static constexpr double TABLE_ROW_RULE = 0.4;

	/*! Space above a heading, as a share of the ascent of its own font. */
	static constexpr double HEADING_SPACE_ABOVE = 1.0;

	/*! Space below a heading, as a share of the ascent of its own font.

		Less than the space above, so that a heading reads as belonging to the text that follows it
		rather than floating midway between two blocks.
	*/
	static constexpr double HEADING_SPACE_BELOW = 0.7;

	/*! Space below a chapter title (H1), as a share of the ascent of its own font.

		Smaller than HEADING_SPACE_BELOW: the H1 ascent is the largest in the report, so the same share
		of it opens a gap that reads as a hole rather than as a heading distance.
	*/
	static constexpr double CHAPTER_SPACE_BELOW = 0.4;

	/*! Gap of a block that belongs to its neighbour rather than standing on its own - a legend to the
		figure below it, a note to the block above it - as a share of the block gap.
	*/
	static constexpr double BOUND_GAP_FACTOR = 0.5;

	/*! What a block is in the vertical rhythm of a report.

		The spacing of an item follows from its role, so that no call site states a distance of its own.
		Stating them per call site is what let the reports drift apart: the same kind of block ended up
		with a different gap on every page, and a heading distance was used as a general purpose spacer.
		Add a role here rather than a number there.
	*/
	enum BlockRole {
		BR_ChapterTitle,		///< Chapter heading (H1). Opens a chapter, so it takes no space above.
		BR_SectionTitle,		///< Section heading (H2).
		BR_SubSectionTitle,		///< Sub-section heading (H3).
		BR_MinorTitle,			///< Lowest heading (H4).
		BR_Text,				///< A paragraph of body text.
		BR_Table,				///< A table.
		BR_Figure,				///< A chart or an image.
		BR_Legend,				///< Legend of the figure that follows it, and part of that figure.
		BR_Note,				///< Small print that explains the block above it.
		NUM_BR
	};

	/*! Vertical space a block keeps to its neighbours, in device pixels of the paint device. */
	struct BlockSpacing {
		double	m_before = 0;	///< Space above the block.
		double	m_after = 0;	///< Space below the block.
	};

	/*! Space a block of the given role keeps, in device pixels of the paint device.

		The one place that decides the vertical rhythm of every report. \sa ReportFrameBase::addItem()
	*/
	static BlockSpacing spacing(BlockRole role, const TextProperties & textProperties,
								const QTextDocument & textDocument, QPaintDevice * paintDevice);

	/*! Gap between two figures printed side by side, as a share of the text width. */
	static constexpr double FIGURE_GAP_FACTOR = 0.05;

	/*! Gap between a figure and the colour bar or legend that belongs to it, as a share of the text width. */
	static constexpr double FIGURE_BAR_GAP_FACTOR = 0.02;

	/*! Spacing between the parts of a chart - legend, scales and canvas.

		Qwt spaces them apart by default, which puts a band of white between a legend and the plot it
		belongs to; in a report the legend is read with its plot.
	*/
	static constexpr int CHART_LAYOUT_SPACING = 0;

	/*! Proportion of a figure: how tall it stands for the width it is given.

		A report reads as one document when its figures share a few proportions instead of each picking
		its own. State a shape here rather than a factor at the call site - the factors these replace
		differed by a hundredth from frame to frame, which is noise and not intent.
	*/
	enum FigureShape {
		FS_Strip,		///< A flat strip: one series over a short period, a week of a schedule.
		FS_Band,		///< Wide and low: a duration curve, a profile along a path.
		FS_Standard,	///< The usual diagram of the reports.
		FS_Tall,		///< Needs vertical room: many categories, or bars carrying value labels.
		FS_Column,		///< Stacked columns whose every segment is labelled beside the bar.
		FS_Portrait,	///< Higher than wide: a year of a schedule, read as a column.
		NUM_FS
	};

	/*! Height of a figure of the given shape, for the width it is drawn at. */
	static double figureHeight(FigureShape shape, double width);

	/*! Item spacing of a chart legend, measured from the font it is drawn in. */
	static int chartLegendSpacing(const QFont & font);

	static ReportPalette & palette();

	/*! Replaces the colour set; call before the frames are laid out.

		The stored primary and accent are the corrected ones, see ReportPalette::m_correctForPage: the
		places they meet the page are spread over the page header, the page footer, the headings and the
		table cells, and correcting them here is what keeps every one of those from having to know that its
		ground is white.
	*/
	static void setPalette(const ReportPalette & palette);

	/*! Relative luminance of \a color, 0 for black and 1 for white (WCAG definition). */
	static double luminance(const QColor & color);

	/*! Contrast ratio of two colours, 1 for two identical ones and 21 for black on white (WCAG definition).

		The numbers the report is set against: 4.5 for text, 3 for large text and for a line that has to be
		recognized as a colour of its own, below 2 for two colours that are no longer told apart in print.
	*/
	static double contrastRatio(const QColor & a, const QColor & b);

	/*! \a color washed toward white or black - whichever \a background is further from - until it reaches
		\a minRatio against it; the colour itself when it already does.

		For the places a configured colour meets another one: the report is set from two colours a customer
		chooses, and a pairing that cannot be read has to be corrected where it is printed, not refused when
		it is picked.
	*/
	static QColor readableOn(const QColor & color, const QColor & background, double minRatio);

	/*! Colours every heading of \a textDocument in the primary colour of the palette.

		\a textDocument is the one document every text frame and every table of a report renders through, so
		this reaches the whole report without a change in the frames.
		COLOURS ONLY: QtExt::TextProperties measures the heading heights from this same document, so a font
		size or a margin added here would silently shift the layout of every frame.
	*/
	static void applyHeadingColors(QTextDocument & textDocument);

	/*! The report title as it is printed in the page header: bold and in the primary colour.

		The header text is a table cell and therefore rendered as HTML, which is the only way to get the
		corporate colour up there; the rule below it carries the same colour, see QtExt::HeaderFrame::print().
		\param title Already translated title, escaped by the caller where it comes from project data.
	*/
	static QString pageHeaderText(const QString & title);

	/*! The vendor logo in its standard colours, for the top right corner of a running page header.

		A report puts the planning office's logo there where the project carries one and falls back to this,
		so that the corner never stays empty.
	*/
	static const QPixmap & vendorLogo();

	/*! The vendor logo in white, for the coloured band of the cover page - the standard one would not read
		against it. See QtExt::buildTitlePage(). */
	static const QPixmap & vendorLogoOnBand();

	/*! Draws \a text with the painter's font and its baseline at \a pos. In a painter scaled to drawing units
		(millimetres, figure units) the font is enlarged and the painter shrunk by the same factor: FreeType crashes
		when a print preview replays a tiny font under a large transform at certain zoom levels. */
	static void drawText(QPainter & painter, const QPointF & pos, const QString & text);

	/*! Like drawText() above, into \a rect with Qt::AlignmentFlag/Qt::TextFlag \a flags; \a used receives the
		bounding rect in drawing units. */
	static void drawText(QPainter & painter, const QRectF & rect, int flags, const QString & text,
						 QRectF * used = nullptr);

	/*! Initializes an empty table of fixed size.
		\param outerFrameWidth Pen width of the outer table frame.
		\param innerFrameWidth Pen width of the cell separators.
		\param headerRows Number of rows repeated when the table is split over pages.
	*/
	static void tableInit(Table & table, unsigned int rows, unsigned int cols,
						  double outerFrameWidth, double innerFrameWidth,
						  const QColor & backgroundColor = Qt::white,
						  unsigned int headerRows = 0);

	/*! Initializes a table and fills it with headers and data.
		Both headers are optional; they add a row respectively a column in front of the data.
		Example: a vertical header of 5 entries, a horizontal header of 2 entries and 5 data rows of
		2 entries each yield a 6x3 table.
	*/
	static void tableInit(Table & table,
						  double outerFrameWidth, double innerFrameWidth,
						  const QStringList & horizontalHeader, const QStringList & verticalHeader,
						  const std::vector<QStringList> & data,
						  const QColor & color = QColor(200,200,200),
						  unsigned int headerRows = 0);

	/*! Applies one of the predefined table styles.
		\param styleNumber
			- 0: plain, no frame lines and no background at all
			- 1: shaded header row, centered; alternating row colours below
			- 2: like 1, but with a two-line header
			- 3: like 1, with column 1 left aligned in all data rows
			- 4: like 3, but data cells are centered except for column 1
			- 5: like 4, with the row label in column 0 left aligned
	*/
	static void tableStyle(Table & table, int styleNumber);

	/*! Takes every rule off \a table, frame and cell borders alike. */
	static void removeRules(Table & table);

	/*! Draws the horizontal rules of a report table: a rule in the primary colour under the \a headerRows
		and a light hairline between the data rows, no vertical lines and no frame.

		Rules rather than shaded bands, so a table reads like a technical drawing and not as coloured areas.
		Applied by tableInit() and tableStyle(), so a table that goes through either of them needs no call of
		its own; a table filled cell by cell calls it once it is complete.
	*/
	static void applyRules(Table & table, unsigned int headerRows);

	/*! Sets the last row of \a table apart as the total row: a rule in the primary colour above it and the
		header tint of the palette.
		Must run after tableStyle(), which overwrites all cell backgrounds. Every table that carries a total
		row must use this function, so all totals look alike.
	*/
	static void styleTotalRow(Table & table);

	/*! Sets \a row of \a table apart as a group row: the band that names the block of rows below it.

		Must run after tableStyle(), which overwrites all cell backgrounds. Tinted like the header row, because
		a group row frames a block of rows the way the header frames the table. A grey of its own is what these
		rows used to carry and it was the only uncoloured area in a report drawn in the corporate tint.
	*/
	static void styleGroupRow(Table & table, unsigned int row);

	/*! \a text as the content of a table header cell: bold and in the primary colour.

		The colour is set on the outer span so that a unit line which only overrides the font weight, see
		headerWithUnit(), inherits it. It has to be an explicit character format: QtExt::Table::paintCellText()
		forces QPalette::Text to black, but that is only the default of the paint context and a character
		format wins over it.
	*/
	static QString headerCellText(const QString & text);

	/*! Table header text; every '\n' of \a caption becomes a line break.

		Line breaks belong into the tr() literal of the caption. QtExt::Table measures a cell at its natural,
		unwrapped width and a table that is not adaptive - which is every table of a QtExt::ReportFrameLongTable
		- never re-measures it for a narrower column, so a caption wider than its column is clipped instead of
		wrapped. Writing the break explicitly also leaves the decision where to break with the translator.
	*/
	static QString header(const QString & caption);

	/*! Table header with the unit in a line of its own below the caption.
		The unit is switched back to normal weight, because tableInit() wraps the whole header cell in <b>.
		\param caption Caption, may contain '\n' line breaks, see header().
		\param unit Unit including its brackets, e.g. "[kW]".
	*/
	static QString headerWithUnit(const QString & caption, const QString & unit);

	/*! Text of a cell that carries no value - a dash, never a zero: a table of silent zeros reads like a
		valid result.
	*/
	static QString noValue();

	/*! Escapes a string for use in a table cell.
		Table cells are rendered as HTML, so every string coming from a project or from a database element
		must pass through here.
	*/
	static QString escapeHtml(const QString & text);

	/*! Cell holding \a name behind a small square in \a color.
		Ties a table row to what carries the same colour beside it - a curve of a plot, a segment of a share
		bar. A cell background colour would be the other way to do it, but it fills the whole cell and reads
		as a block rather than as a marker.
	*/
	static QString colorSwatchCell(const QColor & color, const QString & name);

	/*! The square of colorSwatchCell() alone, including the gap behind it, for a cell whose text is already
		HTML and can therefore not be escaped a second time. */
	static QString colorSwatch(const QColor & color);

	/*! Gap in device pixels between two content elements - paragraph, table, figure: one line of the body text.

		The single vertical rhythm unit of a report. Every content element carries it as its space AFTER, and
		none carries a space before, so exactly one element owns each gap and two never add up. Only the
		headings carry a space before as well, measured from their own font - that is the hierarchy.
	*/
	static double blockGap(const QTextDocument & textDocument, QPaintDevice * paintDevice);
};

} // namespace QtExt

#endif // QtExt_ReportStyleH
