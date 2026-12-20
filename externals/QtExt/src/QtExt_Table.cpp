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

#include <numeric>
#include <algorithm>

#include <QTextBlock>
#include <QTextDocument>
#include <QTextLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPointF>
#include <QRectF>
#include <QPainter>
#include <QDebug>
#include <QWidget>
#include <QApplication>
//#include <QDesktopWidget>
#include <QAbstractTextDocumentLayout>
#include <QPalette>
#include <QSize>
#include <QScreen>

#include "QtExt_Table.h"

namespace QtExt {

namespace {

QString formatTypeToString(CellSizeFormater::FormatType format) {
	switch(format) {
		case CellSizeFormater::TableWidth:		return QStringLiteral("TableWidth");
		case CellSizeFormater::AutoMinimum:	return QStringLiteral("AutoMinimum");
		case CellSizeFormater::Fixed:			return QStringLiteral("Fixed");
		case CellSizeFormater::Unknown:			return QStringLiteral("Unknown");
	}
	return QStringLiteral("Unknown");
}

CellSizeFormater::FormatType formatTypeFromString(const QString & format) {
	if(format == QStringLiteral("TableWidth"))		return CellSizeFormater::TableWidth;
	if(format == QStringLiteral("AutoMinimum"))	return CellSizeFormater::AutoMinimum;
	if(format == QStringLiteral("Fixed"))			return CellSizeFormater::Fixed;
	return CellSizeFormater::Unknown;
}

QJsonObject toJson(const TableExportSizeFormat & format) {
	QJsonObject json;
	json.insert(QStringLiteral("size"), format.m_size);
	json.insert(QStringLiteral("fixedSize"), format.m_fixedSize);
	json.insert(QStringLiteral("format"), formatTypeToString(format.m_format));
	return json;
}

bool fromJson(const QJsonObject & json, TableExportSizeFormat & format) {
	if(!json.contains(QStringLiteral("format")))
		return false;
	format.m_size = json.value(QStringLiteral("size")).toDouble(0);
	format.m_fixedSize = json.value(QStringLiteral("fixedSize")).toDouble(0);
	format.m_format = formatTypeFromString(json.value(QStringLiteral("format")).toString());
	return true;
}

QJsonObject toJson(const TableExportCell & cell) {
	QJsonObject json;
	json.insert(QStringLiteral("text"), cell.m_text);
	json.insert(QStringLiteral("alignment"), static_cast<int>(cell.m_alignment));
	json.insert(QStringLiteral("backgroundColor"), cell.m_backgroundColor.name(QColor::HexArgb));
	json.insert(QStringLiteral("verticalText"), cell.m_verticalText);
	json.insert(QStringLiteral("leftMargin"), cell.m_leftMargin);
	json.insert(QStringLiteral("rightMargin"), cell.m_rightMargin);
	json.insert(QStringLiteral("topMargin"), cell.m_topMargin);
	json.insert(QStringLiteral("bottomMargin"), cell.m_bottomMargin);
	json.insert(QStringLiteral("verticalOffset"), cell.m_verticalOffset);
	json.insert(QStringLiteral("leftBorderWidth"), cell.m_leftBorderWidth);
	json.insert(QStringLiteral("rightBorderWidth"), cell.m_rightBorderWidth);
	json.insert(QStringLiteral("topBorderWidth"), cell.m_topBorderWidth);
	json.insert(QStringLiteral("bottomBorderWidth"), cell.m_bottomBorderWidth);
	json.insert(QStringLiteral("covered"), cell.m_covered);
	json.insert(QStringLiteral("isMergeOrigin"), cell.m_isMergeOrigin);
	json.insert(QStringLiteral("rowSpan"), static_cast<int>(cell.m_rowSpan));
	json.insert(QStringLiteral("colSpan"), static_cast<int>(cell.m_colSpan));
	return json;
}

bool fromJson(const QJsonObject & json, TableExportCell & cell) {
	cell.m_text = json.value(QStringLiteral("text")).toString();
	cell.m_alignment = static_cast<Qt::Alignment>(json.value(QStringLiteral("alignment")).toInt(Qt::AlignLeft));
	cell.m_backgroundColor = QColor(json.value(QStringLiteral("backgroundColor")).toString(QStringLiteral("#00000000")));
	cell.m_verticalText = json.value(QStringLiteral("verticalText")).toBool(false);
	cell.m_leftMargin = json.value(QStringLiteral("leftMargin")).toDouble(0);
	cell.m_rightMargin = json.value(QStringLiteral("rightMargin")).toDouble(0);
	cell.m_topMargin = json.value(QStringLiteral("topMargin")).toDouble(0);
	cell.m_bottomMargin = json.value(QStringLiteral("bottomMargin")).toDouble(0);
	cell.m_verticalOffset = json.value(QStringLiteral("verticalOffset")).toDouble(0);
	cell.m_leftBorderWidth = json.value(QStringLiteral("leftBorderWidth")).toDouble(0);
	cell.m_rightBorderWidth = json.value(QStringLiteral("rightBorderWidth")).toDouble(0);
	cell.m_topBorderWidth = json.value(QStringLiteral("topBorderWidth")).toDouble(0);
	cell.m_bottomBorderWidth = json.value(QStringLiteral("bottomBorderWidth")).toDouble(0);
	cell.m_covered = json.value(QStringLiteral("covered")).toBool(false);
	cell.m_isMergeOrigin = json.value(QStringLiteral("isMergeOrigin")).toBool(false);
	cell.m_rowSpan = static_cast<unsigned int>(std::max(1, json.value(QStringLiteral("rowSpan")).toInt(1)));
	cell.m_colSpan = static_cast<unsigned int>(std::max(1, json.value(QStringLiteral("colSpan")).toInt(1)));
	return true;
}

} // namespace

Table::Table(QTextDocument* textDocument, bool adaptive, QSize size, QObject *parent) :
	QObject(parent),
	m_textDocument(textDocument),
	m_textDocumentOwner(false),
	m_cols(0),
	m_rows(0),
	m_headerRows(0),
	m_spacing(2),
	m_margin(2),
	m_outerFrameWidth(0.0),
	m_innerFrameWidth(1.0),
	m_background(Qt::transparent),
	m_size(size),
	m_scale(1.0),
	m_adjusted(false),
	m_adaptive(adaptive)
{
	if( m_textDocument == nullptr) {
		m_textDocument = new QTextDocument;
		m_textDocumentOwner = true;
	}
}

Table::~Table() {
	if(m_textDocumentOwner)
		delete m_textDocument;
}

void Table::set(const TablePrepare& prep) {
	clear();
	setColumnsRows(prep.m_cols, prep.m_rows, prep.m_headerCount);
	setOuterFrameWidth(prep.m_outerFrameWidth);
	setInnerFrameWidth(prep.m_innerFrameWidth);
	setMargin(prep.m_margin);
	setTableSize(QSize(prep.m_width, -1));
	setBackgroundColor(Qt::white, true);
	if(prep.m_headerCount > 0) {
		for( unsigned int i=0; i<colCount(); ++i) {
			cell(i,prep.m_headerCount-1).setBorderWidth(QtExt::TableCell::BottomBorder, prep.m_outerFrameWidth);
		}
	}
}

void Table::set(unsigned int rows, unsigned int cols, double width, double outerFrameWidth, double innerFrameWidth,
				QColor backGroundColor) {
	TablePrepare prep;
	prep.m_backGround = backGroundColor;
	prep.m_cols = cols;
	prep.m_rows = rows;
	prep.m_outerFrameWidth = outerFrameWidth;
	prep.m_innerFrameWidth = innerFrameWidth;
	prep.m_width = width;
	set(prep);
}


void Table::init( double outerFrameWidth, double innerFrameWidth, double width,
			   const QStringList &horiHeader, const QStringList & vertiHeader,
			   const std::vector<QStringList> &data,
			   const QColor &color) {
	// size checks


	Q_ASSERT(!data.empty());
	unsigned int rows = (unsigned int)data.size();
	unsigned int cols = (unsigned int)data[0].size();
	bool hasHoriHeader = !horiHeader.empty();
	bool hasVertiHeader = !vertiHeader.empty();
	if(hasHoriHeader) {
		Q_ASSERT(horiHeader.size() == (int)cols);
		++rows;
	}

	if(hasVertiHeader){
		Q_ASSERT(vertiHeader.size() == (int)rows);
		++cols;
	}

	// init
	set(rows, cols, width, outerFrameWidth, innerFrameWidth, Qt::white);


	// some variables
	QString boldStart = "<b>";
	QString boldEnd = "</b>";


	// set data and format cells
	// set header data
	const unsigned int colAdd = hasVertiHeader ? 1:0;
	const unsigned int rowAdd = hasHoriHeader  ? 1:0;
	if(hasHoriHeader){
		for(unsigned int col = colAdd; col<cols; ++col){
			setCellText(col, 0,boldStart + horiHeader[(int)col - colAdd] + boldEnd);
			cell(col,0).setAlignment(Qt::AlignCenter);
		}
	}


	if(hasVertiHeader){
		for(unsigned int row = rowAdd; row<rows; ++row){
			setCellText(0, row,boldStart + vertiHeader[(int)row - rowAdd] + boldEnd);
			if(row %2 == 1)
				cell(0,row).setBackgroundColor(color);
		}
	}


	// set values
	for(int col=0; col<data[0].size(); ++col){
		for(unsigned int row=0; row<data.size(); ++row){
			unsigned int c = col + colAdd;
			unsigned int r = row + rowAdd;

			setCellText(c, r, data[row][col]);
			if(r %2 == 1)
				cell(c,r).setBackgroundColor(color);
			cell(c,r).setAlignment(Qt::AlignLeft);
		}
	}
}

void Table::clear() {
	m_cells.clear();
	m_HLines.clear();
	m_VLines.clear();
	m_columnWidths.clear();
	m_rowHeights.clear();
	m_adjusted = false;
	m_cols = 0;
	m_rows = 0;
	m_headerRows = 0;
	m_scale = 1.0;
	m_spacing = 2;
	m_margin = 2;
	m_outerFrameWidth = 0.0;
	m_innerFrameWidth = 1.0;
	m_background = QColor(Qt::transparent);
	m_textDocument->clear();
	m_size = QSize();
	m_mergedCells.clear();
}

void Table::setTableSize(QSize size) {
	// same size - no adjustment necessary
	if( m_size == size)
		return;

	m_size = size;
	m_adjusted = false;
	emit changed();
}

void Table::setColumnsRows(unsigned int cols, unsigned int rows, unsigned int headerRows) {
	// set here because has no influence on sizing
	m_headerRows = headerRows;

	// no change - no adjustment necessary
	if( m_cols == cols && m_rows == rows)
		return;

	m_cols = cols;
	m_rows = rows;

	std::vector<std::vector<TableCell> >(cols, std::vector<TableCell>(rows, TableCell(m_innerFrameWidth))).swap(m_cells);
	m_HLines = QVector<QVector<LineProperties> >(cols , QVector<LineProperties>(rows + 1));
	m_VLines = QVector<QVector<LineProperties> >(cols + 1, QVector<LineProperties>(rows));
	m_columnWidths.resize(cols);
	m_rowHeights = QVector<CellSizeFormater>(rows, CellSizeFormater(CellSizeFormater::AutoMinimum));
	m_adjusted = false;
//	emit changed();
}

/*! True when (col,row) is outside the table; warns in that case.
	m_cells is a nested std::vector, so an out of range index does not throw - it writes past the
	allocation and corrupts the heap, and the damage surfaces much later somewhere unrelated. The
	Q_ASSERTs below catch this in a debug build only; a release build needs a real test.
*/
bool Table::warnIfOutOfRange(unsigned int col, unsigned int row, const char * function) const {
	if (col < m_cols && row < m_rows)
		return false;
	qWarning("QtExt::Table::%s: cell (%u,%u) is outside the table of %u columns and %u rows",
			 function, col, row, m_cols, m_rows);
	return true;
}


void Table::setCellText(unsigned int col, unsigned int row, const QString& text, Qt::Alignment alignment) {
	Q_ASSERT(col < m_cols);
	Q_ASSERT(row < m_rows);
	if (warnIfOutOfRange(col, row, "setCellText"))
		return;

	m_cells[col][row].setText(text);
	m_cells[col][row].setAlignment(alignment);
	m_adjusted = false;
	emit changed();
}

TableCell& Table::cell(unsigned int col, unsigned int row) {
	Q_ASSERT(col < m_cols);
	Q_ASSERT(row < m_rows);
	// the function returns a reference and cannot refuse; the caller writes into a cell that is never
	// drawn instead of past the allocation
	if (warnIfOutOfRange(col, row, "cell"))
		return m_outOfRangeCell;

	m_adjusted = false;
	return m_cells[col][row];
}

const TableCell& Table::cell(unsigned int col, unsigned int row) const {
	Q_ASSERT(col < m_cols);
	Q_ASSERT(row < m_rows);
	if (warnIfOutOfRange(col, row, "cell"))
		return m_outOfRangeCell;

	return m_cells[col][row];
}

void Table::setSpacing(qreal spacing) {
	if( m_spacing != spacing) {
		m_spacing = spacing;
		m_adjusted = false;
		emit changed();
	}
}

qreal Table::margin() const {
	return m_margin;
}

void Table::setMargin(qreal margin) {
	if( m_margin != margin) {
		m_margin = margin;
		m_adjusted = false;
		emit changed();
	}
}

qreal Table::spacing() const {
	return m_spacing;
}

void Table::setBackgroundColor(const QColor& col, bool allCells) {
	if( m_background != col) {
		m_background = col;
	}
	if( allCells ) {
		for( unsigned int r=0; r<m_rows; ++r){
			for( unsigned int c=0; c<m_cols; ++c) {
				m_cells[c][r].setBackgroundColor(col);
			}
		}
	}
}

QColor Table::backgroundColor() const {
	return m_background;
}

int Table::mergeIndex(unsigned int col, unsigned int row) const {
	Q_ASSERT(col < m_cols);
	Q_ASSERT(row < m_rows);

	for( int i=0, count = m_mergedCells.size(); i<count; ++i) {
		const MergedCells& mc = m_mergedCells[i];
		if( col >= mc.firstCol && col <= mc.lastCol && row >= mc.firstRow && row <= mc.lastRow)
			return i;
	}
	return -1;
}

bool Table::multiColMerge(unsigned int col, unsigned int row) const {
	Q_ASSERT(col < m_cols);
	Q_ASSERT(row < m_rows);

	int index = mergeIndex(col, row);
	if( index == -1)
		return false;

	// no check for index necessary because mergeIndex cannot create a wrong one
	const MergedCells& mc = m_mergedCells[index];
	return mc.lastCol > mc.firstCol;
}

bool Table::multiRowMerge(unsigned int col, unsigned int row) const {
	Q_ASSERT(col < m_cols);
	Q_ASSERT(row < m_rows);

	int index = mergeIndex(col, row);
	if( index == -1)
		return false;

	// no check for index necessary because mergeIndex cannot create a wrong one
	const MergedCells& mc = m_mergedCells[index];
	return mc.lastRow > mc.firstRow;
}

bool Table::mergeCells(unsigned int col, unsigned int row, unsigned int numCols, unsigned int numRows) {
	Q_ASSERT(numCols > 1 || numRows > 1);

	const unsigned int lastCol = col + numCols - 1;
	const unsigned int lastRow = row + numRows - 1;
	if( lastCol >= m_cols || lastRow >= m_rows)
		return false;

	for( unsigned int j=row; j<row + numRows; ++j){
		for( unsigned int i=col; i<col + numCols; ++i) {
			if( m_cells[i][j].merged())
				return false;
		}
	}
	for( unsigned int j=row; j<row + numRows; ++j){
		for( unsigned int i=col; i<col + numCols; ++i) {
			m_cells[i][j].setMerged(true);
		}
	}
	m_mergedCells.push_back(MergedCells(col, row, col + numCols - 1, row + numRows - 1));
	m_mergedCells.back().m_verticalText = m_cells[col][row].verticalText();
	m_adjusted = false;
	return true;
}

bool Table::cellSpan(unsigned int col, unsigned int row, unsigned int & rowSpan, unsigned int & colSpan,
					 bool & covered, bool & isMergeOrigin) const {
	if(col >= m_cols || row >= m_rows)
		return false;

	rowSpan = 1;
	colSpan = 1;
	covered = false;
	isMergeOrigin = false;

	const int index = mergeIndex(col, row);
	if(index == -1)
		return true;

	const MergedCells & mc = m_mergedCells[index];
	rowSpan = mc.lastRow - mc.firstRow + 1;
	colSpan = mc.lastCol - mc.firstCol + 1;
	isMergeOrigin = col == mc.firstCol && row == mc.firstRow;
	covered = !isMergeOrigin;
	return true;
}

TableExportModel Table::exportModel() const {
	TableExportModel model;
	model.m_rows = m_rows;
	model.m_cols = m_cols;
	model.m_headerRows = m_headerRows;
	model.m_size = m_size;
	model.m_spacing = m_spacing;
	model.m_margin = m_margin;
	model.m_outerFrameWidth = m_outerFrameWidth;
	model.m_innerFrameWidth = m_innerFrameWidth;
	model.m_background = m_background;
	model.m_defaultFont = m_textDocument->defaultFont();
	model.m_defaultStyleSheet = m_textDocument->defaultStyleSheet();
	model.m_columnFormats.resize(m_columnWidths.size());
	for(int i=0; i<m_columnWidths.size(); ++i) {
		model.m_columnFormats[i].m_size = m_columnWidths[i].m_size;
		model.m_columnFormats[i].m_fixedSize = m_columnWidths[i].m_fixedSize;
		model.m_columnFormats[i].m_format = m_columnWidths[i].m_format;
	}
	model.m_rowFormats.resize(m_rowHeights.size());
	for(int i=0; i<m_rowHeights.size(); ++i) {
		model.m_rowFormats[i].m_size = m_rowHeights[i].m_size;
		model.m_rowFormats[i].m_fixedSize = m_rowHeights[i].m_fixedSize;
		model.m_rowFormats[i].m_format = m_rowHeights[i].m_format;
	}
	model.m_cells.resize(m_rows, std::vector<TableExportCell>(m_cols));

	for(unsigned int r=0; r<m_rows; ++r) {
		for(unsigned int c=0; c<m_cols; ++c) {
			const TableCell & sourceCell = m_cells[c][r];
			TableExportCell & targetCell = model.m_cells[r][c];

			targetCell.m_text = sourceCell.text();
			targetCell.m_alignment = sourceCell.alignment();
			targetCell.m_backgroundColor = sourceCell.backgroundColor();
			targetCell.m_verticalText = sourceCell.verticalText();
			targetCell.m_leftMargin = sourceCell.leftMargin();
			targetCell.m_rightMargin = sourceCell.rightMargin();
			targetCell.m_topMargin = sourceCell.topMargin();
			targetCell.m_bottomMargin = sourceCell.bottomMargin();
			targetCell.m_verticalOffset = sourceCell.verticalOffset();
			targetCell.m_leftBorderWidth = sourceCell.borderWidth(TableCell::LeftBorder);
			targetCell.m_rightBorderWidth = sourceCell.borderWidth(TableCell::RightBorder);
			targetCell.m_topBorderWidth = sourceCell.borderWidth(TableCell::TopBorder);
			targetCell.m_bottomBorderWidth = sourceCell.borderWidth(TableCell::BottomBorder);

			unsigned int rowSpan = 1;
			unsigned int colSpan = 1;
			bool covered = false;
			bool isMergeOrigin = false;
			const bool validCell = cellSpan(c, r, rowSpan, colSpan, covered, isMergeOrigin);
			Q_ASSERT(validCell);
			Q_UNUSED(validCell);
			targetCell.m_rowSpan = rowSpan;
			targetCell.m_colSpan = colSpan;
			targetCell.m_covered = covered;
			targetCell.m_isMergeOrigin = isMergeOrigin;
		}
	}

	return model;
}

bool Table::setFromExportModel(const TableExportModel& model) {
	if(model.m_rows != model.m_cells.size())
		return false;
	for(size_t r=0; r<model.m_cells.size(); ++r) {
		if(model.m_cells[r].size() != model.m_cols)
			return false;
	}
	if(!model.m_columnFormats.empty() && model.m_columnFormats.size() != model.m_cols)
		return false;
	if(!model.m_rowFormats.empty() && model.m_rowFormats.size() != model.m_rows)
		return false;

	clear();
	setColumnsRows(model.m_cols, model.m_rows, model.m_headerRows);
	m_size = model.m_size;
	m_spacing = model.m_spacing;
	m_margin = model.m_margin;
	m_outerFrameWidth = model.m_outerFrameWidth;
	m_innerFrameWidth = model.m_innerFrameWidth;
	m_background = model.m_background;
	m_textDocument->setDefaultFont(model.m_defaultFont);
	m_textDocument->setDefaultStyleSheet(model.m_defaultStyleSheet);

	if(model.m_columnFormats.size() == m_cols) {
		for(unsigned int c=0; c<m_cols; ++c) {
			const TableExportSizeFormat & src = model.m_columnFormats[c];
			m_columnWidths[c].m_size = src.m_size;
			m_columnWidths[c].m_fixedSize = src.m_fixedSize;
			m_columnWidths[c].m_format = src.m_format;
		}
	}
	if(model.m_rowFormats.size() == m_rows) {
		for(unsigned int r=0; r<m_rows; ++r) {
			const TableExportSizeFormat & src = model.m_rowFormats[r];
			m_rowHeights[r].m_size = src.m_size;
			m_rowHeights[r].m_fixedSize = src.m_fixedSize;
			m_rowHeights[r].m_format = src.m_format;
		}
	}

	for(unsigned int r=0; r<m_rows; ++r) {
		for(unsigned int c=0; c<m_cols; ++c) {
			const TableExportCell & sourceCell = model.m_cells[r][c];
			TableCell & targetCell = m_cells[c][r];
			targetCell.setText(sourceCell.m_text);
			targetCell.setAlignment(sourceCell.m_alignment);
			targetCell.setBackgroundColor(sourceCell.m_backgroundColor);
			targetCell.setVerticalText(sourceCell.m_verticalText);
			targetCell.setLeftMargin(sourceCell.m_leftMargin);
			targetCell.setRightMargin(sourceCell.m_rightMargin);
			targetCell.setTopMargin(sourceCell.m_topMargin);
			targetCell.setBottomMargin(sourceCell.m_bottomMargin);
			targetCell.setVerticalOffset(sourceCell.m_verticalOffset);
			targetCell.setBorderWidth(TableCell::LeftBorder, sourceCell.m_leftBorderWidth);
			targetCell.setBorderWidth(TableCell::RightBorder, sourceCell.m_rightBorderWidth);
			targetCell.setBorderWidth(TableCell::TopBorder, sourceCell.m_topBorderWidth);
			targetCell.setBorderWidth(TableCell::BottomBorder, sourceCell.m_bottomBorderWidth);
			targetCell.setMerged(false);
		}
	}

	m_mergedCells.clear();
	for(unsigned int r=0; r<m_rows; ++r) {
		for(unsigned int c=0; c<m_cols; ++c) {
			const TableExportCell & sourceCell = model.m_cells[r][c];
			if(!sourceCell.m_isMergeOrigin)
				continue;
			if(sourceCell.m_rowSpan <= 1 && sourceCell.m_colSpan <= 1)
				continue;
			if(c + sourceCell.m_colSpan > m_cols || r + sourceCell.m_rowSpan > m_rows)
				return false;
			if(!mergeCells(c, r, sourceCell.m_colSpan, sourceCell.m_rowSpan))
				return false;
		}
	}

	m_adjusted = false;
	emit changed();
	return true;
}

QJsonObject Table::exportModelToJson(const TableExportModel& model) {
	QJsonObject root;
	root.insert(QStringLiteral("version"), 1);
	root.insert(QStringLiteral("rows"), static_cast<int>(model.m_rows));
	root.insert(QStringLiteral("cols"), static_cast<int>(model.m_cols));
	root.insert(QStringLiteral("headerRows"), static_cast<int>(model.m_headerRows));
	root.insert(QStringLiteral("sizeWidth"), model.m_size.width());
	root.insert(QStringLiteral("sizeHeight"), model.m_size.height());
	root.insert(QStringLiteral("spacing"), model.m_spacing);
	root.insert(QStringLiteral("margin"), model.m_margin);
	root.insert(QStringLiteral("outerFrameWidth"), model.m_outerFrameWidth);
	root.insert(QStringLiteral("innerFrameWidth"), model.m_innerFrameWidth);
	root.insert(QStringLiteral("background"), model.m_background.name(QColor::HexArgb));
	root.insert(QStringLiteral("defaultFont"), model.m_defaultFont.toString());
	root.insert(QStringLiteral("defaultStyleSheet"), model.m_defaultStyleSheet);

	QJsonArray columnFormats;
	for(const auto & format : model.m_columnFormats)
		columnFormats.append(toJson(format));
	root.insert(QStringLiteral("columnFormats"), columnFormats);

	QJsonArray rowFormats;
	for(const auto & format : model.m_rowFormats)
		rowFormats.append(toJson(format));
	root.insert(QStringLiteral("rowFormats"), rowFormats);

	QJsonArray rows;
	for(const auto & row : model.m_cells) {
		QJsonArray cols;
		for(const auto & cell : row)
			cols.append(toJson(cell));
		rows.append(cols);
	}
	root.insert(QStringLiteral("cells"), rows);
	return root;
}

bool Table::exportModelFromJson(const QJsonObject& json, TableExportModel& model) {
	const int rows = json.value(QStringLiteral("rows")).toInt(-1);
	const int cols = json.value(QStringLiteral("cols")).toInt(-1);
	if(rows < 0 || cols < 0)
		return false;

	TableExportModel parsed;
	parsed.m_rows = static_cast<unsigned int>(rows);
	parsed.m_cols = static_cast<unsigned int>(cols);
	parsed.m_headerRows = static_cast<unsigned int>(std::max(0, json.value(QStringLiteral("headerRows")).toInt(0)));
	parsed.m_size = QSize(json.value(QStringLiteral("sizeWidth")).toInt(0), json.value(QStringLiteral("sizeHeight")).toInt(0));
	parsed.m_spacing = json.value(QStringLiteral("spacing")).toDouble(0);
	parsed.m_margin = json.value(QStringLiteral("margin")).toDouble(0);
	parsed.m_outerFrameWidth = json.value(QStringLiteral("outerFrameWidth")).toDouble(0);
	parsed.m_innerFrameWidth = json.value(QStringLiteral("innerFrameWidth")).toDouble(0);
	parsed.m_background = QColor(json.value(QStringLiteral("background")).toString(QStringLiteral("#00000000")));
	parsed.m_defaultFont.fromString(json.value(QStringLiteral("defaultFont")).toString());
	parsed.m_defaultStyleSheet = json.value(QStringLiteral("defaultStyleSheet")).toString();

	const QJsonArray columnFormats = json.value(QStringLiteral("columnFormats")).toArray();
	parsed.m_columnFormats.reserve(columnFormats.size());
	for(int i=0; i<columnFormats.size(); ++i) {
		TableExportSizeFormat format;
		if(!fromJson(columnFormats[i].toObject(), format))
			return false;
		parsed.m_columnFormats.push_back(format);
	}

	const QJsonArray rowFormats = json.value(QStringLiteral("rowFormats")).toArray();
	parsed.m_rowFormats.reserve(rowFormats.size());
	for(int i=0; i<rowFormats.size(); ++i) {
		TableExportSizeFormat format;
		if(!fromJson(rowFormats[i].toObject(), format))
			return false;
		parsed.m_rowFormats.push_back(format);
	}

	const QJsonArray jsonRows = json.value(QStringLiteral("cells")).toArray();
	if(jsonRows.size() != rows)
		return false;
	parsed.m_cells.resize(parsed.m_rows, std::vector<TableExportCell>(parsed.m_cols));
	for(int r=0; r<jsonRows.size(); ++r) {
		const QJsonArray jsonCols = jsonRows[r].toArray();
		if(jsonCols.size() != cols)
			return false;
		for(int c=0; c<jsonCols.size(); ++c) {
			TableExportCell cell;
			if(!fromJson(jsonCols[c].toObject(), cell))
				return false;
			parsed.m_cells[r][c] = cell;
		}
	}

	model = parsed;
	return true;
}

QByteArray Table::exportModelToJsonBytes(const TableExportModel& model, bool compact) {
	const QJsonObject json = exportModelToJson(model);
	const QJsonDocument doc(json);
	return doc.toJson(compact ? QJsonDocument::Compact : QJsonDocument::Indented);
}

bool Table::exportModelFromJsonBytes(const QByteArray& data, TableExportModel& model) {
	QJsonParseError parseError;
	const QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);
	if(parseError.error != QJsonParseError::NoError || !doc.isObject())
		return false;
	return exportModelFromJson(doc.object(), model);
}

