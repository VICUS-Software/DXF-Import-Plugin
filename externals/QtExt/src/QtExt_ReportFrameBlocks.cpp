#include "QtExt_ReportFrameBlocks.h"

#include "QtExt_Report.h"
#include "QtExt_ReportFrameItemTable.h"
#include "QtExt_ReportFrameItemTextFrame.h"
#include "QtExt_ReportStyle.h"

namespace QtExt {

ReportFrameBlocks::ReportFrameBlocks(Report * report, QTextDocument * textDocument) :
	ReportFrameBase(report, textDocument)
{
}


void ReportFrameBlocks::clearBlocks() {
	clearItems();
	m_texts.clear();
	m_tables.clear();
}


void ReportFrameBlocks::addText(const QString & html, ReportStyle::BlockRole role, QPaintDevice * paintDevice,
								double width)
{
	m_texts.push_back(std::unique_ptr<TextFrame>(new TextFrame(m_textDocument)));
	m_texts.back()->setText(html);
	const bool canBreakAfter = role == ReportStyle::BR_Text || role == ReportStyle::BR_Note;
	addItem(new ReportFrameItemTextFrame(m_texts.back().get(), paintDevice, width, 0, 0, canBreakAfter),
			role, paintDevice);
}


Table & ReportFrameBlocks::newTable() {
	m_tables.push_back(std::unique_ptr<Table>(new Table(m_textDocument, true)));
	return *m_tables.back();
}


void ReportFrameBlocks::addTable(Table & table, QPaintDevice * paintDevice, double width, bool canPageBreakAfter) {
	addItem(new ReportFrameItemTable(&table, paintDevice, width, 0, 0, canPageBreakAfter),
			ReportStyle::BR_Table, paintDevice);
}


void ReportFrameBlocks::addFigure(double unitHeight, const ReportFrameItemFigure::PaintFunction & paint,
								  QPaintDevice * paintDevice, double width, ReportStyle::BlockRole role,
								  bool canPageBreakAfter)
{
	addItem(new ReportFrameItemFigure(paintDevice, width, unitHeight, paint, 0, 0, canPageBreakAfter), role, paintDevice);
}


void ReportFrameBlocks::keyValueTable(Table & table, const std::vector<QStringList> & rows, double width,
									  double labelShare)
{
	ReportStyle::tableInit(table, 0, 0, QStringList(), QStringList(), rows, Qt::white, 0);
	table.setColumnSizeFormat(0, CellSizeFormater::Fixed, width*labelShare);
	table.setColumnSizeFormat(1, CellSizeFormater::Fixed, width*(1 - labelShare));
	for (unsigned int r = 0; r < table.rowCount(); ++r) {
		for (unsigned int c = 0; c < table.colCount(); ++c)
			table.cell(c, r).setBackgroundColor(Qt::white);
		// labels in grey; set as markup, the text colour of a cell would print the markup of a label as text
		table.setCellText(0, r, note(rows[r][0]));
	}
}


QString ReportFrameBlocks::note(const QString & html) {
	return QString("<span style=\"color:#6B7780;\">%1</span>").arg(html);
}


} // namespace QtExt
