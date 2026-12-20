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

#include "QtExt_OdtReportWriter.h"

#include <algorithm>
#include <cmath>

#include <QDir>
#include <QFileInfo>
#include <QFontMetricsF>
#include <QImage>
#include <QRegularExpression>
#include <QTextBlock>
#include <QTextBlockFormat>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextDocumentWriter>
#include <QTextImageFormat>
#include <QTextTable>
#include <QTextTableCell>
#include <QTextTableFormat>
#include <QUrl>
#include <QXmlStreamWriter>

#include <IBK_Exception.h>
#include <IBK_FormatString.h>
#include <IBK_messages.h>
#include <IBK_Exception.h>

namespace QtExt {

namespace {

/*! QTextOdfWriter::pixelToPoint() hard-codes 72/96, so any QTextFormat length property must be
	scaled by the inverse to end up as the intended point value in the ODF file. Does NOT apply to
	table widths, column width constraints and font point sizes, which are written unscaled. */
const qreal ODF_LENGTH_PER_POINT = 96.0/72.0;

/*! Relative HTML font sizes, see QTextFormatPrivate::resolveFont(). Index is FontSizeAdjustment+2,
	so h1 = 2.0, h2 = 1.5, h3 = 1.2, h4 = 1.0 and <small> = 0.8 times the base size. */
const qreal HTML_FONT_SCALE[7] = {0.7, 0.8, 1.0, 1.2, 1.5, 2.0, 2.4};

/*! Upper bound for a paragraph margin taken from the printed spacing, in [pt].

	The printed report positions frames absolutely and uses spacings of a third of a page to push a
	chapter onto a fresh sheet. A reflowable document has no such notion - carried over literally,
	those gaps become empty half pages. Forced page breaks already carry that intent.
*/
const qreal MAX_SPACING_POINTS = 18.0;

/*! Package path of the header logo referenced from styles.xml. */
const char * const HEADER_LOGO_PATH = "Pictures/header-logo.png";

/*! Padding of a table cell in [pt]. */
const qreal TABLE_CELL_PADDING_PT = 2.25;

/*! Master page carrying the running header and footer. */
const char * const STANDARD_MASTER_PAGE = "Standard";

/*! Master page of a cover page, without any running decoration. */
const char * const FIRST_MASTER_PAGE = "First_20_Page";

/*! Everything needed to turn a layout length into an ODF length. */
struct OdtLayoutContext {
	qreal	m_pointsPerDevicePixel	= 0.06;		///< Device pixels of the layout to points.
	qreal	m_contentWidthPt		= 510.24;	///< Printable width in [pt].
	qreal	m_contentHeightPt		= 756.85;	///< Printable height in [pt].
	QFont	m_baseFont;							///< Base font of the printed report.
	qreal	m_baseFontPointSize		= 10.0;		///< Base font size in [pt].
};

/*! Converts a printed spacing in device pixels into an ODF paragraph margin, capped. */
qreal spacingToOdfLength(double spacingDevicePx, const OdtLayoutContext & ctx) {
	const qreal points = std::min(MAX_SPACING_POINTS, std::max<qreal>(0, spacingDevicePx*ctx.m_pointsPerDevicePixel));
	return points*ODF_LENGTH_PER_POINT;
}

/*! True if the payload has to go through the HTML parser.
	A cell may carry entities such as &nbsp; without carrying a single tag - inserting that as plain
	text would leak the entity into the document, which is what made numbers read "381,7&nbsp;kW".
*/
bool needsHtmlParsing(const QString & text) {
	return text.contains('<') || text.contains('&');
}

/*! Appends a fresh paragraph with explicit formats.
	Never relies on the cursor's inherited formats: insertBlock() carries over both the block format
	and the character format of the preceding block, so a heading, a centered caption or a list item
	would otherwise bleed into everything that follows.
*/
void appendBlock(QTextCursor & cursor, const QTextBlockFormat & blockFormat = QTextBlockFormat(),
				 const QTextCharFormat & charFormat = QTextCharFormat()) {
	cursor.movePosition(QTextCursor::End);
	cursor.insertBlock(blockFormat, charFormat);
}

/*! Carries the font size the style of a paragraph is set to, see OdtPackagePatch::m_paragraphFontSizes.
	It also keeps the block format of such a paragraph distinct from the one of a real paragraph, so that
	patching the style by index cannot resize anything else. */
const int PARAGRAPH_FONT_SIZE_PROPERTY = QTextFormat::UserProperty + 1;

/*! Carries the master page a paragraph opens, see OdtPackagePatch::m_masterPages.
	Written as a block format property so the paragraph gets an automatic style of its own - the
	master page must not spread to every other paragraph sharing the same format. */
const int MASTER_PAGE_PROPERTY = QTextFormat::UserProperty + 2;

/*! Carries the XML written behind a paragraph, see OdtPackagePatch::m_insertedAfterParagraph. */
const int INSERT_AFTER_PROPERTY = QTextFormat::UserProperty + 3;

/*! Marks a paragraph that is set like a heading but must stay out of the outline of the document. */
const int NO_OUTLINE_PROPERTY = QTextFormat::UserProperty + 4;

/*! Marks an empty paragraph left over from inserting a table, so the package post-process can take
	its height away. Does nothing to a paragraph that carries text. */
void markEmptyTableGap(QTextCursor & cursor, const QTextBlock & block) {
	if(!block.isValid() || !block.text().isEmpty())
		return;
	QTextBlockFormat format = block.blockFormat();
	format.setProperty(PARAGRAPH_FONT_SIZE_PROPERTY, 1.0);
	cursor.setPosition(block.position());
	cursor.setBlockFormat(format);
}

/*! Drops the paragraph at \a blockNumber if the payload inserted into it opened a block of its own.

	insertHtml() merges inline content into the paragraph the cursor sits in, but a block level
	element - a list item, above all - starts a paragraph of its own and leaves the prepared one
	empty in front of it. Never touches the first paragraph of the document: it carries the master
	page of the cover, and it has no preceding paragraph separator to remove.
*/
void removeEmptyLeadIn(QTextDocument & doc, int blockNumber) {
	if(blockNumber <= 0 || doc.blockCount() <= blockNumber + 1)
		return;
	const QTextBlock block = doc.findBlockByNumber(blockNumber);
	if(!block.isValid() || !block.text().isEmpty() || block.textList() != nullptr)
		return;
	// Removing the paragraph separator in front of it merges the empty paragraph into the one before,
	// which keeps its own text and format - QTextCursor::BlockUnderCursor is no help here, it selects
	// nothing on an empty block.
	QTextCursor cursor(&doc);
	cursor.setPosition(block.position() - 1);
	cursor.setPosition(block.position(), QTextCursor::KeepAnchor);
	cursor.removeSelectedText();
}

/*! Inserts text, running it through the HTML parser when it may contain markup or entities. */
void insertPayload(QTextCursor & cursor, const QString & text) {
	if(text.isEmpty())
		return;
	if(needsHtmlParsing(text))
		cursor.insertHtml(text);
	else
		cursor.insertText(text);
}

QString htmlToPlainText(const QString & text) {
	if(text.isEmpty())
		return text;
	QTextDocument doc;
	doc.setHtml(text);
	return doc.toPlainText();
}

bool ensureDirectory(const QDir & dir, QString * errorMessage) {
	if(dir.exists())
		return true;
	if(dir.mkpath("."))
		return true;
	if(errorMessage != nullptr)
		*errorMessage = QObject::tr("Cannot create directory '%1'.").arg(dir.absolutePath());
	return false;
}

QTextBlockFormat blockAlignment(Qt::Alignment alignment) {
	QTextBlockFormat format;
	if(alignment & Qt::AlignHCenter)
		format.setAlignment(Qt::AlignHCenter);
	else if(alignment & Qt::AlignRight)
		format.setAlignment(Qt::AlignRight);
	else if(alignment & Qt::AlignJustify)
		format.setAlignment(Qt::AlignJustify);
	else
		format.setAlignment(Qt::AlignLeft);
	return format;
}

qreal columnWidthAt(const TableExportModel & model, unsigned int col) {
	if(col < model.m_columnFormats.size())
		return model.m_columnFormats[col].m_size;
	if(model.m_cols == 0)
		return 0;
	return model.m_size.width() / static_cast<qreal>(model.m_cols);
}

/*! Printed table width in [pt]. The model geometry is in device pixels of the layout paint device,
	so it converts with the layout resolution - not with the 96 dpi the old code assumed. */
qreal tableWidthPt(const TableExportModel & model, const OdtLayoutContext & ctx) {
	qreal totalWidth = 0;
	for(unsigned int col = 0; col < model.m_cols; ++col)
		totalWidth += std::max<qreal>(0, columnWidthAt(model, col));
	if(totalWidth <= 0)
		return ctx.m_contentWidthPt;
	return std::min(ctx.m_contentWidthPt, totalWidth*ctx.m_pointsPerDevicePixel);
}

void fillTableCell(QTextTableCell cell, const TableExportCell & exportCell) {
	// The cell background itself is patched into the cell styles by the package post-process -
	// QTextOdfWriter drops the cell background, and shading the paragraph instead would only cover
	// the text line, not the cell.
	// the printed table centres a cell vertically in its row
	QTextTableCellFormat cellFormat = cell.format().toTableCellFormat();
	cellFormat.setVerticalAlignment(QTextCharFormat::AlignMiddle);
	cell.setFormat(cellFormat);
	QTextCursor cellCursor = cell.firstCursorPosition();
	cellCursor.setBlockFormat(blockAlignment(exportCell.m_alignment));
	insertPayload(cellCursor, exportCell.m_text);
}

/*! Writes a legend table as one paragraph per row with an inline colour swatch.

	Used for a legend sitting beside a map: a QTextTable nested into a layout cell breaks
	QTextOdfWriter's serialization (the cell splits into extra cells and the nested table loses its
	place), so the legend rows become plain paragraphs instead - visually the same, one swatch and
	one label per line.
*/
void insertLegendParagraphs(QTextDocument & doc, QTextCursor cursor, const TableExportModel & model,
							const OdtLayoutContext & ctx, unsigned int & imageIndex) {
	// The lines keep the pitch of the printed legend rows - the text height of a row plus the padding
	// of a table cell - otherwise the legend shrinks to a narrow strip beside the map. Without row
	// heights the reader's own line height stays.
	qreal rowPitchPt = 0;
	if(!model.m_rowFormats.empty()) {
		for(const TableExportSizeFormat & rowFormat : model.m_rowFormats)
			rowPitchPt += std::max<qreal>(0, rowFormat.m_size);
		rowPitchPt *= ctx.m_pointsPerDevicePixel/model.m_rowFormats.size();
		if(rowPitchPt > 0)
			rowPitchPt += 2*TABLE_CELL_PADDING_PT;
	}
	qreal swatchPt = 9.0;
	if(rowPitchPt > 0) {
		QTextBlockFormat lineFormat = cursor.blockFormat();
		lineFormat.setLineHeight(rowPitchPt, QTextBlockFormat::FixedHeight);
		cursor.setBlockFormat(lineFormat);
		swatchPt = std::max<qreal>(swatchPt, 0.7*rowPitchPt);
	}
	bool firstRow = true;
	for(const auto & row : model.m_cells) {
		// a line separator, not a new block: QTextOdfWriter turns every extra block inside a table
		// cell into an extra cell, which tears the layout apart
		if(!firstRow)
			cursor.insertText(QString(QChar::LineSeparator));
		firstRow = false;
		bool firstCell = true;
		for(const TableExportCell & cell : row) {
			if(cell.m_covered)
				continue;
			const bool hasText = !htmlToPlainText(cell.m_text).trimmed().isEmpty();
			const bool hasBackground = cell.m_backgroundColor.isValid() &&
					cell.m_backgroundColor.alpha() > 0 && cell.m_backgroundColor != Qt::transparent &&
					cell.m_backgroundColor != model.m_background;
			if(!firstCell)
				cursor.insertText(QStringLiteral("  "));
			if(hasBackground && !hasText) {
				QImage swatch(12, 12, QImage::Format_ARGB32_Premultiplied);
				swatch.fill(cell.m_backgroundColor);
				const QString imageName = QString("report-swatch-%1").arg(++imageIndex);
				doc.addResource(QTextDocument::ImageResource, QUrl(imageName), swatch);
				QTextImageFormat swatchFormat;
				swatchFormat.setName(imageName);
				swatchFormat.setWidth(swatchPt*ODF_LENGTH_PER_POINT);
				swatchFormat.setHeight(swatchPt*ODF_LENGTH_PER_POINT);
				cursor.insertImage(swatchFormat);
			}
			else
				insertPayload(cursor, cell.m_text);
			firstCell = false;
		}
	}
}

/*! Fills the rows of \a model from \a firstModelRow on into \a table, starting at its row \a firstTableRow.
	\param backgrounds Cell backgrounds of the table, row-major; one entry per grid position is appended.
*/
void fillTableRows(QTextTable * table, int firstTableRow, const TableExportModel & model,
				   unsigned int firstModelRow, std::vector<QString> & backgrounds) {
	for(unsigned int row = firstModelRow; row < model.m_rows; ++row) {
		const int tableRow = firstTableRow + static_cast<int>(row - firstModelRow);
		for(unsigned int col = 0; col < model.m_cols; ++col) {
			const TableExportCell * exportCell =
					(row < model.m_cells.size() && col < model.m_cells[row].size())
					? &model.m_cells[row][col] : nullptr;

			QString background;
			if(exportCell != nullptr && exportCell->m_backgroundColor.isValid() &&
			   exportCell->m_backgroundColor.alpha() > 0 &&
			   exportCell->m_backgroundColor != Qt::transparent)
			{
				background = exportCell->m_backgroundColor.name();
			}
			backgrounds.push_back(background);
			if(exportCell == nullptr || exportCell->m_covered)
				continue;

			if(exportCell->m_rowSpan > 1 || exportCell->m_colSpan > 1)
				table->mergeCells(tableRow, static_cast<int>(col),
								  static_cast<int>(exportCell->m_rowSpan), static_cast<int>(exportCell->m_colSpan));
			fillTableCell(table->cellAt(tableRow, static_cast<int>(col)), *exportCell);
		}
	}
}

/*! Inserts \a model as a table at \a cursor and leaves the cursor behind it.
	\return The inserted table, nullptr for an empty model.
*/
QTextTable * insertTable(QTextCursor & cursor, const TableExportModel & model, const OdtLayoutContext & ctx,
						 OdtPackagePatch & patch) {
	if(model.m_rows == 0 || model.m_cols == 0)
		return nullptr;

	QTextTableFormat tableFormat;
	// Honour the report: a table that prints without a frame must not gain a grid here. The report
	// separates its rows by alternating background shading, and a full grid on top reads as a
	// different table altogether.
	tableFormat.setBorder(std::max<qreal>(0, model.m_outerFrameWidth));
	tableFormat.setCellPadding(TABLE_CELL_PADDING_PT*ODF_LENGTH_PER_POINT);
	// no spacing: any gap between cells shows as a white line cutting through the row shading
	tableFormat.setCellSpacing(0);
	tableFormat.setHeaderRowCount(static_cast<int>(model.m_headerRows));

	const qreal targetTableWidth = tableWidthPt(model, ctx);
	tableFormat.setWidth(QTextLength(QTextLength::FixedLength, targetTableWidth));
	if(model.m_background.isValid() && model.m_background.alpha() > 0 &&
	   model.m_background != Qt::transparent)
	{
		tableFormat.setBackground(model.m_background);
	}

	QVector<QTextLength> constraints;
	qreal totalWidth = 0;
	for(unsigned int col = 0; col < model.m_cols; ++col)
		totalWidth += std::max<qreal>(0, columnWidthAt(model, col));
	for(unsigned int col = 0; col < model.m_cols; ++col) {
		const qreal width = std::max<qreal>(0, columnWidthAt(model, col));
		if(totalWidth > 0 && width > 0)
			constraints.push_back(QTextLength(QTextLength::FixedLength, targetTableWidth*width/totalWidth));
		else
			constraints.push_back(QTextLength(QTextLength::FixedLength, targetTableWidth/model.m_cols));
	}
	tableFormat.setColumnWidthConstraints(constraints);

	QTextTable * table = cursor.insertTable(static_cast<int>(model.m_rows),
										   static_cast<int>(model.m_cols), tableFormat);
	// one entry per grid position, row-major - the handle the package patch uses to put the real
	// background onto the cell style of this table
	std::vector<QString> backgrounds;
	backgrounds.reserve(model.m_rows*model.m_cols);
	fillTableRows(table, 0, model, 0, backgrounds);
	patch.m_cellBackgrounds.push_back(std::move(backgrounds));
	patch.m_tableHeaderRows.push_back(model.m_headerRows);

	// leave the table through its own end, not through a blind jump to the document end
	cursor = table->lastCursorPosition();
	cursor.movePosition(QTextCursor::End);
	return table;
}

/*! Writes the cover page from its description, see SemanticCoverBand and ReportFrameItemCover.

	The band is a run of shaded paragraphs. A table would be the obvious shape, but QTextOdfWriter turns
	every paragraph beyond the first of a table cell into a cell of its own, and the band needs several.
	What carries the colour instead is fo:background-color on the paragraph, which Qt does write: the
	insets are paragraphs of the band colour holding nothing that reads, the rule along the lower edge is
	a paragraph in the accent colour as tall as the rule, and logo, kind of report, title and subtitle sit
	between them.

	The band spans the text column, not the sheet - the printed one bleeds into the page margins, which
	a reflowable document cannot express without anchoring a frame to the page. For the same reason the
	figure stands below the band instead of across its edge.

	The block at the foot of the page - project, result and the facts - is pushed down by the gap above
	it. Its size is estimated from the font sizes, and the estimate leaves some room: a cover that runs
	onto a second page is worse than one whose foot ends a little high.
*/
void insertCover(QTextDocument & doc, QTextCursor & cursor, const SemanticCoverBand & cover,
				 const OdtLayoutContext & ctx, OdtPackagePatch & patch, unsigned int & imageIndex) {
	const qreal pointsPerMM = 72.0/25.4;
	// a paragraph is its font size times the line spacing of the font, so a spacer asked for its
	// height in points would come out about a fifth too tall
	const qreal lineSpacing = 1.2;
	// share of the page the estimate may fill, see above
	const qreal pageShare = 0.92;
	qreal used = 0;		// estimated height of everything written so far in [pt]

	// Lines \a text takes in the column. Measured at a pixel size equal to the point size times 16, so
	// the advance comes out in points without asking a screen for its resolution.
	const auto lineCount = [&ctx](const QString & text, qreal pointSize, bool bold) {
		QFont font(ctx.m_baseFont);
		font.setPixelSize(std::max(1, qRound(16*pointSize)));
		font.setBold(bold);
		const qreal widthPt = QFontMetricsF(font).horizontalAdvance(text)/16;
		return std::max<qreal>(1, std::ceil(widthPt/std::max<qreal>(1, ctx.m_contentWidthPt)));
	};

	// A paragraph of the cover. Kept out of the outline: the text of a cover is large and bold because
	// it is a cover, not because it opens a chapter.
	const auto paragraph = [&](const QColor & background, Qt::Alignment alignment, qreal fontPointSize,
							   qreal topMarginPt = 0) {
		QTextBlockFormat format;
		if(background.isValid())
			format.setBackground(background);
		format.setTopMargin(topMarginPt);
		format.setBottomMargin(0);
		format.setAlignment(alignment);
		format.setProperty(NO_OUTLINE_PROPERTY, true);
		if(fontPointSize > 0)
			format.setProperty(PARAGRAPH_FONT_SIZE_PROPERTY, fontPointSize);
		appendBlock(cursor, format);
		used += topMarginPt;
	};
	// A paragraph that is nothing but colour. Its height comes from the font of its STYLE: a reader
	// measures the line by the paragraph mark, and that one takes the style, not the run. The non
	// breaking space is what keeps the paragraph from being empty - Word drops a run of plain
	// whitespace on import, and the run is what carries the colour the space is set in.
	const auto spacer = [&](const QColor & background, qreal heightPt) {
		const qreal pointSize = std::max<qreal>(1.0, heightPt/lineSpacing);
		paragraph(background, Qt::AlignLeft, pointSize);
		QTextCharFormat format;
		format.setFontPointSize(pointSize);
		format.setForeground(background);
		cursor.insertText(QString(QChar::Nbsp), format);
		used += pointSize*lineSpacing;
	};
	const auto charFormat = [](const QColor & color, qreal pointSize, bool bold) {
		QTextCharFormat format;
		if(color.isValid())
			format.setForeground(color);
		format.setFontPointSize(pointSize);
		format.setFontWeight(bold ? QFont::Bold : QFont::Normal);
		return format;
	};
	// a line of text in a paragraph of its own
	const auto textLine = [&](const QString & text, const QColor & background, const QColor & color,
							  qreal pointSize, bool bold, qreal topMarginPt = 0) {
		paragraph(background, Qt::AlignLeft, pointSize, topMarginPt);
		cursor.insertText(text, charFormat(color, pointSize, bold));
		used += lineCount(text, pointSize, bold)*pointSize*lineSpacing;
	};
	// an image of the given printed width at the cursor; returns its height in [pt]
	const auto image = [&](const QByteArray & png, qreal widthMM, qreal heightMM) -> qreal {
		QImage img;
		if(png.isEmpty() || !img.loadFromData(png, "PNG") || img.width() <= 0)
			return 0;
		const QString imageName = QString("report-cover-%1").arg(++imageIndex);
		doc.addResource(QTextDocument::ImageResource, QUrl(imageName), img);
		qreal widthPt = widthMM*pointsPerMM;
		qreal heightPt = heightMM > 0 ? heightMM*pointsPerMM : widthPt*img.height()/img.width();
		if(widthPt > ctx.m_contentWidthPt) {
			heightPt *= ctx.m_contentWidthPt/widthPt;
			widthPt = ctx.m_contentWidthPt;
		}
		QTextImageFormat format;
		format.setName(imageName);
		format.setWidth(widthPt*ODF_LENGTH_PER_POINT);
		format.setHeight(heightPt*ODF_LENGTH_PER_POINT);
		cursor.insertImage(format);
		return heightPt;
	};

	// *** band ***

	// the cover opens the document, and the empty paragraph every document starts with would stand above it
	markEmptyTableGap(cursor, doc.begin());

	const QColor band = cover.m_color;
	const qreal paddingPt = std::max<qreal>(1, cover.m_paddingMM*pointsPerMM);
	spacer(band, paddingPt);

	if(!cover.m_logoPng.isEmpty() && cover.m_logoWidthMM > 0) {
		paragraph(band, Qt::AlignLeft, 0);
		used += image(cover.m_logoPng, cover.m_logoWidthMM, 0);
	}
	spacer(band, 8*pointsPerMM);

	if(!cover.m_reportType.trimmed().isEmpty())
		textLine(cover.m_reportType.trimmed().toUpper(), band, cover.m_reportTypeColor,
				 cover.m_reportTypePointSize, false);

	// The title and the subtitle lines may carry HTML entities, the way the printed report gets them;
	// the cover sets them with character formats of its own, so what goes in is their plain text.
	const QString title = htmlToPlainText(cover.m_title).trimmed();
	if(!title.isEmpty())
		textLine(title, band, cover.m_titleColor, cover.m_titlePointSize, true);
	for(const QString & rawLine : cover.m_subtitleLines) {
		const QString line = htmlToPlainText(rawLine).trimmed();
		if(!line.isEmpty())
			textLine(line, band, cover.m_subtitleColor, cover.m_subtitlePointSize, false);
	}

	// the band keeps the height of the printed one where its content leaves room for it
	spacer(band, std::max(paddingPt, cover.m_heightMM*pointsPerMM - used));
	if(cover.m_ruleColor.isValid() && cover.m_ruleMM > 0)
		spacer(cover.m_ruleColor, cover.m_ruleMM*pointsPerMM);

	// *** figure ***

	if(!cover.m_figurePng.isEmpty() && cover.m_figureWidthMM > 0) {
		paragraph(QColor(), Qt::AlignHCenter, 0, 8*pointsPerMM);
		used += image(cover.m_figurePng, cover.m_figureWidthMM, cover.m_figureHeightMM);
	}

	// *** project, result and facts at the foot of the page ***

	const unsigned int columns = std::max(1u, cover.m_factColumns);
	const unsigned int factRows = static_cast<unsigned int>((cover.m_facts.size() + columns - 1)/columns);
	const qreal cellPaddingPt = 2.0;
	const qreal factsGapPt = 4*pointsPerMM;
	const qreal resultGapPt = 3*pointsPerMM;

	qreal footHeight = 0;
	if(!cover.m_project.isEmpty())
		footHeight += cover.m_projectPointSize*lineSpacing;
	if(!cover.m_resultVerdict.isEmpty())
		footHeight += resultGapPt + std::max(cover.m_resultPointSize, cover.m_resultTextPointSize)*lineSpacing;
	if(factRows > 0)
		footHeight += factsGapPt + factRows*((cover.m_factLabelPointSize + cover.m_factValuePointSize)*lineSpacing
											 + 4*cellPaddingPt);
	const qreal footGap = std::max<qreal>(8*pointsPerMM, pageShare*ctx.m_contentHeightPt - used - footHeight);

	qreal nextGap = footGap;
	if(!cover.m_project.isEmpty()) {
		textLine(cover.m_project, QColor(), cover.m_projectColor, cover.m_projectPointSize, true, nextGap);
		nextGap = resultGapPt;
	}
	if(!cover.m_resultVerdict.isEmpty()) {
		paragraph(QColor(), Qt::AlignLeft, cover.m_resultTextPointSize, nextGap);
		cursor.insertText(cover.m_resultVerdict, charFormat(cover.m_resultColor, cover.m_resultPointSize, true));
		if(!cover.m_resultText.isEmpty())
			cursor.insertText(QStringLiteral("   ") + cover.m_resultText,
							  charFormat(cover.m_textColor, cover.m_resultTextPointSize, false));
		nextGap = factsGapPt;
	}

	if(factRows == 0)
		return;

	// The facts as a borderless table, label above value. Two rows per row of the grid and not label and
	// value in one cell: QTextOdfWriter turns a second paragraph of a cell into a cell of its own.
	paragraph(QColor(), Qt::AlignLeft, 0, nextGap);
	const int leadBlockNumber = doc.blockCount() - 1;

	QTextTableFormat tableFormat;
	tableFormat.setBorder(0);
	tableFormat.setCellSpacing(0);
	tableFormat.setCellPadding(cellPaddingPt*ODF_LENGTH_PER_POINT);
	tableFormat.setWidth(QTextLength(QTextLength::FixedLength, ctx.m_contentWidthPt));
	QVector<QTextLength> constraints;
	for(unsigned int col = 0; col < columns; ++col)
		constraints.push_back(QTextLength(QTextLength::FixedLength, ctx.m_contentWidthPt/columns));
	tableFormat.setColumnWidthConstraints(constraints);

	QTextTable * table = cursor.insertTable(static_cast<int>(2*factRows), static_cast<int>(columns), tableFormat);
	for(unsigned int i = 0; i < cover.m_facts.size(); ++i) {
		const int row = static_cast<int>(2*(i/columns));
		const int col = static_cast<int>(i % columns);
		QTextCursor labelCursor = table->cellAt(row, col).firstCursorPosition();
		labelCursor.insertText(cover.m_facts[i].first,
							   charFormat(cover.m_mutedColor, cover.m_factLabelPointSize, false));
		QTextCursor valueCursor = table->cellAt(row + 1, col).firstCursorPosition();
		valueCursor.insertText(cover.m_facts[i].second,
							   charFormat(cover.m_textColor, cover.m_factValuePointSize, false));
	}
	// the package post-process addresses the tables in the order they were created
	patch.m_cellBackgrounds.push_back(std::vector<QString>(2*factRows*columns));
	patch.m_tableHeaderRows.push_back(0);

	cursor = table->lastCursorPosition();
	cursor.movePosition(QTextCursor::End);
	markEmptyTableGap(cursor, doc.findBlockByNumber(leadBlockNumber));
	markEmptyTableGap(cursor, doc.lastBlock());
}

/*! Inserts the image of \a block at \a cursor.

	\param inserted Set to true only when an image element really reached the document. A block that
		carries neither a payload nor a path is no error, but it produces nothing - and the package
		post-process counts the draw:image elements of content.xml, so the caller must not spend an
		ordinal on it. Doing so shifted every following vector replacement onto the wrong picture.
*/
bool insertImage(QTextDocument & doc, QTextCursor & cursor, const SemanticBlock & block,
				 const OdtLayoutContext & ctx, unsigned int imageIndex, QString * errorMessage,
				 bool & inserted, bool withCaption = true) {
	inserted = false;
	QImage image;
	if(!block.m_imagePng.isEmpty()) {
		if(!image.loadFromData(block.m_imagePng, "PNG")) {
			if(errorMessage != nullptr)
				*errorMessage = QObject::tr("Cannot decode embedded PNG image.");
			return false;
		}
	}
	else if(!block.m_imagePath.isEmpty()) {
		if(!image.load(block.m_imagePath)) {
			if(errorMessage != nullptr)
				*errorMessage = QObject::tr("Cannot load image '%1'.").arg(block.m_imagePath);
			return false;
		}
	}
	else {
		return true;
	}

	inserted = true;
	const QString imageName = QString("report-image-%1").arg(imageIndex);
	const QUrl imageUrl(imageName);
	doc.addResource(QTextDocument::ImageResource, imageUrl, image);

	// The printed size is the item's drawn rectangle. The pixel count of the payload is the source
	// resolution and says nothing about how large the image appears in the report.
	qreal widthPt = 0;
	qreal heightPt = 0;
	if(block.m_drawnSizeDevicePx.isValid() && block.m_drawnSizeDevicePx.width() > 0 &&
	   block.m_drawnSizeDevicePx.height() > 0)
	{
		widthPt = block.m_drawnSizeDevicePx.width()*ctx.m_pointsPerDevicePixel;
		heightPt = block.m_drawnSizeDevicePx.height()*ctx.m_pointsPerDevicePixel;
	}
	else {
		widthPt = image.width()*0.75;
		heightPt = image.height()*0.75;
	}

	if(widthPt > ctx.m_contentWidthPt) {
		const qreal factor = ctx.m_contentWidthPt/widthPt;
		widthPt *= factor;
		heightPt *= factor;
	}
	if(heightPt > ctx.m_contentHeightPt) {
		const qreal factor = ctx.m_contentHeightPt/heightPt;
		widthPt *= factor;
		heightPt *= factor;
	}

	QTextImageFormat imageFormat;
	imageFormat.setName(imageUrl.toString());
	imageFormat.setWidth(widthPt*ODF_LENGTH_PER_POINT);
	imageFormat.setHeight(heightPt*ODF_LENGTH_PER_POINT);
	cursor.insertImage(imageFormat);

	// appendBlock() jumps to the document end, which must not happen inside a layout table cell
	if(withCaption && !block.m_caption.trimmed().isEmpty()) {
		QTextBlockFormat captionFormat;
		captionFormat.setAlignment(Qt::AlignHCenter);
		appendBlock(cursor, captionFormat);
		cursor.insertText(block.m_caption.trimmed());
	}
	return true;
}

/*! Resolves every character format into something the ODF writer can express.

	QTextOdfWriter exports FontPointSize but silently drops FontSizeAdjustment (how the HTML parser
	stores <h1>..<h4>) and FontPixelSize, and it writes the literal family "Sans" whenever a format
	carries no family of its own. Without this pass every heading arrives at body size and the whole
	document renders in the reader's default font.

	\param baseFont Document base font, the reference for the relative sizes.
	\param deviceDPI Resolution a pixel size was meant for.
	\param replaceFamilies If true, a family the text carries itself is replaced by the one of \a baseFont as well.
*/
void materializeCharacterFormats(QTextDocument & doc, const QFont & baseFont, double deviceDPI, bool replaceFamilies) {
	const qreal basePointSize = baseFont.pointSizeF() > 0 ? baseFont.pointSizeF() : 10.0;

	QTextCursor cursor(&doc);
	for(QTextBlock block = doc.begin(); block.isValid(); block = block.next()) {
		for(QTextBlock::iterator it = block.begin(); !it.atEnd(); ++it) {
			const QTextFragment fragment = it.fragment();
			if(!fragment.isValid())
				continue;
			QTextCharFormat format = fragment.charFormat();

			qreal pointSize = basePointSize;
			if(format.hasProperty(QTextFormat::FontPointSize) && format.fontPointSize() > 0)
				pointSize = format.fontPointSize();
			else if(format.hasProperty(QTextFormat::FontPixelSize))
				pointSize = format.property(QTextFormat::FontPixelSize).toInt()*72.0/deviceDPI;
			else if(format.hasProperty(QTextFormat::FontSizeAdjustment)) {
				const int index = qBound(0, format.property(QTextFormat::FontSizeAdjustment).toInt() + 2, 6);
				pointSize = basePointSize*HTML_FONT_SCALE[index];
			}

			QTextCharFormat merged;
			merged.setFontPointSize(pointSize);
			if(replaceFamilies || !format.hasProperty(QTextFormat::FontFamilies)) {
				QFont familyOnly;
				familyOnly.setFamily(baseFont.family());
				merged.setFont(familyOnly, QTextCharFormat::FontPropertiesSpecifiedOnly);
			}

			cursor.setPosition(fragment.position());
			cursor.setPosition(fragment.position() + fragment.length(), QTextCursor::KeepAnchor);
			cursor.mergeCharFormat(merged);
		}
	}
}

/*! Puts the printed spacing of one report item on the paragraphs that item produced: the space before
	on the FIRST of them, the space after on the LAST.

	An item is not always one paragraph. A frame may hand over a whole passage - a heading, its
	introduction, a sub heading, its sentence - as the text of a single item, and putting both distances
	on the paragraph the item starts with pushed the gap that belongs after the passage into the middle
	of it.

	Inside the passage the margins of the HTML are collapsed the way Qt lays them out: two adjacent
	paragraphs are separated by the LARGER of the two margins, not by their sum. QTextDocumentLayout
	does that, which is how the printed report spaces such a passage; ODF adds them instead, and every
	sub heading of a passage stood twice as far from its text as in print.

	\param doc Document being built.
	\param firstBlockNumber Number of the first block the item produced.
	\param topOdf Space before the item as an ODF length.
	\param bottomOdf Space after the item as an ODF length.
*/
void applyItemSpacing(QTextDocument & doc, int firstBlockNumber, qreal topOdf, qreal bottomOdf) {
	QTextCursor cursor(&doc);
	QTextBlock first = doc.findBlockByNumber(firstBlockNumber);
	if(!first.isValid())
		return;

	QTextBlock last = first;
	for(QTextBlock block = first; block.isValid(); block = block.next()) {
		QTextBlock next = block.next();
		if(next.isValid()) {
			const qreal collapsed = std::max(block.blockFormat().bottomMargin(), next.blockFormat().topMargin());
			QTextBlockFormat blockFormat = block.blockFormat();
			blockFormat.setBottomMargin(collapsed);
			cursor.setPosition(block.position());
			cursor.setBlockFormat(blockFormat);

			QTextBlockFormat nextFormat = next.blockFormat();
			nextFormat.setTopMargin(0);
			cursor.setPosition(next.position());
			cursor.setBlockFormat(nextFormat);
		}
		last = block;
	}

	QTextBlockFormat firstFormat = first.blockFormat();
	firstFormat.setTopMargin(topOdf);
	cursor.setPosition(first.position());
	cursor.setBlockFormat(firstFormat);

	QTextBlockFormat lastFormat = last.blockFormat();
	lastFormat.setBottomMargin(bottomOdf);
	cursor.setPosition(last.position());
	cursor.setBlockFormat(lastFormat);
}

/*! Marks blocks that carry an HTML heading as real headings.
	QTextOdfWriter itself ignores the heading level, but it is the marker a package post-process
	needs to turn text:p into text:h, and it makes the document structure explicit.
*/
void markHeadingBlocks(QTextDocument & doc, const QFont & baseFont) {
	const qreal basePointSize = baseFont.pointSizeF() > 0 ? baseFont.pointSizeF() : 10.0;
	QTextCursor cursor(&doc);
	for(QTextBlock block = doc.begin(); block.isValid(); block = block.next()) {
		// A shaded paragraph is the cover band: it is set large and bold because it stands on a
		// colour, not because it opens a chapter, and it has no place in the outline of the document.
		// The title of the table of contents is kept out for a reason of its own - it would list itself.
		if(block.blockFormat().background().style() != Qt::NoBrush ||
		   block.blockFormat().hasProperty(NO_OUTLINE_PROPERTY))
			continue;
		QTextBlock::iterator it = block.begin();
		if(it.atEnd())
			continue;
		const QTextCharFormat format = it.fragment().charFormat();
		if(format.fontWeight() < QFont::DemiBold)
			continue;
		const qreal size = format.fontPointSize();
		if(size <= basePointSize*1.05)
			continue;

		// map the resolved size back onto the HTML heading scale
		int level = 4;
		if(size >= basePointSize*1.9)
			level = 1;
		else if(size >= basePointSize*1.4)
			level = 2;
		else if(size >= basePointSize*1.15)
			level = 3;

		QTextBlockFormat blockFormat = block.blockFormat();
		blockFormat.setHeadingLevel(level);
		cursor.setPosition(block.position());
		cursor.setBlockFormat(blockFormat);
	}
}

/*! Collects the paragraph style indices of all heading blocks.
	QTextOdfWriter names each automatic paragraph style "p" + blockFormatIndex(), so the index is
	the handle a content.xml post-process needs to find those paragraphs again.
*/
std::map<int, int> collectHeadingLevels(const QTextDocument & doc) {
	std::map<int, int> levels;
	for(QTextBlock block = doc.begin(); block.isValid(); block = block.next()) {
		const int level = block.blockFormat().headingLevel();
		if(level > 0)
			levels[block.blockFormatIndex()] = level;
	}
	return levels;
}

/*! Collects the font size every paragraph style is to be set to, keyed by style index.
	Read after everything else is formatted: setting a margin gives a block a new format index.
*/
std::map<int, double> collectParagraphFontSizes(const QTextDocument & doc) {
	std::map<int, double> sizes;
	for(QTextBlock block = doc.begin(); block.isValid(); block = block.next()) {
		const QVariant size = block.blockFormat().property(PARAGRAPH_FONT_SIZE_PROPERTY);
		if(size.isValid())
			sizes[block.blockFormatIndex()] = size.toDouble();
	}
	return sizes;
}

/*! True if the report leaves page one without header and footer. */
bool hasBareCoverPage(const SemanticDocument & document) {
	if(!document.m_header.m_visible && !document.m_footer.m_visible)
		return false;
	return document.m_header.m_skipOnFirstPage || document.m_footer.m_skipOnFirstPage;
}

/*! Puts the cover page onto a master page that carries no running decoration.

	The printed report leaves page one bare (ReportSettingsBase::m_skipFooterOnFirstPage). ODF has no
	such switch - a page without header and footer is a master page of its own, selected by the
	paragraph that opens the page. The paragraph starting page two switches back explicitly: relying
	on style:next-style-name alone would leave the whole report bare in a reader that ignores it.
*/
void assignCoverMasterPage(QTextDocument & doc) {
	QTextBlock first = doc.begin();
	if(!first.isValid())
		return;

	QTextCursor cursor(&doc);
	QTextBlockFormat coverFormat = first.blockFormat();
	coverFormat.setProperty(MASTER_PAGE_PROPERTY, QString::fromLatin1(FIRST_MASTER_PAGE));
	cursor.setPosition(first.position());
	cursor.setBlockFormat(coverFormat);

	for(QTextBlock block = first.next(); block.isValid(); block = block.next()) {
		if(!(block.blockFormat().pageBreakPolicy() & QTextFormat::PageBreak_AlwaysBefore))
			continue;
		QTextBlockFormat bodyFormat = block.blockFormat();
		bodyFormat.setProperty(MASTER_PAGE_PROPERTY, QString::fromLatin1(STANDARD_MASTER_PAGE));
		// the master page change is the page break; keeping fo:break-before as well risks a second
		// one, and an empty page between the cover and the report
		bodyFormat.setPageBreakPolicy(QTextFormat::PageBreak_Auto);
		cursor.setPosition(block.position());
		cursor.setBlockFormat(bodyFormat);
		break;
	}
}

/*! Deepest outline level the table of contents of the document lists, 0 when it has none. */
unsigned int contentsDepth(const SemanticDocument & document) {
	unsigned int depth = 0;
	for(const SemanticFrame & frame : document.m_frames) {
		for(const SemanticContentsEntry & entry : frame.m_contentsEntries)
			depth = std::max(depth, entry.m_level);
	}
	return std::min<unsigned int>(depth, 10);	// ODF knows ten outline levels
}

/*! Name of the paragraph style an entry of the given level is printed in. */
QString contentsStyleName(unsigned int level) {
	return QString("Contents_20_%1").arg(level);
}

/*! Colour the table of contents of the document is printed in; invalid when it has none. */
QColor contentsColor(const SemanticDocument & document) {
	for(const SemanticFrame & frame : document.m_frames) {
		if(!frame.m_contentsEntries.empty())
			return frame.m_contentsColor;
	}
	return QColor();
}

/*! Builds the table of contents as the index field of ODF.

	The printed contents is a table of fixed text, and its page numbers are the ones of the printed
	report - a reflowed document paginates differently, so they would be wrong from the first line on.
	A field carries no numbers of its own: the reader fills it from the outline of the document, and
	the entries written into its body are only what is shown until it is first updated.

	The source counts outline levels, which is the form both Word and LibreOffice build a contents
	from. It carries no index title: Word drops that one the moment the field is updated, so the
	title is a paragraph of its own in front of the field.
*/
QByteArray buildContentsXml(const SemanticFrame & frame, unsigned int depth) {
	QByteArray data;
	QXmlStreamWriter xml(&data);
	xml.writeStartElement("text:table-of-content");
	xml.writeNamespace("urn:oasis:names:tc:opendocument:xmlns:text:1.0", "text");
	xml.writeNamespace("urn:oasis:names:tc:opendocument:xmlns:style:1.0", "style");
	xml.writeAttribute("text:name", "Table of Contents");
	// not protected: the report is handed on to be worked on, and a locked section is in the way
	xml.writeAttribute("text:protected", "false");

	xml.writeStartElement("text:table-of-content-source");
	xml.writeAttribute("text:outline-level", QString::number(depth));
	xml.writeAttribute("text:use-outline-level", "true");
	xml.writeAttribute("text:use-index-marks", "false");
	xml.writeAttribute("text:use-index-source-styles", "false");
	// No index title: Word throws it away the moment the field is updated. The writer puts the title
	// in front of the field as a paragraph of its own instead, which no update can touch.
	for(unsigned int level = 1; level <= depth; ++level) {
		xml.writeStartElement("text:table-of-content-entry-template");
		xml.writeAttribute("text:outline-level", QString::number(level));
		xml.writeAttribute("text:style-name", contentsStyleName(level));
		xml.writeEmptyElement("text:index-entry-text");
		xml.writeStartElement("text:index-entry-tab-stop");
		xml.writeAttribute("style:type", "right");
		xml.writeEndElement();
		xml.writeEmptyElement("text:index-entry-page-number");
		xml.writeEndElement();
	}
	xml.writeEndElement();	// text:table-of-content-source

	xml.writeStartElement("text:index-body");
	for(const SemanticContentsEntry & entry : frame.m_contentsEntries) {
		const unsigned int level = std::max<unsigned int>(1, std::min(entry.m_level, depth));
		xml.writeStartElement("text:p");
		xml.writeAttribute("text:style-name", contentsStyleName(level));
		// the entries arrive HTML escaped, the way the printed table of contents needs them
		xml.writeCharacters(htmlToPlainText(entry.m_text));
		xml.writeEmptyElement("text:tab");
		if(entry.m_page > 0)
			xml.writeCharacters(QString::number(entry.m_page));
		xml.writeEndElement();
	}
	xml.writeEndElement();	// text:index-body

	xml.writeEndElement();	// text:table-of-content
	return data;
}

/*! Collects the XML to be written behind a paragraph, keyed by its style index.
	Read after everything else is formatted: setting a margin gives a block a new format index. */
std::map<int, QByteArray> collectInsertedAfterParagraph(const QTextDocument & doc) {
	std::map<int, QByteArray> inserted;
	for(QTextBlock block = doc.begin(); block.isValid(); block = block.next()) {
		const QVariant xml = block.blockFormat().property(INSERT_AFTER_PROPERTY);
		if(xml.isValid())
			inserted[block.blockFormatIndex()] = xml.toByteArray();
	}
	return inserted;
}

/*! Collects the paragraph style index of every paragraph that opens a named master page.
	Read after everything else is formatted: setting a margin gives a block a new format index. */
std::map<int, QString> collectMasterPages(const QTextDocument & doc) {
	std::map<int, QString> masterPages;
	for(QTextBlock block = doc.begin(); block.isValid(); block = block.next()) {
		const QVariant name = block.blockFormat().property(MASTER_PAGE_PROPERTY);
		if(name.isValid())
			masterPages[block.blockFormatIndex()] = name.toString();
	}
	return masterPages;
}

/*! Writes one <style:style> for a heading level. */
void writeHeadingStyle(QXmlStreamWriter & xml, int level, qreal pointSize) {
	xml.writeStartElement("style:style");
	xml.writeAttribute("style:name", QString("Heading_20_%1").arg(level));
	xml.writeAttribute("style:display-name", QString("Heading %1").arg(level));
	xml.writeAttribute("style:family", "paragraph");
	xml.writeAttribute("style:parent-style-name", "Standard");
	xml.writeAttribute("style:default-outline-level", QString::number(level));
	xml.writeAttribute("style:class", "text");
	xml.writeStartElement("style:paragraph-properties");
	xml.writeAttribute("fo:margin-top", "4mm");
	xml.writeAttribute("fo:margin-bottom", "2mm");
	xml.writeAttribute("fo:keep-with-next", "always");
	xml.writeEndElement();
	xml.writeStartElement("style:text-properties");
	xml.writeAttribute("fo:font-size", QString::number(pointSize, 'f', 1) + "pt");
	xml.writeAttribute("fo:font-weight", "bold");
	xml.writeEndElement();
	xml.writeEndElement();
}

/*! Writes the running header or footer as one tabbed paragraph.
	The cells of the printed decoration carry HTML; this is a plain text:p, so they are flattened -
	writing the markup through would print the tags themselves. */
void writeDecorationTable(QXmlStreamWriter & xml, const SemanticPageDecoration & decoration,
						  const QString & styleName) {
	const QString left = htmlToPlainText(decoration.m_leftHtml).trimmed();
	const QString center = htmlToPlainText(decoration.m_centerHtml).trimmed();
	const QString right = htmlToPlainText(decoration.m_rightHtml).trimmed();

	xml.writeStartElement("text:p");
	xml.writeAttribute("text:style-name", styleName);
	if(!left.isEmpty())
		xml.writeCharacters(left);
	if(!center.isEmpty()) {
		xml.writeEmptyElement("text:tab");
		xml.writeCharacters(center);
	}
	if(!decoration.m_logoPng.isEmpty() && decoration.m_logoHeightMM > 0) {
		const QImage logo = QImage::fromData(decoration.m_logoPng, "PNG");
		const double aspect = logo.height() > 0 ? logo.width()/(double)logo.height() : 1.0;
		// the logo belongs at the right edge; without a centre cell it needs both tabs to get there
		xml.writeEmptyElement("text:tab");
		if(center.isEmpty())
			xml.writeEmptyElement("text:tab");
		xml.writeStartElement("draw:frame");
		xml.writeAttribute("draw:name", "headerLogo");
		xml.writeAttribute("text:anchor-type", "as-char");
		xml.writeAttribute("svg:width", QString::number(decoration.m_logoHeightMM*aspect, 'f', 2) + "mm");
		xml.writeAttribute("svg:height", QString::number(decoration.m_logoHeightMM, 'f', 2) + "mm");
		xml.writeStartElement("draw:image");
		xml.writeAttribute("xlink:href", HEADER_LOGO_PATH);
		xml.writeAttribute("xlink:type", "simple");
		xml.writeAttribute("xlink:show", "embed");
		xml.writeAttribute("xlink:actuate", "onLoad");
		xml.writeEndElement();
		xml.writeEndElement();
	}
	if(decoration.m_showPageNumbers) {
		xml.writeEmptyElement("text:tab");
		// The wording is the one the printed footer carries, with the two numbers replaced by the
		// fields of the reader - "%1 / %2" would be a second, untranslated phrasing of the same thing.
		QString format = htmlToPlainText(decoration.m_pageNumberFormat);
		if(format.indexOf(QLatin1String("%1")) < 0 ||
		   format.indexOf(QLatin1String("%2")) < format.indexOf(QLatin1String("%1")))
			format = QStringLiteral("%1 / %2");
		const int pagePos = format.indexOf(QLatin1String("%1"));
		const int countPos = format.indexOf(QLatin1String("%2"));
		xml.writeCharacters(format.left(pagePos));
		xml.writeStartElement("text:page-number");
		xml.writeAttribute("text:select-page", "current");
		xml.writeCharacters("1");
		xml.writeEndElement();
		xml.writeCharacters(format.mid(pagePos + 2, countPos - pagePos - 2));
		xml.writeStartElement("text:page-count");
		xml.writeCharacters("1");
		xml.writeEndElement();
		xml.writeCharacters(format.mid(countPos + 2));
	}
	else if(!right.isEmpty() && decoration.m_logoPng.isEmpty()) {
		// without a centre cell the right one needs both tabs to reach the right edge
		xml.writeEmptyElement("text:tab");
		if(center.isEmpty())
			xml.writeEmptyElement("text:tab");
		xml.writeCharacters(right);
	}
	xml.writeEndElement();
}

} // namespace

QFont OdtReportWriter::exportFont(const QFont & font) const {
	if(m_fontFamily.isEmpty())
		return font;
	QFont result(font);
	result.setFamilies(QStringList() << m_fontFamily);
	return result;
}


QByteArray OdtReportWriter::buildStylesXml(const SemanticDocument & document) const {
	const SemanticPageLayout & layout = document.m_pageLayout;
	const QFont font = exportFont(document.m_defaultFont);
	const QString family = font.family();
	const qreal baseSize = font.pointSizeF() > 0 ? font.pointSizeF() : 10.0;

	const auto mm = [](double value) { return QString::number(value, 'f', 2) + "mm"; };

	QByteArray data;
	QXmlStreamWriter xml(&data);
	xml.setAutoFormatting(true);
	xml.writeStartDocument("1.0");

	xml.writeStartElement("office:document-styles");
	xml.writeAttribute("xmlns:office", "urn:oasis:names:tc:opendocument:xmlns:office:1.0");
	xml.writeAttribute("xmlns:style", "urn:oasis:names:tc:opendocument:xmlns:style:1.0");
	xml.writeAttribute("xmlns:text", "urn:oasis:names:tc:opendocument:xmlns:text:1.0");
	xml.writeAttribute("xmlns:fo", "urn:oasis:names:tc:opendocument:xmlns:xsl-fo-compatible:1.0");
	xml.writeAttribute("xmlns:svg", "urn:oasis:names:tc:opendocument:xmlns:svg-compatible:1.0");
	xml.writeAttribute("xmlns:draw", "urn:oasis:names:tc:opendocument:xmlns:drawing:1.0");
	xml.writeAttribute("xmlns:xlink", "http://www.w3.org/1999/xlink");
	xml.writeAttribute("office:version", "1.2");

	xml.writeStartElement("office:font-face-decls");
	xml.writeStartElement("style:font-face");
	xml.writeAttribute("style:name", family);
	xml.writeAttribute("svg:font-family", family);
	xml.writeAttribute("style:font-family-generic", "swiss");
	xml.writeAttribute("style:font-pitch", "variable");
	xml.writeEndElement();
	xml.writeEndElement();

	xml.writeStartElement("office:styles");
	xml.writeStartElement("style:default-style");
	xml.writeAttribute("style:family", "paragraph");
	xml.writeStartElement("style:text-properties");
	xml.writeAttribute("style:font-name", family);
	xml.writeAttribute("fo:font-family", family);
	xml.writeAttribute("fo:font-size", QString::number(baseSize, 'f', 1) + "pt");
	xml.writeEndElement();
	xml.writeEndElement();

	xml.writeStartElement("style:style");
	xml.writeAttribute("style:name", "Standard");
	xml.writeAttribute("style:family", "paragraph");
	xml.writeAttribute("style:class", "text");
	xml.writeEndElement();

	// same relative scale the HTML parser applies to <h1>..<h4>
	writeHeadingStyle(xml, 1, baseSize*2.0);
	writeHeadingStyle(xml, 2, baseSize*1.5);
	writeHeadingStyle(xml, 3, baseSize*1.2);
	writeHeadingStyle(xml, 4, baseSize);

	const double contentWidthPt = layout.contentWidthPoints();

	// Styles of the table of contents field: the reader sets its entries in these, so what the printed
	// contents does with a colour and an indent per level has to be in the style, not in the text.
	const unsigned int depth = contentsDepth(document);
	if(depth > 0) {
		const QColor entryColor = contentsColor(document);
		// the printed contents indent a section by four non breaking spaces and give every row the
		// padding of a table cell, chapters included
		const double indentPerLevelMM = 3.0;
		for(unsigned int level = 1; level <= depth; ++level) {
			const double indentMM = (level - 1)*indentPerLevelMM;
			xml.writeStartElement("style:style");
			xml.writeAttribute("style:name", contentsStyleName(level));
			xml.writeAttribute("style:display-name", QString("Contents %1").arg(level));
			xml.writeAttribute("style:family", "paragraph");
			xml.writeAttribute("style:parent-style-name", "Standard");
			xml.writeAttribute("style:class", "index");
			xml.writeStartElement("style:paragraph-properties");
			xml.writeAttribute("fo:margin-left", mm(indentMM));
			xml.writeAttribute("fo:margin-top", "1mm");
			xml.writeAttribute("fo:margin-bottom", "1mm");
			xml.writeStartElement("style:tab-stops");
			xml.writeStartElement("style:tab-stop");
			// measured from the left indent of the paragraph, so the numbers of every level line up
			xml.writeAttribute("style:position",
							   QString::number(contentWidthPt - indentMM*72.0/25.4, 'f', 2) + "pt");
			xml.writeAttribute("style:type", "right");
			xml.writeAttribute("style:leader-style", "none");
			xml.writeEndElement();
			xml.writeEndElement();
			xml.writeEndElement();
			xml.writeStartElement("style:text-properties");
			if(level == 1)
				xml.writeAttribute("fo:font-weight", "bold");
			if(entryColor.isValid())
				xml.writeAttribute("fo:color", entryColor.name());
			xml.writeEndElement();
			xml.writeEndElement();
		}
	}

	// Header and footer are one paragraph with a centre and a right tab stop, which is how the three
	// cells of the printed decoration end up left, centred and right aligned.
	for(int side = 0; side < 2; ++side) {
		const bool isHeader = side == 0;
		const SemanticPageDecoration & decoration = isHeader ? document.m_header : document.m_footer;
		xml.writeStartElement("style:style");
		xml.writeAttribute("style:name", isHeader ? "Header" : "Footer");
		xml.writeAttribute("style:family", "paragraph");
		xml.writeAttribute("style:parent-style-name", "Standard");
		xml.writeAttribute("style:class", "extra");
		xml.writeStartElement("style:paragraph-properties");
		// the rule frames the text column the way the printed page does: under the header, over the footer
		if(decoration.m_ruleColor.isValid() && decoration.m_ruleWidthPt > 0) {
			const QString rule = QString::number(decoration.m_ruleWidthPt, 'f', 2) + "pt solid " +
								 decoration.m_ruleColor.name();
			xml.writeAttribute(isHeader ? "fo:border-bottom" : "fo:border-top", rule);
			xml.writeAttribute(isHeader ? "fo:padding-bottom" : "fo:padding-top", "1mm");
		}
		xml.writeStartElement("style:tab-stops");
		xml.writeStartElement("style:tab-stop");
		xml.writeAttribute("style:position", QString::number(contentWidthPt/2.0, 'f', 2) + "pt");
		xml.writeAttribute("style:type", "center");
		xml.writeEndElement();
		xml.writeStartElement("style:tab-stop");
		xml.writeAttribute("style:position", QString::number(contentWidthPt, 'f', 2) + "pt");
		xml.writeAttribute("style:type", "right");
		xml.writeEndElement();
		xml.writeEndElement();
		xml.writeEndElement();
		xml.writeStartElement("style:text-properties");
		const double scale = decoration.m_fontScale > 0 ? decoration.m_fontScale : 1.0;
		xml.writeAttribute("fo:font-size", QString::number(baseSize*scale, 'f', 1) + "pt");
		if(decoration.m_textColor.isValid())
			xml.writeAttribute("fo:color", decoration.m_textColor.name());
		if(decoration.m_bold)
			xml.writeAttribute("fo:font-weight", "bold");
		xml.writeEndElement();
		xml.writeEndElement();
	}
	xml.writeEndElement();	// office:styles

	const auto writePageGeometry = [&]() {
		xml.writeStartElement("style:page-layout-properties");
		xml.writeAttribute("fo:page-width", mm(layout.m_pageWidthMM));
		xml.writeAttribute("fo:page-height", mm(layout.m_pageHeightMM));
		xml.writeAttribute("style:print-orientation", layout.m_landscape ? "landscape" : "portrait");
		xml.writeAttribute("fo:margin-top", mm(layout.m_marginTopMM));
		xml.writeAttribute("fo:margin-bottom", mm(layout.m_marginBottomMM));
		xml.writeAttribute("fo:margin-left", mm(layout.m_marginLeftMM));
		xml.writeAttribute("fo:margin-right", mm(layout.m_marginRightMM));
		xml.writeEndElement();
	};

	xml.writeStartElement("office:automatic-styles");
	xml.writeStartElement("style:page-layout");
	xml.writeAttribute("style:name", "pm1");
	writePageGeometry();
	if(document.m_header.m_visible) {
		xml.writeStartElement("style:header-style");
		xml.writeStartElement("style:header-footer-properties");
		xml.writeAttribute("fo:min-height", "8mm");
		xml.writeAttribute("fo:margin-bottom", "4mm");
		xml.writeEndElement();
		xml.writeEndElement();
	}
	if(document.m_footer.m_visible) {
		xml.writeStartElement("style:footer-style");
		xml.writeStartElement("style:header-footer-properties");
		// No gap and no reserve above the footer line: the printed report fills a page down to its footer rule
		// and the pages are broken where it breaks them, and the reader lays the same content out a few points
		// taller.
		xml.writeAttribute("fo:min-height", "0mm");
		xml.writeAttribute("fo:margin-top", "0mm");
		xml.writeEndElement();
		xml.writeEndElement();
	}
	xml.writeEndElement();	// style:page-layout
	// the cover page keeps the sheet geometry but reserves no band for header and footer
	if(hasBareCoverPage(document)) {
		xml.writeStartElement("style:page-layout");
		xml.writeAttribute("style:name", "pm2");
		writePageGeometry();
		xml.writeEndElement();
	}
	xml.writeEndElement();	// office:automatic-styles

	xml.writeStartElement("office:master-styles");
	xml.writeStartElement("style:master-page");
	xml.writeAttribute("style:name", STANDARD_MASTER_PAGE);
	xml.writeAttribute("style:page-layout-name", "pm1");
	if(document.m_header.m_visible) {
		xml.writeStartElement("style:header");
		writeDecorationTable(xml, document.m_header, "Header");
		xml.writeEndElement();
	}
	if(document.m_footer.m_visible) {
		xml.writeStartElement("style:footer");
		writeDecorationTable(xml, document.m_footer, "Footer");
		xml.writeEndElement();
	}
	xml.writeEndElement();	// style:master-page
	if(hasBareCoverPage(document)) {
		xml.writeEmptyElement("style:master-page");
		xml.writeAttribute("style:name", FIRST_MASTER_PAGE);
		xml.writeAttribute("style:display-name", "First Page");
		xml.writeAttribute("style:page-layout-name", "pm2");
		xml.writeAttribute("style:next-style-name", STANDARD_MASTER_PAGE);
	}
	xml.writeEndElement();	// office:master-styles

	xml.writeEndElement();	// office:document-styles
	xml.writeEndDocument();
	return data;
}

bool OdtReportWriter::patchPackage(const QString & /*filePath*/, const OdtPackagePatch & /*patch*/,
								   QString * /*errorMessage*/) const {
	return true;	// no ZIP library in QtExt - see the declaration
}

QString OdtReportWriter::formatId() const {
	return QStringLiteral("odt");
}

QString OdtReportWriter::displayName() const {
	return QObject::tr("OpenDocument Text");
}

QString OdtReportWriter::fileFilter() const {
	return QObject::tr("OpenDocument Text file (*.odt)");
}

QStringList OdtReportWriter::fileExtensions() const {
	return QStringList() << QStringLiteral("odt");
}

bool OdtReportWriter::write(const SemanticDocument & document, const QString & filePath, QString * errorMessage) const {
	FUNCID(OdtReportWriter::write);

	QFileInfo fileInfo(filePath);
	if(!ensureDirectory(fileInfo.absoluteDir(), errorMessage))
		return false;

	OdtLayoutContext ctx;
	ctx.m_pointsPerDevicePixel = document.m_pageLayout.pointsPerDevicePixel();
	ctx.m_contentWidthPt = document.m_pageLayout.contentWidthPoints();
	ctx.m_contentHeightPt = document.m_pageLayout.contentHeightPoints();
	ctx.m_baseFont = exportFont(document.m_defaultFont);
	if(ctx.m_baseFont.pointSizeF() > 0)
		ctx.m_baseFontPointSize = ctx.m_baseFont.pointSizeF();

	QTextDocument outDoc;
	// The style sheet carries the report's heading colors; insertHtml() only resolves them when the
	// document knows the sheet, and the resolved foreground brush is what actually reaches the ODF.
	if(!document.m_defaultStyleSheet.isEmpty())
		outDoc.setDefaultStyleSheet(document.m_defaultStyleSheet);
	outDoc.setDefaultFont(ctx.m_baseFont);

	QTextCursor cursor(&outDoc);
	OdtPackagePatch patch;
	bool firstFrameWritten = false;
	unsigned int imageIndex = 0;

	// The raster is what QTextDocument lays out; the package post-process swaps in the vector form,
	// which keeps the labels of a diagram real text.
	// Those labels name the faces the charts were drawn with, which the reader need not have either, so they
	// are set in the replacement family as well, see the constructor.
	auto registerVectorForm = [&patch, this](const SemanticBlock & b, unsigned int index) {
		if(b.m_imageSvg.isEmpty())
			return;
		QByteArray svg = b.m_imageSvg;
		if(!m_fontFamily.isEmpty()) {
			static const QRegularExpression FONT_FAMILY("font-family=\"[^\"]*\"");
			svg = QString::fromUtf8(svg).replace(FONT_FAMILY, QString("font-family=\"%1\"").arg(m_fontFamily)).toUtf8();
		}
		const QString svgPath = QString("Pictures/vector%1.svg").arg(index);
		patch.m_parts.push_back(OdtPackagePart{svgPath, QStringLiteral("image/svg+xml"), svg});
		patch.m_imageReplacements[static_cast<int>(index)] = svgPath;
	};

	const unsigned int depth = contentsDepth(document);
	// Page of the printed report the last written frame stands on. A frame the printed report moved to a
	// page of its own - because it was asked to or because it did not fit any more - opens a page here as
	// well; letting the reader reflow the frames instead tears a heading from its diagram and a map from
	// its text, and the export ends up with pages the printed report does not have.
	unsigned int lastPrintedPage = 0;
	// Table that closed the last frame written, nullptr if that frame ended in anything else. The rest of a
	// long table the printed report split over pages is appended to it: the reader paginates the table by
	// itself and repeats its header rows, and a forced break between the parts left a page half empty
	// wherever a row wraps here that the printed report clips.
	QTextTable * openTable = nullptr;

	for(size_t frameIndex = 0; frameIndex < document.m_frames.size(); ++frameIndex) {
		const SemanticFrame & frame = document.m_frames[frameIndex];
		const bool startsPrintedPage = firstFrameWritten &&
				(frame.m_startsNewPage || frame.m_pageNumber > lastPrintedPage);

		if(frame.m_continuesPrevious && openTable != nullptr && frame.m_blocks.size() == 1 &&
		   frame.m_blocks.front().m_type == SemanticBlockType::Table &&
		   frame.m_blocks.front().m_caption.trimmed().isEmpty())
		{
			const TableExportModel & part = frame.m_blocks.front().m_table;
			if(part.m_cols == static_cast<unsigned int>(openTable->columns()) && part.m_rows > part.m_headerRows) {
				// the part repeats the header rows of the table, which the open one already has
				const int firstNewRow = openTable->rows();
				openTable->appendRows(static_cast<int>(part.m_rows - part.m_headerRows));
				fillTableRows(openTable, firstNewRow, part, part.m_headerRows, patch.m_cellBackgrounds.back());
				lastPrintedPage = frame.m_pageNumber;
				continue;
			}
		}
		openTable = nullptr;

		// The printed table of contents is replaced by the index field of ODF, which the reader fills
		// from the outline of the document - the page numbers of the printed report do not survive the
		// reflow. What is left here is its title and the paragraph the field is written behind.
		if(!frame.m_contentsEntries.empty() && depth > 0) {
			// The title stands in front of the field and not inside it: an index title is the first
			// thing Word discards when the field is updated. It is no heading of the document either -
			// the contents must not list itself.
			const QString contentsTitle = htmlToPlainText(frame.m_contentsTitle).trimmed();
			bool pendingContentsBreak = startsPrintedPage;
			if(!contentsTitle.isEmpty()) {
				QTextBlockFormat titleFormat;
				if(pendingContentsBreak) {
					titleFormat.setPageBreakPolicy(QTextFormat::PageBreak_AlwaysBefore);
					pendingContentsBreak = false;
				}
				titleFormat.setProperty(NO_OUTLINE_PROPERTY, true);
				titleFormat.setBottomMargin(4.0*ODF_LENGTH_PER_POINT);
				appendBlock(cursor, titleFormat);
				QTextCharFormat titleCharFormat;
				titleCharFormat.setFontPointSize(2.0*ctx.m_baseFontPointSize);
				titleCharFormat.setFontWeight(QFont::Bold);
				if(frame.m_contentsColor.isValid())
					titleCharFormat.setForeground(frame.m_contentsColor);
				cursor.insertText(contentsTitle, titleCharFormat);
			}

			// the field itself cannot carry a page break, so the paragraph it is written behind does
			QTextBlockFormat markerFormat;
			if(pendingContentsBreak)
				markerFormat.setPageBreakPolicy(QTextFormat::PageBreak_AlwaysBefore);
			markerFormat.setProperty(PARAGRAPH_FONT_SIZE_PROPERTY, 1.0);	// collapses to a hairline
			markerFormat.setProperty(INSERT_AFTER_PROPERTY, buildContentsXml(frame, depth));
			appendBlock(cursor, markerFormat);
			firstFrameWritten = true;
			lastPrintedPage = frame.m_pageNumber;
			continue;
		}

		if(frame.m_blocks.empty())
			continue;

		// The frames carry their own headings; synthesizing one from the first line of text would
		// flatten the report's heading hierarchy and duplicate it.
		bool pendingPageBreak = startsPrintedPage;
		lastPrintedPage = frame.m_pageNumber;

		QTextTable * tableBlock = nullptr;	// the table the last block written is, see openTable
		// a frame that describes a cover leaves out the blocks that are part of it, see insertCover()
		const bool frameHasCover = std::any_of(frame.m_blocks.begin(), frame.m_blocks.end(),
											   [](const SemanticBlock & b) { return b.m_coverBand.m_color.isValid(); });
		for(size_t blockIndex = 0; blockIndex < frame.m_blocks.size(); ++blockIndex) {
			const SemanticBlock & block = frame.m_blocks[blockIndex];
			tableBlock = nullptr;
			if(frameHasCover && block.m_inCoverBand)
				continue;

			QTextBlockFormat blockFormat;
			if(pendingPageBreak) {
				blockFormat.setPageBreakPolicy(QTextFormat::PageBreak_AlwaysBefore);
				pendingPageBreak = false;
			}
			// The printed report spaces items with explicit gaps; reproducing them as paragraph margins
			// keeps the vertical rhythm instead of faking it with empty paragraphs. Applied after the item
			// is inserted, because it may produce more than one paragraph and only the outermost two carry
			// the gap - see applyItemSpacing().
			const int firstBlockNumber = outDoc.blockCount();
			const qreal topOdf = spacingToOdfLength(block.m_spaceBeforeDevicePx, ctx);
			const qreal bottomOdf = spacingToOdfLength(block.m_spaceAfterDevicePx, ctx);

			// A map shares its line with the colour bar or the legend table in the printed report;
			// a borderless two-column layout table reproduces that instead of stacking them onto
			// separate pages.
			if(block.m_besideNext && blockIndex + 1 < frame.m_blocks.size() &&
			   (block.m_type == SemanticBlockType::Chart || block.m_type == SemanticBlockType::Figure) &&
			   (frame.m_blocks[blockIndex + 1].m_type == SemanticBlockType::Chart ||
				frame.m_blocks[blockIndex + 1].m_type == SemanticBlockType::Figure ||
				frame.m_blocks[blockIndex + 1].m_type == SemanticBlockType::Table))
			{
				const SemanticBlock & rightBlock = frame.m_blocks[blockIndex + 1];
				appendBlock(cursor, blockFormat);
				const int layoutLeadBlockNumber = outDoc.blockCount() - 1;

				qreal leftPt = block.m_drawnSizeDevicePx.width()*ctx.m_pointsPerDevicePixel;
				qreal rightPt = rightBlock.m_type == SemanticBlockType::Table
								? tableWidthPt(rightBlock.m_table, ctx)
								: rightBlock.m_drawnSizeDevicePx.width()*ctx.m_pointsPerDevicePixel;
				if(leftPt <= 0)
					leftPt = ctx.m_contentWidthPt*0.75;
				if(rightPt <= 0)
					rightPt = ctx.m_contentWidthPt - leftPt;

				const qreal padPt = 3.0;
				qreal colLeft = leftPt + 2*padPt;
				qreal colRight = rightPt + 2*padPt;
				const qreal total = colLeft + colRight;
				if(total > ctx.m_contentWidthPt) {
					const qreal shrink = ctx.m_contentWidthPt/total;
					colLeft *= shrink;
					colRight *= shrink;
				}

				QTextTableFormat layoutFormat;
				layoutFormat.setBorder(0);
				layoutFormat.setCellPadding(padPt);
				layoutFormat.setCellSpacing(0);
				layoutFormat.setWidth(QTextLength(QTextLength::FixedLength, colLeft + colRight));
				QVector<QTextLength> layoutColumns;
				layoutColumns.push_back(QTextLength(QTextLength::FixedLength, colLeft));
				layoutColumns.push_back(QTextLength(QTextLength::FixedLength, colRight));
				layoutFormat.setColumnWidthConstraints(layoutColumns);
				// the printed pair is centred on the page, the legend centred beside the map
				layoutFormat.setAlignment(Qt::AlignHCenter);

				QTextTable * layoutTable = cursor.insertTable(1, 2, layoutFormat);
				patch.m_cellBackgrounds.push_back(std::vector<QString>{QString(), QString()});
				patch.m_tableHeaderRows.push_back(0);
				for(int side = 0; side < 2; ++side) {
					const SemanticBlock & cellBlock = side == 0 ? block : rightBlock;
					QTextTableCell layoutCell = layoutTable->cellAt(0, side);
					QTextTableCellFormat layoutCellFormat = layoutCell.format().toTableCellFormat();
					layoutCellFormat.setVerticalAlignment(QTextCharFormat::AlignMiddle);
					layoutCell.setFormat(layoutCellFormat);
					QTextCursor cellCursor = layoutCell.firstCursorPosition();
					if(cellBlock.m_type == SemanticBlockType::Table) {
						insertLegendParagraphs(outDoc, cellCursor, cellBlock.m_table, ctx, imageIndex);
					}
					else {
						bool inserted = false;
						if(!insertImage(outDoc, cellCursor, cellBlock, ctx, imageIndex + 1, errorMessage,
										inserted, false))
							return false;
						if(inserted) {
							++imageIndex;
							registerVectorForm(cellBlock, imageIndex);
						}
					}
				}
				cursor = layoutTable->lastCursorPosition();
				cursor.movePosition(QTextCursor::End);
				markEmptyTableGap(cursor, outDoc.findBlockByNumber(layoutLeadBlockNumber));
				markEmptyTableGap(cursor, outDoc.lastBlock());

				// the pair is one item of the printed report: the left one carries the gap above, the
				// right one the gap below, which is the same rule the frames lay them out by
				applyItemSpacing(outDoc, firstBlockNumber, topOdf,
								 spacingToOdfLength(rightBlock.m_spaceAfterDevicePx, ctx));

				++blockIndex;			// the right block is consumed as well
				firstFrameWritten = true;
				continue;
			}

			// The cover is built from its description; the blocks marked as part of it carry what an
			// exporter without a cover of its own prints instead, and are already in it.
			if(block.m_coverBand.m_color.isValid()) {
				insertCover(outDoc, cursor, block.m_coverBand, ctx, patch, imageIndex);
				firstFrameWritten = true;
				continue;
			}

			switch(block.m_type) {
				case SemanticBlockType::Text: {
					appendBlock(cursor, blockFormat);
					const int appendedBlockNumber = outDoc.blockCount() - 1;
					insertPayload(cursor, !block.m_html.isEmpty() ? block.m_html : block.m_text);
					// A payload that opens a block of its own - a list item above all - cannot merge
					// into the paragraph appended for it, and the empty one left in front prints as a
					// blank line between the bullets.
					removeEmptyLeadIn(outDoc, appendedBlockNumber);
				} break;

				case SemanticBlockType::Table: {
					if(!block.m_caption.trimmed().isEmpty()) {
						appendBlock(cursor, blockFormat);
						cursor.insertText(block.m_caption.trimmed());
						blockFormat = QTextBlockFormat();
					}
					appendBlock(cursor, blockFormat);
					const int leadBlockNumber = outDoc.blockCount() - 1;
					tableBlock = insertTable(cursor, block.m_table, ctx, patch);
					markEmptyTableGap(cursor, outDoc.findBlockByNumber(leadBlockNumber));
					markEmptyTableGap(cursor, outDoc.lastBlock());
				} break;

				case SemanticBlockType::Chart:
				case SemanticBlockType::Figure: {
					// a figure narrower than the column is centred in the printed report
					blockFormat.setAlignment(Qt::AlignHCenter);
					appendBlock(cursor, blockFormat);
					bool inserted = false;
					if(!insertImage(outDoc, cursor, block, ctx, imageIndex + 1, errorMessage, inserted))
						return false;
					if(inserted) {
						++imageIndex;
						registerVectorForm(block, imageIndex);
					}
				} break;

				case SemanticBlockType::PageBreak:
					blockFormat.setPageBreakPolicy(QTextFormat::PageBreak_AlwaysBefore);
					appendBlock(cursor, blockFormat);
					break;

				case SemanticBlockType::Unsupported:
				default:
					IBK::IBK_Message(IBK::FormatString("Report item '%1' has no ODT representation and was skipped.")
									 .arg(block.m_subType.toStdString()),
									 IBK::MSG_WARNING, FUNC_ID, IBK::VL_INFO);
					break;
			}
			applyItemSpacing(outDoc, firstBlockNumber, topOdf, bottomOdf);
			firstFrameWritten = true;
		}
		openTable = tableBlock;
	}

	materializeCharacterFormats(outDoc, ctx.m_baseFont, document.m_pageLayout.m_resolutionDPI, !m_fontFamily.isEmpty());
	markHeadingBlocks(outDoc, ctx.m_baseFont);
	if(hasBareCoverPage(document))
		assignCoverMasterPage(outDoc);

	QTextDocumentWriter writer(filePath, "ODF");
	if(!writer.write(&outDoc)) {
		if(errorMessage != nullptr)
			*errorMessage = QObject::tr("Cannot write file '%1'.").arg(filePath);
		return false;
	}

	patch.m_parts.push_back(OdtPackagePart{QStringLiteral("styles.xml"), QStringLiteral("text/xml"),
										  buildStylesXml(document)});
	if(!document.m_header.m_logoPng.isEmpty() && document.m_header.m_logoHeightMM > 0) {
		patch.m_parts.push_back(OdtPackagePart{QString::fromLatin1(HEADER_LOGO_PATH),
											   QStringLiteral("image/png"), document.m_header.m_logoPng});
	}
	patch.m_headingLevels = collectHeadingLevels(outDoc);
	patch.m_paragraphFontSizes = collectParagraphFontSizes(outDoc);
	patch.m_masterPages = collectMasterPages(outDoc);
	patch.m_insertedAfterParagraph = collectInsertedAfterParagraph(outDoc);
	return patchPackage(filePath, patch, errorMessage);
}

} // namespace QtExt