qreal Table::columnSize(unsigned int col) const {
	Q_ASSERT(col < m_cols);

	return m_columnWidths[col].m_size;
}

qreal Table::rowSize(unsigned int row) const {
	Q_ASSERT(row < m_rows);

	return m_rowHeights[row].m_size;
}

CellSizeFormater::FormatType Table::columnSizeFormat(unsigned int col) const {
	Q_ASSERT(col < m_cols);

	return m_columnWidths[col].m_format;
}

CellSizeFormater::FormatType Table::rowSizeFormat(unsigned int row) const {
	Q_ASSERT(row < m_rows);

	return m_rowHeights[row].m_format;
}

void Table::setColumnSizeFormat(unsigned int col, CellSizeFormater::FormatType format, qreal fixedSize) {
	Q_ASSERT(col < m_cols);
	// currently only these two types are supported
	if(format == CellSizeFormater::TableWidth || format == CellSizeFormater::Unknown)
		return;

	if( m_columnWidths[col].m_format != format || format == CellSizeFormater::Fixed) {
		m_columnWidths[col].m_format = format;
		m_adjusted = false;
		if( format == CellSizeFormater::Fixed)
			m_columnWidths[col].m_fixedSize = fixedSize;
		emit changed();
	}
}

void Table::setFixedColumnSizes(std::vector<qreal> sizes) {
	m_adjusted = false;
	qreal width = m_size.width();
//	unsigned int count = std::min((size_t)m_cols, sizes.size());
	for(size_t i=0; i<m_cols; ++i) {
		if(i<sizes.size()) {
			if(sizes[i] <= 0) {
				m_columnWidths[i].m_format = CellSizeFormater::AutoMinimum;
			}
			else {
				m_columnWidths[i].m_format = CellSizeFormater::Fixed;
				m_columnWidths[i].m_fixedSize = width * sizes[i] / 100.0;
			}
		}
		else {
			m_columnWidths[i].m_format = CellSizeFormater::AutoMinimum;
		}
	}
	emit changed();
}


