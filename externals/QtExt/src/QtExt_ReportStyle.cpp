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

#include "QtExt_ReportStyle.h"

#include "QtExt_TextProperties.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <string>

#include <QDebug>
#include <QFontMetricsF>
#include <QPaintDevice>
#include <QPainter>
#include <QTextDocument>

#include "QtExt_Table.h"
#include "QtExt_TableCell.h"

namespace QtExt {



ReportPalette & ReportStyle::palette() {
	static ReportPalette reportPalette;
	return reportPalette;
}


double ReportStyle::luminance(const QColor & color) {
	// sRGB is gamma encoded, so the channels are linearized before they are weighted
	double channels[3] = { color.redF(), color.greenF(), color.blueF() };
	for (int i=0; i<3; ++i) {
		channels[i] = channels[i] <= 0.03928 ? channels[i]/12.92
											 : std::pow((channels[i] + 0.055)/1.055, 2.4);
	}
	return 0.2126*channels[0] + 0.7152*channels[1] + 0.0722*channels[2];
}


double ReportStyle::contrastRatio(const QColor & a, const QColor & b) {
	const double lighter = std::max(luminance(a), luminance(b));
	const double darker = std::min(luminance(a), luminance(b));
	return (lighter + 0.05)/(darker + 0.05);
}


QColor ReportStyle::readableOn(const QColor & color, const QColor & background, double minRatio) {
	if (contrastRatio(color, background) >= minRatio)
		return color;

	// Away from the background and not toward a fixed white: a light colour on a light ground has to get
	// darker, and washing it toward white would only make the pairing worse.
	const QColor target = luminance(background) < 0.5 ? QColor(Qt::white) : QColor(Qt::black);
	const int STEPS = 20;
	QColor washed = color;
	for (int i=1; i<=STEPS; ++i) {
		const double f = (double)i/STEPS;
		washed = QColor((int)(color.red()   + f*(target.red()   - color.red())),
						(int)(color.green() + f*(target.green() - color.green())),
						(int)(color.blue()  + f*(target.blue()  - color.blue())));
		if (contrastRatio(washed, background) >= minRatio)
			break;
	}
	return washed;
}


void ReportStyle::setPalette(const ReportPalette & palette) {
	ReportPalette & stored = ReportStyle::palette();
	stored = palette;
	if (!palette.m_correctForPage)
		return;
	// The two configured colours are corrected once, here, and not where they are painted: a heading, the
	// header rule, the footer rule and a table header cell all meet the white page, and none of them should
	// have to know that. The tints are not touched - they are the ground and not the figure, see
	// VICUS::reportTableTintFor() for the floor that keeps them visible.
	stored.m_primary	= readableOn(palette.m_primary, QColor(Qt::white), MIN_PAGE_CONTRAST);
	stored.m_accent		= readableOn(palette.m_accent, QColor(Qt::white), MIN_PAGE_CONTRAST);
}


void ReportStyle::applyHeadingColors(QTextDocument & textDocument) {
	textDocument.setDefaultStyleSheet(QString("h1, h2, h3, h4 { color: %1; }")
									  .arg(palette().m_primary.name()));
}


QString ReportStyle::pageHeaderText(const QString & title) {
	return QString("<span style=\"color:%1;\"><b>%2</b></span>").arg(palette().m_primary.name(), title);
}


/*! Loads a logo of the resource bundle once and keeps it until the process ends.

	ReportFrameItemImage only points at the pixmap it draws, so it must outlive every report ever built - and
	a QPixmap released after the QGuiApplication is gone takes its platform resources down with it. One pixmap
	deliberately never freed is the cheaper of the two.
*/
static const QPixmap & cachedLogo(const char * resource) {
	static std::map<std::string, const QPixmap *> logos;
	const QPixmap * & logo = logos[resource];
	if (logo == nullptr)
		logo = new QPixmap(resource);
	return *logo;
}


const QPixmap & ReportStyle::vendorLogo() {
	return cachedLogo(":/gfx/report/logo-vicus.png");
}


const QPixmap & ReportStyle::vendorLogoOnBand() {
	return cachedLogo(":/gfx/report/logo-vicus-white.png");
}


/*! Shades every second data row, the header row is left untouched. */
static void applyAlternatingRowColors(Table & table, const QColor & color) {
	for (unsigned int row = 1; row < table.rowCount(); ++row) {
		for (unsigned int col = 0; col < table.colCount(); ++col) {
			if (row % 2 == 1)
				table.cell(col, row).setBackgroundColor(color);
		}
	}
}


void ReportStyle::tableInit(Table & table, unsigned int rows, unsigned int cols,
							double outerFrameWidth, double innerFrameWidth, const QColor & backgroundColor,
							unsigned int headerRows)
{
	table.setColumnsRows(cols, rows, headerRows);
	table.setOuterFrameWidth(outerFrameWidth);
	table.setInnerFrameWidth(innerFrameWidth);
	table.setMargin(0);
	table.setBackgroundColor(backgroundColor, true);

	// Without this the lines of a long table run together and the header does not lift off the body.
	for (unsigned int row = 0; row < rows; ++row)
		table.setRowMargins(row, TABLE_ROW_PADDING, TABLE_ROW_PADDING);
}


void ReportStyle::tableInit(Table & table,
							double outerFrameWidth, double innerFrameWidth,
							const QStringList & horizontalHeader, const QStringList & verticalHeader,
							const std::vector<QStringList> & data,
							const QColor & color, unsigned int headerRows)
{
	Q_ASSERT(!data.empty());
	unsigned int rows = static_cast<unsigned int>(data.size());
	unsigned int cols = static_cast<unsigned int>(data.front().size());
	const bool hasHorizontalHeader = !horizontalHeader.empty();
	const bool hasVerticalHeader = !verticalHeader.empty();

	if (hasHorizontalHeader) {
		Q_ASSERT(horizontalHeader.size() == static_cast<int>(cols));
		++rows;
	}
	if (hasVerticalHeader) {
		Q_ASSERT(verticalHeader.size() == static_cast<int>(rows));
		++cols;
	}

	tableInit(table, rows, cols, outerFrameWidth, innerFrameWidth, color, headerRows);

	// header row, see headerCellText() for why the colour is written into the cell
	if (hasHorizontalHeader) {
		for (int col = 0; col < horizontalHeader.size(); ++col) {
			unsigned int tableCol = hasVerticalHeader ? static_cast<unsigned int>(col) + 1
													  : static_cast<unsigned int>(col);
			table.setCellText(tableCol, 0, headerCellText(horizontalHeader.at(col)));
			table.cell(tableCol, 0).setAlignment(Qt::AlignCenter);
		}
	}

	// header column
	if (hasVerticalHeader) {
		for (int row = 0; row < verticalHeader.size(); ++row) {
			unsigned int tableRow = hasHorizontalHeader ? static_cast<unsigned int>(row) + 1
													   : static_cast<unsigned int>(row);
			table.setCellText(0, tableRow, "<b>" + verticalHeader.at(row) + "</b>");
			table.cell(0, tableRow).setBackgroundColor(color);
		}
	}

	// Data cells. Bounded by the COLUMN COUNT, not by the length of each row: the table was sized from the
	// first row, so a longer row further down would address a column the table does not have.
	for (unsigned int row = 0; row < data.size(); ++row) {
		if (data[row].size() != (int)(hasVerticalHeader ? cols - 1 : cols))
			qWarning("QtExt::ReportStyle::tableInit: row %u has %d cells, the table has %u columns",
					 row, (int)data[row].size(), cols);
		const int cellCount = std::min((int)data[row].size(), (int)(hasVerticalHeader ? cols - 1 : cols));
		for (int col = 0; col < cellCount; ++col) {
			unsigned int tableCol = hasVerticalHeader ? static_cast<unsigned int>(col) + 1
													  : static_cast<unsigned int>(col);
			unsigned int tableRow = hasHorizontalHeader ? row + 1 : row;

			table.setCellText(tableCol, tableRow, data[row].at(col));
			table.cell(tableCol, tableRow).setAlignment(Qt::AlignLeft);
		}
	}

	applyAlternatingRowColors(table, palette().m_tableRow);
	removeRules(table);
	applyRules(table, hasHorizontalHeader ? 1 : 0);
}


void ReportStyle::tableStyle(Table & table, int styleNumber) {
	switch (styleNumber) {

		case 0 :
			// Plain: no rules, no background at all.
			for (unsigned int col = 0; col < table.colCount(); ++col) {
				for (unsigned int row = 0; row < table.rowCount(); ++row)
					table.cell(col, row).setBackgroundColor(Qt::white);
			}
			removeRules(table);
		break;

		case 1 :
			// Shaded header row, centered; alternating row colors below.
			for (unsigned int col = 0; col < table.colCount(); ++col) {
				table.cell(col, 0).setBackgroundColor(palette().m_tableHeader);
				table.cell(col, 0).setAlignment(Qt::AlignCenter);
			}
			applyAlternatingRowColors(table, palette().m_tableRow);
			removeRules(table);
			applyRules(table, 1);
		break;

		case 2 :
			// Same as style 1, but with a two-line header.
			for (unsigned int row = 0; row < 2; ++row) {
				for (unsigned int col = 0; col < table.colCount(); ++col) {
					table.cell(col, row).setBackgroundColor(palette().m_tableHeader);
					table.cell(col, row).setAlignment(Qt::AlignCenter);
				}
			}
			applyAlternatingRowColors(table, palette().m_tableRow);
			removeRules(table);
			applyRules(table, 2);
		break;

		case 3 :
			// Shaded header row, centered; column 1 left aligned in all data rows.
			for (unsigned int col = 0; col < table.colCount(); ++col) {
				table.cell(col, 0).setBackgroundColor(palette().m_tableHeader);
				table.cell(col, 0).setAlignment(Qt::AlignCenter);
			}
			for (unsigned int row = 1; row < table.rowCount(); ++row) {
				for (unsigned int col = 0; col < table.colCount(); ++col) {
					if (row % 2 == 0)
						table.cell(col, row).setBackgroundColor(palette().m_tableRow);
				}
				table.cell(1, row).setAlignment(Qt::AlignLeft);
			}
			removeRules(table);
			applyRules(table, 1);
		break;

		case 4 :
			// Like style 3, but data cells are centered except for column 1.
			for (unsigned int col = 0; col < table.colCount(); ++col) {
				table.cell(col, 0).setBackgroundColor(palette().m_tableHeader);
				table.cell(col, 0).setAlignment(Qt::AlignCenter);
			}
			for (unsigned int row = 1; row < table.rowCount(); ++row) {
				for (unsigned int col = 0; col < table.colCount(); ++col) {
					if (row % 2 == 0)
						table.cell(col, row).setBackgroundColor(palette().m_tableRow);
					table.cell(col, row).setAlignment(Qt::AlignCenter);
				}
				table.cell(1, row).setAlignment(Qt::AlignLeft);
			}
			removeRules(table);
			applyRules(table, 1);
		break;

		case 5 :
			// Like style 4, but the first column carries the row label and is left aligned.
			for (unsigned int col = 0; col < table.colCount(); ++col) {
				table.cell(col, 0).setBackgroundColor(palette().m_tableHeader);
				table.cell(col, 0).setAlignment(Qt::AlignCenter);
			}
			for (unsigned int row = 1; row < table.rowCount(); ++row) {
				for (unsigned int col = 0; col < table.colCount(); ++col) {
					if (row % 2 == 0)
						table.cell(col, row).setBackgroundColor(palette().m_tableRow);
					table.cell(col, row).setAlignment(Qt::AlignCenter);
				}
				table.cell(0, row).setAlignment(Qt::AlignLeft);
			}
			applyAlternatingRowColors(table, palette().m_tableRow);
			removeRules(table);
			applyRules(table, 1);
		break;

		default :
			qWarning() << "Unknown table style number:" << styleNumber;
		break;
	}
}


void ReportStyle::removeRules(Table & table) {
	// The outer frame is drawn as a rectangle around the whole table, the cell borders draw everything
	// inside it - a table without lines has to switch off both. The cells are walked one by one:
	// setInnerFrameWidth() only does that when the stored width changes, and it may be zero already while
	// the cells still carry the border they were created with.
	table.setOuterFrameWidth(0);
	table.setInnerFrameWidth(0);
	for (unsigned int row = 0; row < table.rowCount(); ++row) {
		for (unsigned int col = 0; col < table.colCount(); ++col)
			table.cell(col, row).setBorderWidth(TableCell::WholeFrame, 0);
	}
}


void ReportStyle::applyRules(Table & table, unsigned int headerRows) {
	const QColor hairline(0xD3,0xDA,0xDF);
	const unsigned int rows = table.rowCount();
	for (unsigned int row = 0; row + 1 < rows; ++row) {
		const bool headerRule = headerRows > 0 && row == headerRows - 1;
		for (unsigned int col = 0; col < table.colCount(); ++col) {
			TableCell & cell = table.cell(col, row);
			cell.setBorderWidth(TableCell::BottomBorder, headerRule ? TABLE_HEADER_RULE : TABLE_ROW_RULE);
			cell.setBorderColor(headerRule ? palette().m_primary : hairline);
		}
	}
}


void ReportStyle::styleTotalRow(Table & table) {
	Q_ASSERT(table.rowCount() > 0);
	const unsigned int totalRow = table.rowCount() - 1;
	for (unsigned int col = 0; col < table.colCount(); ++col) {
		table.cell(col, totalRow).setBackgroundColor(palette().m_tableHeader);
		table.cell(col, totalRow).setBorderWidth(TableCell::TopBorder, TABLE_HEADER_RULE);
		table.cell(col, totalRow).setBorderColor(palette().m_primary);
	}
}


void ReportStyle::styleGroupRow(Table & table, unsigned int row) {
	Q_ASSERT(row < table.rowCount());
	for (unsigned int col = 0; col < table.colCount(); ++col)
		table.cell(col, row).setBackgroundColor(palette().m_tableHeader);
}


QString ReportStyle::headerCellText(const QString & text) {
	return QString("<span style=\"color:%1;\"><b>%2</b></span>").arg(palette().m_primary.name(), text);
}


QString ReportStyle::header(const QString & caption) {
	QString text = caption;
	return text.replace('\n', "<br>");
}


QString ReportStyle::headerWithUnit(const QString & caption, const QString & unit) {
	return header(caption) + "<br><span style=\"font-weight:normal;\">" + unit + "</span>";
}


QString ReportStyle::noValue() {
	return QString("-");
}


QString ReportStyle::escapeHtml(const QString & text) {
	return text.toHtmlEscaped();
}


QString ReportStyle::colorSwatch(const QColor & color) {
	// &#9632; is a filled square; it takes its size from the cell font, so it scales with the report
	return QString("<span style=\"color:%1;\">&#9632;</span>&nbsp;").arg(color.name());
}


QString ReportStyle::colorSwatchCell(const QColor & color, const QString & name) {
	return colorSwatch(color) + escapeHtml(name);
}


ReportStyle::BlockSpacing ReportStyle::spacing(BlockRole role, const TextProperties & textProperties,
											   const QTextDocument & textDocument, QPaintDevice * paintDevice)
{
	const double gap = blockGap(textDocument, paintDevice);

	switch (role) {
		// a chapter opens its page, so the space above it would only be dropped again
		case BR_ChapterTitle	: return { 0, CHAPTER_SPACE_BELOW*textProperties.H1().ascent };
		case BR_SectionTitle	: return { HEADING_SPACE_ABOVE*textProperties.H2().ascent,
										   HEADING_SPACE_BELOW*textProperties.H2().ascent };
		case BR_SubSectionTitle	: return { HEADING_SPACE_ABOVE*textProperties.H3().ascent,
										   HEADING_SPACE_BELOW*textProperties.H3().ascent };
		case BR_MinorTitle		: return { HEADING_SPACE_ABOVE*textProperties.H4().ascent,
										   HEADING_SPACE_BELOW*textProperties.H4().ascent };
		case BR_Text			:
		case BR_Table			:
		case BR_Figure			:
		case BR_Note			: return { 0, gap };
		// the legend is read with the figure below it, not as a block of its own
		case BR_Legend			: return { 0, BOUND_GAP_FACTOR*gap };
		case NUM_BR				: break;
	}
	return BlockSpacing();
}


double ReportStyle::figureHeight(FigureShape shape, double width) {
	switch (shape) {
		case FS_Strip		: return 0.25*width;
		case FS_Band		: return 0.30*width;
		case FS_Standard	: return 0.35*width;
		case FS_Tall		: return 0.45*width;
		case FS_Column		: return 0.62*width;
		case FS_Portrait	: return 1.40*width;
		case NUM_FS			: break;
	}
	return 0.35*width;
}


int ReportStyle::chartLegendSpacing(const QFont & font) {
	return (int)(font.pointSize()*0.5);
}


double ReportStyle::blockGap(const QTextDocument & textDocument, QPaintDevice * paintDevice) {
	return QFontMetricsF(textDocument.defaultFont(), paintDevice).height();
}


namespace {

