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

#include "QtExt_ReportFrameFlow.h"

#include <algorithm>
#include <cmath>

#include <QLocale>

#include "QtExt_Report.h"
#include "QtExt_ReportFrameItemImage.h"
#include "QtExt_ReportFrameItemTable.h"
#include "QtExt_ReportFrameItemTextFrame.h"
#include "QtExt_ReportUtilities.h"

namespace QtExt {

/*! Gap between two items side by side as share of the text width. */
static const double ROW_GAP = 0.03;
/*! Sign and rules of a hint. */
static const QColor HINT_COLOR(0xD9,0x91,0x00);
static const QColor HINT_RULE_COLOR(0xF5,0xC0,0x4A);


ReportFrameFlow::ReportFrameFlow(Report * report, QTextDocument * textDocument, bool newPage) :
	ReportFrameBase(report, textDocument)
{
	m_onNewPage = newPage;
}


int ReportFrameFlow::renderWidth(double share) {
	return (int)std::lround(FULL_RENDER_WIDTH * share);
}


QString ReportFrameFlow::n(double value, int decimals, bool dashForZero) {
	if (dashForZero && std::fabs(value) < 0.5 * std::pow(10.0, -decimals))
		return ReportStyle::noValue();
	return QLocale().toString(value, 'f', decimals);
}


QString ReportFrameFlow::note(const QString & text) {
	return QString("<small><span style=\"color:#4E5F69;\">%1</span></small>").arg(text);
}


void ReportFrameFlow::begin() {
	clearItems();
	m_breaksAllowed = true;
	m_texts.clear();
	m_tables.clear();
	m_pixmaps.clear();
	m_views.clear();
}


void ReportFrameFlow::addText(const QString & html, ReportStyle::BlockRole role, QPaintDevice * paintDevice,
							  double width)
{
	m_texts.emplace_back(new TextFrame(m_textDocument));
	m_texts.back()->setText(html);
	addItem(new ReportFrameItemTextFrame(m_texts.back().get(), paintDevice, width, 0), role, paintDevice);
	breakAfter(role);
}


void ReportFrameFlow::breakAfter(ReportStyle::BlockRole role) {
	switch (role) {
		case ReportStyle::BR_ChapterTitle:
		case ReportStyle::BR_SectionTitle:
		case ReportStyle::BR_SubSectionTitle:
		case ReportStyle::BR_MinorTitle:
			return;
		default:
			if (m_breaksAllowed)
				allowBreak();
	}
}


void ReportFrameFlow::allowBreak() {
	if (!m_items.empty())
		m_items.back()->setCanPageBreakAfter(true);
}


void ReportFrameFlow::addHeading(const QString & text, ReportStyle::BlockRole role, QPaintDevice * paintDevice,
								 double width)
{
	FormatTags tag = FT_Header4;
	switch (role) {
		case ReportStyle::BR_ChapterTitle:		tag = FT_Header1; break;
		case ReportStyle::BR_SectionTitle:		tag = FT_Header2; break;
		case ReportStyle::BR_SubSectionTitle:	tag = FT_Header3; break;
		default: ;
	}
	addText(htmlCaptionFormat(text, tag), role, paintDevice, width);
}


void ReportFrameFlow::addChapter(const QString & title, QPaintDevice * paintDevice, double width) {
	addHeading(m_report->numberedChapter(title), ReportStyle::BR_ChapterTitle, paintDevice, width);
}


void ReportFrameFlow::addSection(const QString & title, QPaintDevice * paintDevice, double width) {
	addHeading(m_report->numberedSection(title), ReportStyle::BR_SectionTitle, paintDevice, width);
}


void ReportFrameFlow::addSubSection(const QString & title, QPaintDevice * paintDevice, double width) {
	addHeading(m_report->numberedSubSection(title), ReportStyle::BR_SubSectionTitle, paintDevice, width);
}


QString ReportFrameFlow::sectionNumber(const QString & title) const {
	for (const Report::HeadingEntry & h : m_report->headings())
		if (h.m_level == 2 && h.m_title == title)
			return h.m_number;
	return QString();
}


void ReportFrameFlow::addHint(const QString & html, QPaintDevice * paintDevice, double width) {
	m_tables.emplace_back(new Table(m_textDocument, true));
	Table & t = *m_tables.back();
	ReportStyle::tableInit(t, 1, 2, 0, 0, Qt::white, 0);
	t.setTableSize(QSize((int)width, -1));
	t.setColumnSizeFormat(0, CellSizeFormater::Fixed, 0.04 * width);
	t.setColumnSizeFormat(1, CellSizeFormater::Fixed, 0.96 * width);
	t.setCellText(0, 0, QString("<span style=\"color:%1;\"><b>&#9888;</b></span>").arg(HINT_COLOR.name()));
	t.setCellText(1, 0, html);
	ReportStyle::removeRules(t);
	for (unsigned int c = 0; c < 2; ++c) {
		t.cell(c, 0).setAlignment(Qt::AlignLeft | Qt::AlignTop);
		t.cell(c, 0).setBorderWidth(TableCell::TopBorder, ReportStyle::TABLE_HEADER_RULE);
		t.cell(c, 0).setBorderWidth(TableCell::BottomBorder, ReportStyle::TABLE_HEADER_RULE);
		t.cell(c, 0).setBorderColor(HINT_RULE_COLOR);
	}
	addItem(new ReportFrameItemTable(&t, paintDevice, width, 0, 0), ReportStyle::BR_Table, paintDevice);
	breakAfter(ReportStyle::BR_Table);
}


unsigned int ReportFrameFlow::rowsPerPart(const ReportTableSpec & spec, QPaintDevice * paintDevice, double tableWidth) const {
	if (spec.m_rows.size() <= MAX_TABLE_ROWS || m_report == nullptr || m_report->mainFrameHeight() <= 0)
		return MAX_TABLE_ROWS;
	// mean row height of the whole table and the height of the header alone, measured off the page
	Table whole(m_textDocument, true);
	fillReportTable(whole, spec, tableWidth);
	const double wholeHeight = whole.tableRect(paintDevice, tableWidth).height();
	ReportTableSpec headerOnly = spec;
	headerOnly.m_rows.clear();
	headerOnly.m_groupRows.clear();
	headerOnly.m_totalRow = false;
	Table header(m_textDocument, true);
	fillReportTable(header, headerOnly, tableWidth);
	const double headerHeight = header.tableRect(paintDevice, tableWidth).height();
	const double rowHeight = (wholeHeight - headerHeight) / spec.m_rows.size();
	if (rowHeight <= 0)
		return MAX_TABLE_ROWS;
	// half a page per part, a little room left for the spacing between the parts
	const double rows = (0.47 * m_report->mainFrameHeight() - headerHeight) / rowHeight;
	return (unsigned int)std::max(8.0, std::min(60.0, std::floor(rows)));
}


Table * ReportFrameFlow::table(const ReportTableSpec & spec, double tableWidth) {
	m_tables.emplace_back(new Table(m_textDocument, true));
	fillReportTable(*m_tables.back(), spec, tableWidth);
	return m_tables.back().get();
}


void ReportFrameFlow::addTable(const ReportTableSpec & spec, QPaintDevice * paintDevice, double width, double share) {
	// a long table goes in parts, each with the header, so a page can break between them; two parts fill a page
	const unsigned int partRows = rowsPerPart(spec, paintDevice, share * width);
	for (unsigned int first = 0; first < spec.m_rows.size() || first == 0; first += partRows) {
		ReportTableSpec part = spec;
		const unsigned int last = std::min<unsigned int>((unsigned int)spec.m_rows.size(), first + partRows);
		part.m_rows.assign(spec.m_rows.begin() + first, spec.m_rows.begin() + last);
		part.m_groupRows.clear();
		for (int g : spec.m_groupRows)
			if (g >= (int)first && g < (int)last)
				part.m_groupRows.push_back(g - (int)first);
		part.m_totalRow = spec.m_totalRow && last == spec.m_rows.size();
		Table * t = table(part, share * width);
		addItem(new ReportFrameItemTable(t, paintDevice, share * width, 0, 0), ReportStyle::BR_Table, paintDevice);
		breakAfter(ReportStyle::BR_Table);
		if (spec.m_rows.empty())
			break;
	}
}


void ReportFrameFlow::addPixmap(const QPixmap & pixmap, ReportStyle::BlockRole role, QPaintDevice * paintDevice,
								double width, double share)
{
	m_pixmaps.emplace_back(new QPixmap(pixmap));
	addItem(new ReportFrameItemImage(m_pixmaps.back().get(), paintDevice, share * width, 0, 0, false, 10 * width),
			role, paintDevice);
	breakAfter(role);
}


void ReportFrameFlow::addPixmapPair(const QPixmap & left, double leftShare, const QPixmap & right,
									ReportStyle::BlockRole role, QPaintDevice * paintDevice, double width)
{
	m_pixmaps.emplace_back(new QPixmap(left));
	QPixmap * leftPixmap = m_pixmaps.back().get();
	m_pixmaps.emplace_back(new QPixmap(right));
	const double rightWidth = (1 - leftShare - ROW_GAP) * width;
	addItems(new ReportFrameItemImage(leftPixmap, paintDevice, leftShare * width, 0, 0, false, 10 * width),
			 (int)(ROW_GAP * width),
			 new ReportFrameItemImage(m_pixmaps.back().get(), paintDevice, rightWidth, 0, 0, false, 10 * width),
			 role, paintDevice);
	breakAfter(role);
}


void ReportFrameFlow::addPixmapAndTable(const QPixmap & pixmap, double pixmapShare, const ReportTableSpec & spec,
										QPaintDevice * paintDevice, double width)
{
	m_pixmaps.emplace_back(new QPixmap(pixmap));
	const double tableWidth = (1 - pixmapShare - ROW_GAP) * width;
	Table * t = table(spec, tableWidth);
	addItems(new ReportFrameItemImage(m_pixmaps.back().get(), paintDevice, pixmapShare * width, 0, 0),
			 (int)(ROW_GAP * width),
			 new ReportFrameItemTable(t, paintDevice, tableWidth, 0, 0), ReportStyle::BR_Table, paintDevice);
	breakAfter(ReportStyle::BR_Table);
}


void ReportFrameFlow::addConstructionAndTable(const ConstructionViewSetup1D & setup, double viewShare,
											  const ReportTableSpec & spec, QPaintDevice * paintDevice, double width)
{
	m_views.emplace_back(new ConstructionViewSetup1D(setup));
	const double tableWidth = (1 - viewShare - ROW_GAP) * width;
	Table * t = table(spec, tableWidth);
	addItems(new ReportFrameItemConstructionView(*m_views.back(), paintDevice, viewShare * width, true),
			 (int)(ROW_GAP * width),
			 new ReportFrameItemTable(t, paintDevice, tableWidth, 0, 0), ReportStyle::BR_Table, paintDevice);
	breakAfter(ReportStyle::BR_Table);
}


QFont ReportFrameFlow::font() const {
	return m_report->m_textProperties.normalFont();
}

} // namespace QtExt