void Table::setRowSizeFormat(unsigned int row, CellSizeFormater::FormatType format, qreal fixedSize) {
	Q_ASSERT(row < m_rows);
	// currently only these two types are supported
	if(format == CellSizeFormater::TableWidth || format == CellSizeFormater::Unknown)
		return;

	if( m_rowHeights[row].m_format != format || format == CellSizeFormater::Fixed) {
		m_rowHeights[row].m_format = format;
		m_adjusted = false;
		if( format == CellSizeFormater::Fixed)
			m_rowHeights[row].m_fixedSize = fixedSize;
		emit changed();
	}
}

void Table::setColumnMargins(unsigned int col, qreal leftMargin, qreal rightMargin) {
	Q_ASSERT( col < m_cols);

	for( unsigned int r=0; r<m_rows; ++r){
		if( leftMargin >= 0)
			m_cells[col][r].setLeftMargin(leftMargin);
		if( rightMargin >= 0)
			m_cells[col][r].setRightMargin(rightMargin);
	}
}

void Table::setRowMargins(unsigned int row, qreal topMargin, qreal bottomMargin) {
	Q_ASSERT( row < m_rows);

	for( unsigned int c=0; c<m_cols; ++c){
		if( topMargin >= 0)
			m_cells[c][row].setTopMargin(topMargin);
		if( bottomMargin >= 0)
			m_cells[c][row].setBottomMargin(bottomMargin);
	}
}