	/*! Uniform scale of \a t (rotation allowed), 1 for a shear or non-uniform scale. */
	double uniformScale(const QTransform & t) {
		const double sx = std::hypot(t.m11(), t.m12());
		const double sy = std::hypot(t.m21(), t.m22());
		if (!t.isAffine() || sx <= 0 || std::abs(sx - sy) > 1e-6*sx)
			return 1;
		return sx;
	}

	/*! \a font enlarged by \a factor. */
	QFont enlargedFont(const QFont & font, double factor) {
		QFont f(font);
		if (font.pointSizeF() > 0)
			f.setPointSizeF(font.pointSizeF()*factor);
		else
			f.setPixelSize(std::max(1, (int)std::lround(font.pixelSize()*factor)));
		if (font.letterSpacingType() == QFont::AbsoluteSpacing)
			f.setLetterSpacing(QFont::AbsoluteSpacing, font.letterSpacing()*factor);
		f.setWordSpacing(font.wordSpacing()*factor);
		return f;
	}

	/*! Fonts are enlarged only in painters that scale up noticeably. */
	const double MIN_TEXT_SCALE = 1.5;

} // namespace


void ReportStyle::drawText(QPainter & painter, const QPointF & pos, const QString & text) {
	const double k = uniformScale(painter.worldTransform());
	if (k < MIN_TEXT_SCALE) {
		painter.drawText(pos, text);
		return;
	}
	painter.save();
	painter.setFont(enlargedFont(painter.font(), k));
	painter.scale(1/k, 1/k);
	painter.drawText(pos*k, text);
	painter.restore();
}


void ReportStyle::drawText(QPainter & painter, const QRectF & rect, int flags, const QString & text, QRectF * used) {
	const double k = uniformScale(painter.worldTransform());
	if (k < MIN_TEXT_SCALE) {
		painter.drawText(rect, flags, text, used);
		return;
	}
	painter.save();
	painter.setFont(enlargedFont(painter.font(), k));
	painter.scale(1/k, 1/k);
	QRectF usedDevice;
	painter.drawText(QRectF(rect.topLeft()*k, rect.size()*k), flags, text, &usedDevice);
	painter.restore();
	if (used != nullptr)
		*used = QRectF(usedDevice.topLeft()/k, usedDevice.size()/k);
}

} // namespace QtExt
