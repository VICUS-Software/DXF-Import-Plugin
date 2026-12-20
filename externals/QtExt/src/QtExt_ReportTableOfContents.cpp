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

#include "QtExt_ReportTableOfContents.h"

#include <vector>

#include <QStringList>

#include "QtExt_CellSizeFormater.h"
#include "QtExt_Report.h"
#include "QtExt_ReportStyle.h"
#include "QtExt_ReportUtilities.h"

namespace QtExt {

/*! Indent of an entry below the one it belongs to, applied once per level. Non breaking spaces and not a
	second table column: the entries are one column of plain text, and a column would have to be as wide as
	the longest chapter number.
*/
static const char * const LEVEL_INDENT = "&nbsp;&nbsp;&nbsp;&nbsp;";

/*! Width of the page number column as a fraction of the frame width. Room for four digits and the gap that
	keeps the numbers off the longest entry. */
static const double PAGE_COLUMN_FRACTION = 0.08;

/*! Non breaking space between a heading number and its title, the one the headings carry as well. */
static const char * const NUMBER_GAP = "&nbsp;";


/*! Page number of an entry, empty where the layout has not produced one yet. Never a zero: it would be read
	as page 0. */
static QString pageCell(unsigned int page) {
	return page > 0 ? QString::number(page) : QString();
}


/*! An entry in the colour the heading it points at carries in the document: a chapter reads like an h1, a
	section like an h3. A table cell is no heading, so the stylesheet of the document does not reach it and
	the colour has to be written into the cell, see ReportStyle::applyHeadingColors().
*/
static QString coloredEntry(const QString & text, const QColor & color) {
	return "<span style='color:" + color.name() + ";'>" + text + "</span>";
}


ReportFrameTOCBase::ReportFrameTOCBase(Report * report, QTextDocument * textDocument,
									   const QString & caption, const QString & emptyNote) :
	ReportFrameLongTable(report, textDocument),
	m_caption(caption),
	m_emptyNote(emptyNote)
{
	// The table of contents opens a page of its own in every report - set here and not in the frames so
	// that no report can forget it. The title page precedes it, so no empty leading page results.
	m_onNewPage = true;
}


void ReportFrameTOCBase::update(QPaintDevice * paintDevice, double width) {
	m_width = width;
	ReportFrameLongTable::update(paintDevice, width);
}


void ReportFrameTOCBase::configureHeading() {
	m_heading.setText(htmlCaptionFormat(m_caption, FT_Header1));
	m_headingRole = ReportStyle::BR_ChapterTitle;
}


void ReportFrameTOCBase::configureTable() {
	std::vector<QStringList> dataTable;
	const std::vector<Report::HeadingEntry> & headings = m_report->headings();
	for (std::vector<Report::HeadingEntry>::const_iterator it = headings.begin(); it != headings.end(); ++it) {
		const QString entry = it->m_number + NUMBER_GAP + it->m_title;
		// the chapters carry the weight, their sections hang indented below them
		if (it->m_level <= 1) {
			const QColor & color = ReportStyle::palette().m_primary;
			dataTable.push_back(QStringList() << coloredEntry("<b>" + entry + "</b>", color)
											  << coloredEntry("<b>" + pageCell(it->m_page) + "</b>", color));
		}
		else {
			QString indent;
			for (unsigned int level = 1; level < it->m_level; ++level)
				indent += LEVEL_INDENT;
			const QColor & color = ReportStyle::palette().m_primary;
			dataTable.push_back(QStringList() << indent + coloredEntry(entry, color)
											  << coloredEntry(pageCell(it->m_page), color));
		}
	}

	if (dataTable.empty())
		dataTable.push_back(QStringList() << m_emptyNote << QString());

	ReportStyle::tableInit(m_table, 0, 0, QStringList(), QStringList(), dataTable, QColor(255,255,255));
	// fixed column sizes in device pixels; setFixedColumnSizes() takes percentages of the table size,
	// which is only computed once the table has been laid out and is still zero here
	const double pageColumnWidth = PAGE_COLUMN_FRACTION*m_width;
	m_table.setColumnSizeFormat(0, CellSizeFormater::Fixed, m_width - pageColumnWidth);
	m_table.setColumnSizeFormat(1, CellSizeFormater::Fixed, pageColumnWidth);
	ReportStyle::tableStyle(m_table, 0);
	// the page numbers line up under each other, the titles keep the left margin
	for (unsigned int row = 0; row < m_table.rowCount(); ++row)
		m_table.cell(1, row).setAlignment(Qt::AlignRight | Qt::AlignVCenter);
}

std::vector<SemanticContentsEntry> ReportFrameTOCBase::contentsEntries() const {
	std::vector<SemanticContentsEntry> entries;
	const std::vector<Report::HeadingEntry> & headings = m_report->headings();
	for (std::vector<Report::HeadingEntry>::const_iterator it = headings.begin(); it != headings.end(); ++it) {
		SemanticContentsEntry entry;
		entry.m_level = it->m_level;
		entry.m_text = it->m_number.isEmpty() ? it->m_title : it->m_number + QLatin1Char(' ') + it->m_title;
		entry.m_page = it->m_page;
		entries.push_back(entry);
	}
	return entries;
}

} // namespace QtExt