void Table::setOuterFrameWidth(qreal width) {
	Q_ASSERT(width >= 0);

	if( m_outerFrameWidth != width) {
		m_outerFrameWidth = width;
		m_adjusted = false;
		emit changed();
	}
}

void Table::setInnerFrameWidth(qreal width) {
	Q_ASSERT(width >= 0);

	if( m_innerFrameWidth != width) {
		m_innerFrameWidth = width;
		m_adjusted = false;
		for( unsigned int r=0; r<m_rows; ++r){
			for( unsigned int c=0; c<m_cols; ++c) {
				m_cells[c][r].setBorderWidth(TableCell::WholeFrame, width);
			}
		}
		emit changed();
	}
}

void Table::setColumnBorderWidth(unsigned int leftCol, unsigned int rowStart, unsigned int rowEnd, qreal lineWidth) {
	Q_ASSERT( rowStart < m_rows);
	Q_ASSERT( rowEnd < m_rows);
	Q_ASSERT( leftCol < m_cols);

	if(leftCol == m_cols-1)
		return;

	for(unsigned int ri=rowStart; ri<=rowEnd; ++ri) {
		m_cells[leftCol][ri].setBorderWidth(TableCell::RightBorder, lineWidth);
		m_cells[leftCol+1][ri].setBorderWidth(TableCell::LeftBorder, lineWidth);
	}
}


QFont Table::defaultFont() const {
	return m_textDocument->defaultFont();
}

void Table::setDefaultFont(const QFont& font) {
	m_textDocument->setDefaultFont(font);
	m_adjusted = false;
	emit changed();
}

void Table::setDefaultStyleSheet ( const QString & sheet ) {
	QString oldSheet = m_textDocument->defaultStyleSheet();
	if(oldSheet == sheet)
		return;

	m_textDocument->setDefaultStyleSheet(sheet);
	m_adjusted = false;
	emit changed();
}

void Table::repaint() {
	emit changed();
}

// private helper functions for adjust

qreal Table::cellWidthSpace(const TableCell& cell) const {
	return (2 * m_spacing + cell.leftMargin() + cell.rightMargin()) * m_scale;
}

qreal Table::cellHeightSpace(const TableCell& cell) const {
	return (2 * m_spacing + cell.topMargin() + cell.bottomMargin()) * m_scale;
}

void Table::setPaintProperties() {
	TextFrameInformations::m_pixelStep = std::max(m_rows / 20, 5u);
	for( unsigned int c=0; c<m_cols; ++c) {
		// set text properties from text document
		for( unsigned int r=0; r<m_rows; ++r) {
			m_cells[c][r].setPaintProperties(m_textDocument, m_adaptive);
		}
	}
}

void Table::calcMaxCellWidthsUnmerged(QVector<qreal>& maxCellWidthsUnmerged) {
	maxCellWidthsUnmerged.resize((int)m_cols);
	for( unsigned int c=0; c<m_cols; ++c) {
		// look for maximum sum of left and right margins in current column
		qreal maxMarginSum = 0;
		for( unsigned int r=0; r<m_rows; ++r) {
			const TableCell& cell = m_cells[c][r];
			if( !cell.merged()) {
				maxMarginSum = std::max(maxMarginSum, qreal(cell.leftMargin() + cell.rightMargin()));
			}
		}
		// get column width
		qreal tmw(0);
		// for fixed column width
		if( m_columnWidths[(int)c].m_format == CellSizeFormater::Fixed) {
			tmw = m_columnWidths[(int)c].m_fixedSize - (2 * m_spacing + maxMarginSum) * m_scale;;
		}
		// for automatic look for maximum cell width in the current column
		else {
			for( unsigned int r=0; r<m_rows; ++r) {
				TableCell& cell = m_cells[c][r];
				if( !cell.merged()) {
					QSizeF textSize = cell.textSize(-1, m_adaptive);
					tmw = std::max(tmw, textSize.width());
				}
			}
		}
		maxCellWidthsUnmerged[(int)c] = tmw + (2 * m_spacing + maxMarginSum) * m_scale;
	}
}

void Table::calcCellRectsMergedFromText(QVector<qreal>& maxCellWidthsUnmerged) {
	// Take text rectangles for merged cells and
	// adjust column widths in order to fit the text in merged cells
	for( int i=0, count = m_mergedCells.size(); i<count; ++i) {
		MergedCells& mc = m_mergedCells[i];
		qreal mw(0.0);
		// calc total width for all columns in range
		int notFixedCols = 0;
		for( unsigned int c=mc.firstCol; c<=mc.lastCol;++c) {
			mw += maxCellWidthsUnmerged[(int)c];
			if(m_columnWidths[c].m_format != CellSizeFormater::Fixed)
				++notFixedCols;
		}

		TableCell& leftTopCell = m_cells[mc.firstCol][mc.firstRow];
		TableCell& rightTopCell = m_cells[mc.lastCol][mc.firstRow];
		qreal widthMarginSum = leftTopCell.leftMargin() + rightTopCell.rightMargin();

		QSizeF textSize = leftTopCell.textSize(-1, m_adaptive);

		// fits the current text into the merged cell range?
		// calc difference between necessary space for text and current cell width
		qreal wdiff = mw - (2.0 * m_spacing + widthMarginSum) * m_scale - textSize.width();
		// make all columns in range bigger in order to create enough space
		if( wdiff < 0) {
			qreal additional = wdiff / notFixedCols * -1.0;
			mw = 0.0;
			for( unsigned int c=mc.firstCol; c<=mc.lastCol;++c) {
				if(m_columnWidths[c].m_format != CellSizeFormater::Fixed)
					maxCellWidthsUnmerged[(int)c] += additional;
				mw += maxCellWidthsUnmerged[(int)c];
			}
		}
		// save width of merge area (rect not valid)
		mc.m_cellRect = QRectF(0,0,mw,textSize.height());
	}
}

void Table::calcColumnWidthsExpanding(qreal availableTotalWidth, qreal currentTotalWidth, const QVector<qreal>& maxCellWidthsUnmerged) {
	// we have enough space
	// increase column widths in order to fit total size
	qreal restWidth = availableTotalWidth - currentTotalWidth;
	for( int c=0; c<(int)m_cols; ++c) {
		switch(m_columnWidths[c].m_format) {
			case CellSizeFormater::AutoMinimum: {
				m_columnWidths[c].m_size = maxCellWidthsUnmerged[c];
				break;
			}
			case CellSizeFormater::Fixed: {
				m_columnWidths[c].m_size = m_columnWidths[c].m_fixedSize;
				break;
			}
			case CellSizeFormater::TableWidth:
			case CellSizeFormater::Unknown: {
				m_columnWidths[c].m_size = maxCellWidthsUnmerged[c] + restWidth / m_cols;
				break;
			}
		}
	}
}

void Table::calcColumnWidthsShrinking(qreal availableTotalWidth, qreal currentTotalWidth, const QVector<qreal>& maxCellWidthsUnmerged) {
	// we have not enough space
	// shrink some column widths in order to fit total size
	/// \todo Doesnt work correctly, new implementation needed
	qreal missingSpace = currentTotalWidth - availableTotalWidth;

	// create temporary cell width vector for sorting
	QVector<qreal> tmaxWidths(maxCellWidthsUnmerged);
	std::sort(tmaxWidths.begin(), tmaxWidths.end());
	std::reverse(tmaxWidths.begin(), tmaxWidths.end());

	qreal save(0);
	qreal maxwidth(availableTotalWidth / m_cols);

	for( unsigned int c=1; c<m_cols; ++c) {
		save += tmaxWidths[0] - tmaxWidths[(int)c];
		if( save >= missingSpace) {
			qreal restsum = std::accumulate(tmaxWidths.begin() + c, tmaxWidths.end(), 0.0);
			maxwidth = (availableTotalWidth - restsum) / c;
			break;
		}
	}

	for( int c=0; c<(int)m_cols; ++c) {
		if( maxCellWidthsUnmerged[c] > maxwidth)
			m_columnWidths[c].m_size = maxwidth;
		else
			m_columnWidths[c].m_size = maxCellWidthsUnmerged[c];
	}
}

void Table::calcCellRectsWidthMergedFromColWidth() {
	// new calculation of cell widths for merged areas
	for( int i=0, count = m_mergedCells.size(); i<count; ++i) {
		MergedCells& mc = m_mergedCells[i];
		qreal mw(0.0);
		for( unsigned int c=mc.firstCol; c<=mc.lastCol;++c)
			mw += m_columnWidths[(int)c].m_size;
		// save width of merge area (rect not valid)
		mc.m_cellRect = QRectF(0,0,mw,0);
	}
}

void Table::calcMaxCellHeightsUnmerged(QVector<qreal>& maxCellHeightUnmerged) {
	maxCellHeightUnmerged.resize((int)m_rows);
	// Take text rectangles for all cells with width constraint and
	// creates a list of maximum cell height of each row
	for( unsigned int r=0; r<m_rows; ++r) {
		qreal tmh(0);
		qreal maxMarginSum = 0;
		for( unsigned int c=0; c<m_cols; ++c) {
			TableCell& cell = m_cells[c][r];
			if( !cell.merged()) {
				QSizeF textSize;
				if(cell.verticalText()) {
					textSize = cell.textSize(m_rowHeights[(int)r].m_size - cellHeightSpace(cell), m_adaptive);
//					textSize = cell.textSize(-1, m_adaptive);
				}
				else {
					textSize = cell.textSize(m_columnWidths[(int)c].m_size - cellWidthSpace(cell), m_adaptive);
				}
				tmh = std::max(tmh, textSize.height());
				maxMarginSum = std::max(maxMarginSum, cell.topMargin() + cell.bottomMargin());
			}
		}
		maxCellHeightUnmerged[(int)r] = tmh + (2 * m_spacing + maxMarginSum) * m_scale;
	}
}

void Table::calcCellRectsHeightMergedFromRowHeights(QVector<qreal>& maxCellHeightUnmerged) {
	for( int i=0, count = m_mergedCells.size(); i<count; ++i) {
		MergedCells& mc = m_mergedCells[i];
		TableCell& cell = m_cells[mc.firstCol][mc.firstRow];
		qreal mh(0.0);
		for( unsigned int r=mc.firstRow; r<=mc.lastRow;++r)
			mh += maxCellHeightUnmerged[(int)r];
		QSizeF textSize;
		if(cell.verticalText()) {
			textSize = cell.textSize(-1, m_adaptive);
		}
		else {
			textSize = cell.textSize(mc.m_cellRect.width(), m_adaptive);
		}
		qreal textHeight = textSize.height();
		qreal topMargin = cell.topMargin();
		qreal bottomMargin = cell.bottomMargin();

		qreal hdiff = mh - (2* m_spacing +topMargin + bottomMargin) * m_scale - textHeight;
		if( hdiff < 0) {
			qreal additional = hdiff / (mc.lastRow - mc.firstRow + 1) * -1.0;
			mh = 0.0;
			for( unsigned int r=mc.firstRow; r<=mc.lastRow;++r) {
				maxCellHeightUnmerged[(int)r] += additional;
				mh += maxCellHeightUnmerged[(int)r];
			}
		}
		// save height of merge area (rect not valid because position wrong)
		mc.m_cellRect = QRectF(0,0,mc.m_cellRect.width(), mh);
	}
}

void Table::calcRowHeightsExpanding(qreal availableTotalHeight, qreal currentTotalHeight, const QVector<qreal>& maxCellHeightUnmerged) {
	// compare minimum table height with current table height
	// adjust table height if necessary
	qreal restHeight = availableTotalHeight - currentTotalHeight;
	if( restHeight < 0)
		restHeight = 0;
	// we have enough space
	// increase column widths in order to fit total size
	for( int r=0; r<(int)m_rows; ++r) {
		switch(m_rowHeights[r].m_format) {
			case CellSizeFormater::AutoMinimum: {
				m_rowHeights[r].m_size = maxCellHeightUnmerged[r];
				break;
			}
			case CellSizeFormater::Fixed: {
				m_rowHeights[r].m_size = m_rowHeights[r].m_fixedSize;
				break;
			}
			case CellSizeFormater::TableWidth:
			case CellSizeFormater::Unknown: {
				m_rowHeights[r].m_size = maxCellHeightUnmerged[r] + restHeight / m_rows;
			}
		}
	}
}

void Table::setCellRects() {
	// Create rects for single cells without consideration of merging
	qreal xpos(m_margin * m_scale);
	for( unsigned int c=0; c<m_cols; ++c) {
		qreal ypos(m_margin * m_scale);
		for( unsigned int r=0; r<m_rows; ++r) {
			QRectF crect = QRectF(xpos, ypos, m_columnWidths[(int)c].m_size, m_rowHeights[(int)r].m_size);
			m_cells[c][r].setCellRect(crect);
			ypos +=  m_rowHeights[(int)r].m_size;
		}
		xpos += m_columnWidths[(int)c].m_size;
	}
}

void  Table::setCellMaximumTextRects() {
	for( unsigned int c=0; c<m_cols; ++c) {
		for( unsigned int r=0; r<m_rows; ++r) {
			TableCell& currentCell = m_cells[c][r];
			const QRectF& crect = currentCell.cellRect();
			qreal mtleft = crect.x() + (m_spacing + currentCell.leftMargin()) * m_scale;
			qreal mtwidth = crect.width() - (2 * m_spacing + currentCell.leftMargin() + currentCell.rightMargin()) * m_scale;
			qreal mttop = crect.y() + (m_spacing + currentCell.topMargin()) * m_scale;
			qreal mtheight = crect.height() - (2 * m_spacing + currentCell.topMargin() + currentCell.bottomMargin()) * m_scale;
			QRectF maxTextRect = QRectF( mtleft, mttop, mtwidth, mtheight);
			if(currentCell.verticalText())
				maxTextRect = maxTextRect.transposed();
			currentCell.setMaxTextRect(maxTextRect);
		}
	}
}

void  Table::calcHorizontalLines() {
	for( unsigned int c=0; c<m_cols; ++c) {
		for( unsigned int r=0; r<m_rows; ++r) {
			TableCell& currentCell = m_cells[c][r];
			const QRectF& crect = currentCell.cellRect();

			// width for border lines
			qreal hw = currentCell.borderWidth(TableCell::TopBorder);
			QColor hcolor = currentCell.borderColor();
			if( r > 0 && m_cells[c][r - 1].borderWidth(TableCell::BottomBorder) > hw) {
				hw = m_cells[c][r - 1].borderWidth(TableCell::BottomBorder);
				hcolor = m_cells[c][r - 1].borderColor();
			}

			int mindex = mergeIndex(c, r);
			if( mindex != -1) {
				const MergedCells& mc = m_mergedCells[mindex];
				if( r !=  mc.firstRow)
					hw = 0;
			}

			m_HLines[c][r] = LineProperties(QLineF(crect.topLeft(), crect.topRight()));
			m_HLines[c][r].m_width = hw;
			m_HLines[c][r].m_color = hcolor;
		}
	}

	// bottom lines
	for( unsigned int c=0; c<m_cols; ++c) {
		const TableCell& currentCell = m_cells[c][m_rows-1];
		const QRectF& crect = currentCell.cellRect();
		m_HLines[c][m_rows] = LineProperties(QLineF(crect.bottomLeft(), crect.bottomRight()));
		m_HLines[c][m_rows].m_width = currentCell.borderWidth(TableCell::BottomBorder);
		m_HLines[c][m_rows].m_color = currentCell.borderColor();
	}
}

void  Table::calcVerticalLines() {
	for( unsigned int c=0; c<m_cols; ++c) {
		for( unsigned int r=0; r<m_rows; ++r) {
			const TableCell& currentCell = m_cells[c][r];
			const QRectF& crect = currentCell.cellRect();

			m_VLines[c][r] = LineProperties(QLineF(crect.topLeft(), crect.bottomLeft()));

			// width for border lines
			qreal vw = currentCell.borderWidth(TableCell::LeftBorder);
			QColor vcolor = currentCell.borderColor();
			if( c > 0 && m_cells[c - 1][r].borderWidth(TableCell::RightBorder) > vw) {
				vw = m_cells[c - 1][r].borderWidth(TableCell::RightBorder);
				vcolor = m_cells[c - 1][r].borderColor();
			}

			int mindex = mergeIndex(c, r);
			if( mindex != -1) {
				if( c !=  m_mergedCells[mindex].firstCol)
					vw = 0;
			}

			m_VLines[c][r].m_width = vw;
			m_VLines[c][r].m_color = vcolor;
		}
	}

	// right border
	for( unsigned int r=0; r<m_rows; ++r) {
		const TableCell& currentCell = m_cells[m_cols-1][r];
		const QRectF& crect = currentCell.cellRect();
		m_VLines[m_cols][r] = LineProperties(QLineF(crect.topRight(), crect.bottomRight()));
		m_VLines[m_cols][r].m_width = currentCell.borderWidth(TableCell::RightBorder);
		m_VLines[m_cols][r].m_color = currentCell.borderColor();
	}
}

void Table::setCellRectsMerged() {
	// Create rects for merge areas
	for( int i=0, count = m_mergedCells.size(); i<count; ++i) {
		MergedCells& mc = m_mergedCells[i];

		qreal width(0);
		for( unsigned int c=mc.firstCol; c<=mc.lastCol; ++c)
			width += m_columnWidths[c].m_size;

		qreal height(0);
		for( unsigned int r=mc.firstRow; r<=mc.lastRow; ++r)
			height += m_rowHeights[r].m_size;

		qreal left = m_cells[mc.firstCol][mc.firstRow].cellRect().left();
		qreal top = m_cells[mc.firstCol][mc.firstRow].cellRect().top();
		QRectF crect(left, top, width, height);
		mc.m_cellRect = crect;
	}
}

void Table::setCellMaximumTextRectsMerged() {
	// Create rects for merge areas
	for( int i=0, count = m_mergedCells.size(); i<count; ++i) {
		MergedCells& mc = m_mergedCells[i];
		const QRectF& crect = mc.m_cellRect;

		qreal leftMargin =  m_cells[mc.firstCol][mc.firstRow].leftMargin();
		qreal rightMargin = m_cells[mc.lastCol][mc.firstRow].rightMargin();
		qreal topMargin =  m_cells[mc.firstCol][mc.firstRow].topMargin();
		qreal bottomMargin = m_cells[mc.firstCol][mc.lastRow].bottomMargin();

		qreal mtleft = crect.x() + (m_spacing + leftMargin) * m_scale;
		qreal mtwidth = crect.width() - (2 * m_spacing + leftMargin + rightMargin) * m_scale;
		qreal mttop = crect.y() + m_spacing * m_scale;
		qreal mtheight = crect.height() - (2 * m_spacing + topMargin + bottomMargin) * m_scale;
		mc.m_maxTextRect = QRectF( mtleft, mttop, mtwidth, mtheight);
	}
}


void  Table::setCellTextRects() {
	for( unsigned int c=0; c<m_cols; ++c) {
		for( unsigned int r=0; r<m_rows; ++r) {
			TableCell& currentCell = m_cells[c][r];
			if( !currentCell.merged()) {
				const QRectF& maxTextRect = currentCell.maxTextRect();

				QSizeF textSize;
				if(currentCell.verticalText())
					textSize = currentCell.textSize(maxTextRect.height(), m_adaptive);
				else
					textSize = currentCell.textSize(maxTextRect.width(), m_adaptive);
				QRectF trect(maxTextRect.topLeft(), textSize);
//				if(currentCell.verticalText())
//					trect = trect.transposed();
				currentCell.setTextRect(trect);
			}
		}
	}
}

void Table::setCellTextRectsMerged() {
	// Create text rects for merge areas
	for( int i=0, count = m_mergedCells.size(); i<count; ++i) {
		MergedCells& mc = m_mergedCells[i];
		const QRectF& maxTextRect = mc.m_maxTextRect;

		QSizeF textSize;
		TableCell& leftTopCell = m_cells[mc.firstCol][mc.firstRow];
		if( leftTopCell.verticalText())
			textSize = m_cells[mc.firstCol][mc.firstRow].textSize(maxTextRect.height(), m_adaptive);
		else
			textSize = m_cells[mc.firstCol][mc.firstRow].textSize(maxTextRect.width(), m_adaptive);
		QRectF trect(maxTextRect.topLeft(), textSize);

		mc.m_textRect = trect;
	}
}


void Table::adjust(QPaintDevice* paintDevice) {
	// performance feature - if nothing is changed no adjustment necessary
	if( m_adjusted)
		return;

	m_textDocument->documentLayout()->setPaintDevice(paintDevice);
	QScreen *screen = QGuiApplication::primaryScreen();
	if (screen == nullptr || screen->logicalDotsPerInchX() <= 0.0)
		m_scale = 1.0;
	else
		m_scale = paintDevice->logicalDpiX() / screen->logicalDotsPerInchX();

	setPaintProperties();


	// Take text rectangles for all cells without width constraint and
	// creates a list of maximum cell width of each column
	QVector<qreal> maxCellWidthsUnmerged;
	calcMaxCellWidthsUnmerged(maxCellWidthsUnmerged);

	// Take text rectangles for merged cells and
	// adjust column widths in order to fit the text in merged cells
	calcCellRectsMergedFromText(maxCellWidthsUnmerged);

	// calculates the minimum table width
	qreal tablewidth = m_size.width() - 2 * m_margin * m_scale;
	// check if size is set correctly
	Q_ASSERT(tablewidth > 0);

	qreal mwTotal = std::accumulate(maxCellWidthsUnmerged.begin(), maxCellWidthsUnmerged.end(), 0.0);

	// compare minimum table width with current table width
	// adjust column widths if necessary
	if( tablewidth >= mwTotal) {
		// we have enough space
		// increase column widths in order to fit total size
		calcColumnWidthsExpanding(tablewidth, mwTotal, maxCellWidthsUnmerged);
	}
	else {
		// we have not enough space
		// shrink some column widths in order to fit total size
		calcColumnWidthsShrinking(tablewidth, mwTotal, maxCellWidthsUnmerged);
	}

	// new calculation of cell widths for merged areas
	calcCellRectsWidthMergedFromColWidth();

	// Take text rectangles for all cells with width constraint and
	// creates a list of maximum cell height of each row
	QVector<qreal> maxCellHeightUnmerged;
	calcMaxCellHeightsUnmerged(maxCellHeightUnmerged);

	// Take text rectangles for merged cells and
	// adjust row heights in order to fit the text in merged cells
	calcCellRectsHeightMergedFromRowHeights(maxCellHeightUnmerged);

	// calculates the minimum table height
	qreal tableheight = m_size.height() - 2 * m_margin * m_scale;
	if(tableheight < 0) {
		// means we have more than enough height
		tableheight = 0;
	}

	qreal mhTotal(0.0);
	for( unsigned int r=0; r<m_rows; ++r)
		mhTotal += maxCellHeightUnmerged[r];


	// compare minimum table height with current table height
	// adjust table height if necessary
	// tableheight == 0 means no minimum exist

	// we have enough space
	///< \todo implement method in case of tables higher than page height
	calcRowHeightsExpanding(tableheight, mhTotal, maxCellHeightUnmerged);

	// calculate current total table height
	mhTotal = 0.0;
	for( unsigned int r=0; r<m_rows; ++r) {
		mhTotal += m_rowHeights[r].m_size;
	}
	m_size.setHeight(mhTotal + 2 * m_margin * m_scale);
	// set all cell rects
	setCellRects();

	// set text rect inseide cell rect
	setCellMaximumTextRects();

	calcHorizontalLines();

	calcVerticalLines();

	// Create rects for merge areas
	setCellRectsMerged();
	setCellMaximumTextRectsMerged();

	// create text rects for non merged cells
	setCellTextRects();
	setCellTextRectsMerged();

	m_adjusted = true;
}

QRectF Table::textRect(const QString& html, qreal width) const {
	// No text - no rect necessary
	if( html.isEmpty())
		return QRectF();

	m_textDocument->setTextWidth(width);
	m_textDocument->setDocumentMargin(0);
	m_textDocument->setHtml(html);
	qreal maxw = m_textDocument->idealWidth();		// forces creating of layout and text lines
	QSizeF ds = m_textDocument->documentLayout()->documentSize();
	QRectF rect(0, 0, maxw, ds.height());
	return rect;
}

void Table::paintCellText(unsigned int col, unsigned int row, QPainter* painter, const QPointF& pos) {
	Q_ASSERT(col < m_cols);
	Q_ASSERT(row < m_rows);

	// takes cell and text rect
	const TableCell& currentCell = m_cells[col][row];
	QString text = currentCell.text();
	// No text - nothing to paint
	if( text.isEmpty())
		return;

	QRectF cellRect = currentCell.cellRect();
	// text rect depends on vertical setting
	QRectF textRect =  currentCell.textRect();
	// max rect is always horizontal
	QRectF maxTextRect =  currentCell.maxTextRect();
	int mindex = mergeIndex(col, row);
	// if cell is part of merging area take cell and text rect from this
	if( mindex != -1) {
		MergedCells& mc = m_mergedCells[mindex];
		cellRect = mc.m_cellRect;
		textRect = mc.m_textRect;
		maxTextRect =  mc.m_maxTextRect;
	}

	// calculate rect and positions
	qreal xpos(maxTextRect.left());
	qreal xposRight = maxTextRect.right();
	qreal ypos(maxTextRect.top());

	qreal maxWidth = maxTextRect.width();
//	qreal maxHeight = maxTextRect.height();

	qreal textWidth = textRect.width();
	qreal textHeight = textRect.height();
	bool tooLarge;
	if(currentCell.verticalText())
		tooLarge = textHeight > cellRect.height();
	else
		tooLarge = textWidth > cellRect.width();

	Qt::Alignment align = currentCell.alignment();

	if(currentCell.verticalText()) {
		QRectF mrt = maxTextRect.transposed();
		ypos += textHeight; // now top aligned

		if( align.testFlag(Qt::AlignHCenter) || align.testFlag(Qt::AlignCenter))
			xpos = xpos + (mrt.width() - textWidth) / 2.0;
		if( align.testFlag(Qt::AlignRight)) {
			if(!tooLarge)
				xpos = xposRight - textWidth;
		}
		if( align.testFlag(Qt::AlignBottom))
			ypos = mrt.bottom();

		if( align.testFlag(Qt::AlignVCenter))
			ypos = (mrt.height() - textHeight) / 2.0 + ypos;

	}
	// A cell whose text needs more than one line is laid out at its natural width, which is the width of its
	// widest line. Moving that block right or centering it therefore leaves the shorter lines hanging at the
	// left edge of the block - a right aligned two line header has its second line under the start of the
	// first instead of under its end. Giving the document the full cell width lets the text option align
	// every line on its own. For a single line cell both routes end on the same pixel.
	const bool alignInDocument = !currentCell.verticalText() && !tooLarge &&
			(align.testFlag(Qt::AlignRight) || align.testFlag(Qt::AlignHCenter) ||
			 align.testFlag(Qt::AlignCenter));

	if(!currentCell.verticalText() && alignInDocument) {
		xpos = maxTextRect.left();
		textWidth = maxWidth;
		if( align.testFlag(Qt::AlignBottom))
			ypos = maxTextRect.bottom() - textHeight;
		if( align.testFlag(Qt::AlignVCenter))
			ypos = (maxTextRect.height() - textHeight) / 2.0 + maxTextRect.top();
	}
	else {
		if( align.testFlag(Qt::AlignHCenter) || align.testFlag(Qt::AlignCenter))
			xpos = xpos + (maxWidth - textWidth) / 2.0;
		if( align.testFlag(Qt::AlignRight)) {
			if(!tooLarge)
				xpos = xposRight - textWidth;
		}
		if( align.testFlag(Qt::AlignBottom))
			ypos = maxTextRect.bottom() - textHeight;
		if( align.testFlag(Qt::AlignVCenter))
			ypos = (maxTextRect.height() - textHeight) / 2.0 + maxTextRect.top();
	}

	// calculation of offset
	qreal voffset = currentCell.verticalOffset() * textHeight;
	ypos += voffset;

	// set document properties
	if(currentCell.verticalText())
		m_textDocument->setTextWidth(textHeight);
	else
		m_textDocument->setTextWidth(textWidth);
	m_textDocument->setDocumentMargin(0);
	text = "<meta charset=\"utf-8\"/>" + text;
	m_textDocument->setHtml(text);
//	m_textDocument->setDefaultStyleSheet("h1 {font-family:Times; font-weight:normal; font-size: large;}");
	m_textDocument->idealWidth();		// forces creating of layout and text lines

	painter->save();
	painter->translate(QPointF(xpos, ypos) + pos);
	if(currentCell.verticalText())
		painter->rotate(-90);
	QTextOption option = m_textDocument->defaultTextOption();
	QTextOption optionOrg = option;
	option.setAlignment(align);
	// The option was built but never applied, so a multi line cell ignored its alignment entirely. It only
	// has an effect together with the full cell width set above; a document laid out at its natural width
	// has no room to move a line.
	if(alignInDocument) {
		m_textDocument->setDefaultTextOption(option);
		m_textDocument->setHtml(text);
	}

	// MIND: DO NOT REMOVE THIS!
	// This has been added due to the fact, that drawContents() is buggy
	// and the color-palette cannot be changed with setDefaultStylesheet().
	// Why is this important? When whe use a global dark-style in our app, we have
	// a color palette with light colors for all text objects.
	// This palette is inherited in drawContents() and thus the drawn text appears in light grey.
	// To bypass this we habe to manually modify the PaintContext and set a new QPalette with black Text Color.
	if(tooLarge) {
		QRectF rect = maxTextRect.translated(-maxTextRect.x(), -maxTextRect.y());
		if(currentCell.verticalText())
			rect = rect.transposed();

		painter->save();
		QAbstractTextDocumentLayout::PaintContext ctx;

		ctx.palette.setColor(QPalette::Text, Qt::black);

		if (rect.isValid()) {
			painter->setClipRect(rect);
			ctx.clip = rect;
		}

		m_textDocument->documentLayout()->draw(painter, ctx);
		painter->restore();
	}
	else {
		painter->save();
		QAbstractTextDocumentLayout::PaintContext ctx;
		ctx.palette.setColor(QPalette::Text, Qt::black);

		m_textDocument->documentLayout()->draw(painter, ctx);
		painter->restore();
	}
	m_textDocument->setDefaultTextOption(optionOrg);
	painter->restore();
}

void Table::paintCellRects(QPainter* painter, const QPointF& pos) {
	// set lines and pen
	painter->save();
	for( unsigned int c=0; c<m_cols; ++c) {
		for( unsigned int r=0; r<m_rows; ++r) {
			const TableCell& currentCell = m_cells[c][r];
			// paint cell background
			painter->fillRect(currentCell.cellRect().translated(pos), currentCell.backgroundColor());
		}
	}

	QPen pen = painter->pen();
	pen.setJoinStyle(Qt::MiterJoin);
	const QColor painterColor = pen.color();

	// draw horizontal lines
	for( int c=0; c<m_HLines.size(); ++c) {
		for( int r=0; r<m_HLines[c].size(); ++r) {
			qreal w = m_HLines[c][r].m_width * m_scale;
			if( w > 0) {
				pen.setWidthF(w);
				pen.setColor(m_HLines[c][r].m_color.isValid() ? m_HLines[c][r].m_color : painterColor);
				painter->setPen(pen);
				painter->drawLine(m_HLines[c][r].m_line.translated(pos));
			}
		}
	}

	// draw vertical lines
	for( int c=0; c<m_VLines.size(); ++c) {
		for( int r=0; r<m_VLines[c].size(); ++r) {
			qreal w = m_VLines[c][r].m_width * m_scale;
			if( w > 0) {
				pen.setWidthF(w);
				pen.setColor(m_VLines[c][r].m_color.isValid() ? m_VLines[c][r].m_color : painterColor);
				painter->setPen(pen);
				painter->drawLine(m_VLines[c][r].m_line.translated(pos));
			}
		}
	}
	painter->restore();
}

QRectF Table::tableRect(QPaintDevice* paintDevice, qreal width) {
	QRectF result;
	if( !paintDevice)
		return result;
	if(m_VLines.empty() || m_VLines.back().empty())
		return result;

	if( width <= 0)
		width = paintDevice->width();
	m_size = QSize((int)width, -1);

	if( !m_adjusted) {
		adjust(paintDevice);
	}

	qreal localeWidth = m_VLines.back().front().m_line.x1() - m_VLines.front().front().m_line.x1();
	qreal localeHeight = m_VLines.front().back().m_line.y2() - m_VLines.front().front().m_line.y1();
	result.setSize(QSizeF(localeWidth, localeHeight));
	return result;
}

QSizeF Table::tableSize() const {
	if(m_VLines.empty() || m_VLines.back().empty())
		return QSizeF();

	qreal localeWidth = m_VLines.back().front().m_line.x1() - m_VLines.front().front().m_line.x1();
	qreal localeHeight = m_VLines.front().back().m_line.y2() - m_VLines.front().front().m_line.y1();
	return QSizeF(localeWidth, localeHeight);
}

void Table::drawTable(QPainter* painter, const QPointF& pos) {
	// makes no sense to draw an empty table
	if( m_rows <= 0 || m_cols <= 0)
		return;

	Q_ASSERT(painter != nullptr);
	QPaintDevice* device = painter->device();
	Q_ASSERT(device != nullptr);

	painter->fillRect(QRectF(pos, m_size), m_background);

	if( m_size.width() <= 0)
		m_size = QSize(device->width(), -1);


	adjust(device);
	paintCellRects(painter, pos);
	for( unsigned int j=0; j<m_rows; ++j){
		for( unsigned int i=0; i<m_cols; ++i) {
			paintCellText(i, j, painter, pos);
		}
	}
	if( m_outerFrameWidth > 0) {
		QPen orgpen = painter->pen();
		QPen pen = painter->pen();
		pen.setWidthF(m_outerFrameWidth * m_scale);
		painter->setPen(pen);
		QPointF topleft = m_cells[0][0].cellRect().topLeft();
		QPointF bottomright = m_cells[m_cols - 1][m_rows - 1].cellRect().bottomRight();
		painter->drawRect(QRectF(topleft, bottomright).translated(pos));
		painter->setPen(orgpen);
	}
}

std::vector<unsigned int> Table::fittingTableRows(QPaintDevice* , qreal hfirst, qreal hrest) const {
	// makes no sense to draw an empty table
	if( m_rows <= 0 || m_cols <= 0)
		return std::vector<unsigned int>(1, 0);

	QSizeF size = tableSize();

	// index of the LAST row, like every other entry this function returns - it used to be the row COUNT,
	// which nobody noticed because fittingTables() short circuited this case
	if(size.height() <= hfirst)
		return std::vector<unsigned int>(1, m_rows - 1);

	qreal headerHeight = 0;
	for(unsigned int i=0; i<m_headerRows; ++i) {
		headerHeight += m_cells[0][i].cellRect().height();
	}
	headerHeight += m_outerFrameWidth;

	std::vector<unsigned int> res;
	qreal dividedTableHeight = headerHeight;
	for(unsigned int i = m_headerRows; i<m_rows; ++i) {
		qreal currentHeight = m_cells[0][i].cellRect().height();
		dividedTableHeight += currentHeight;
		if(res.size() == 0 && (dividedTableHeight + m_outerFrameWidth) >= hfirst) {
			res.push_back(i > 0 ? i-1 : 0);
			dividedTableHeight = headerHeight + currentHeight;
		}
		else if(res.size() > 0 && (dividedTableHeight + m_outerFrameWidth) >= hrest) {
			res.push_back(i > 0 ? i-1 : 0);
			dividedTableHeight = headerHeight + currentHeight;
		}
	}
	res.push_back(m_rows-1);
	return res;
}

std::vector<Table*> Table::fittingTables(QPaintDevice* paintDevice, qreal hfirst, qreal hrest) {
	std::vector<unsigned int> tableRows = fittingTableRows(paintDevice, hfirst, hrest);
	std::vector<Table*> res;

	// EVERY table returned here is freshly created and owned by the caller - ReportFrameTablePart deletes
	// it. This used to return 'this' when the table needed no splitting, which handed out the address of a
	// member subobject of the calling frame; deleting that is not a double free of a heap block but a free
	// of a pointer that was never allocated, and it wrecks the allocator arena. The damage then surfaced
	// somewhere else entirely - typically in the next table layout or when the owning frame was destroyed.
	// A chunk is worth a page only if it carries at least one DATA row - createSubTable() repeats the header
	// rows in every sub table anyway, so a chunk of header rows alone would print a page with a bare table
	// head. The lower bound used to be 'endRow > startRow', which also dropped a last chunk of exactly one
	// row - and that row was then missing from the document, because nothing follows it.
	int startRow = 0;
	for(int i=0; i<(int)tableRows.size(); ++i) {
		int endRow = tableRows[i];
		if(endRow >= startRow && endRow >= (int)m_headerRows) {
			Table * subTable = createSubTable(startRow, endRow);
			Q_ASSERT(subTable != nullptr);
			if(subTable == nullptr)
				continue;			// empty table, see createSubTable()
			subTable->adjust(paintDevice);
			res.push_back(subTable);
			startRow = endRow + 1;
		}
	}

	return res;
}


void Table::frameRect(Table& table, int cLeft, int cRight, int rTop, int rBottom, int lineWidth) {
	for( int i=rTop; i<=rBottom; ++i) {
		table.cell(cLeft, i).setBorderWidth(QtExt::TableCell::LeftBorder, lineWidth);
		table.cell(cRight, i).setBorderWidth(QtExt::TableCell::RightBorder, lineWidth);
	}
	for( int i=cLeft; i<=cRight; ++i) {
		table.cell(i, rTop).setBorderWidth(QtExt::TableCell::TopBorder, lineWidth);
		table.cell(i, rBottom).setBorderWidth(QtExt::TableCell::BottomBorder, lineWidth);
	}
}

Table* Table::createSubTable(unsigned int startRow, unsigned int endRow) {
	if( startRow > endRow || startRow >= m_rows || endRow >= m_rows)
		return nullptr;

	Table* table = new Table(m_textDocument, m_adaptive, m_size, parent());
	unsigned int rowCount = endRow-startRow+1;
	int usedHeaderRows = 0;
	if(m_headerRows > 0 && startRow <= m_headerRows-1) {
		usedHeaderRows = (startRow - m_headerRows) * -1;
		rowCount += m_headerRows - usedHeaderRows;
	}
	rowCount += m_headerRows - usedHeaderRows;
	table->setColumnsRows(m_cols, rowCount, m_headerRows);

	table->m_textDocumentOwner = false;
	table->m_spacing = m_spacing;
	table->m_margin = m_margin;
	table->m_outerFrameWidth = m_outerFrameWidth;
	table->m_innerFrameWidth = m_innerFrameWidth;
	table->m_background = m_background;
	table->m_scale = m_scale;
	table->m_adjusted = false;
	table->m_columnWidths = m_columnWidths;

	for(unsigned int ci=0; ci<table->m_cols; ++ci) {
//		if(m_headerRows > 0)
//			table->m_HLines[ci][0] = m_HLines[ci][0];
		for(unsigned int ri=0; ri<m_headerRows; ++ri) {
			table->m_rowHeights[ri] = m_rowHeights[ri];
			table->m_cells[ci][ri] = m_cells[ci][ri];
//			table->m_VLines[ci][ri] = m_VLines[ci][ri];
//			table->m_HLines[ci][ri+1] = m_HLines[ci][ri+1];
		}
		unsigned int realStartRow = startRow;
		if(startRow <= m_headerRows -1) {
			realStartRow += usedHeaderRows;
		}
		unsigned int newTableRow = m_headerRows;
		for(unsigned int ri=realStartRow; ri<=endRow; ++ri) {
			table->m_rowHeights[newTableRow] = m_rowHeights[ri];
			table->m_cells[ci][newTableRow] = m_cells[ci][ri];
//			table->m_VLines[ci][ri] = m_VLines[ci][ri];
			++newTableRow;
		}
	}

	// The sub table repeats the header rows, the data rows startRow..endRow follow them. A merge can
	// only be carried over if it lies completely inside one of those two blocks.
	unsigned int realStartRow = std::max(startRow, m_headerRows);
	for(const MergedCells & mc : m_mergedCells) {
		unsigned int firstRow, lastRow;
		if(mc.lastRow < m_headerRows) {
			firstRow = mc.firstRow;
			lastRow = mc.lastRow;
		}
		else if(mc.firstRow >= realStartRow && mc.lastRow <= endRow) {
			firstRow = m_headerRows + (mc.firstRow - realStartRow);
			lastRow = m_headerRows + (mc.lastRow - realStartRow);
		}
		else
			continue;	// straddles the split
		table->m_mergedCells.push_back(MergedCells(mc.firstCol, firstRow, mc.lastCol, lastRow));
		table->m_mergedCells.back().m_verticalText = mc.m_verticalText;
	}

	return table;
}

} // namespace QtExt
