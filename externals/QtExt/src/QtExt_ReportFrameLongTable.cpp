#include "QtExt_ReportFrameLongTable.h"

#include "QtExt_Report.h"
#include "QtExt_TextProperties.h"

#include "QtExt_ReportFrameItemTable.h"
#include "QtExt_ReportFrameItemTextFrame.h"
#include "QtExt_ReportFrameTablePart.h"
#include "QtExt_Report.h"


namespace QtExt {

ReportFrameLongTable::ReportFrameLongTable(QtExt::Report* report, QTextDocument* textDocument) :
	QtExt::ReportFrameBase(report, textDocument),
	m_heading(textDocument),
	m_table(textDocument, false),
	m_headingSpace(0),
	m_previousSpace(0),
	m_headingHeight(0)
{}

void ReportFrameLongTable::update(QPaintDevice* paintDevice, double width) {

	// update() runs on every layout pass - without this the heading and table items pile up
	// when the preview re-lays out (zoom, font or frame visibility changes)
	clearItems();

	// set heading
	configureHeading();

	// The two distances follow from what the heading is; they are needed as numbers here because a table
	// that does not fit is split, and the split subtracts them from the room left on the page. Resolved
	// after configureHeading(), which is where most frames state the role.
	if (m_headingRole != ReportStyle::NUM_BR) {
		const ReportStyle::BlockSpacing space =
				ReportStyle::spacing(m_headingRole, m_report->m_textProperties, *m_textDocument, paintDevice);
		m_headingSpace = space.m_after;
		m_previousSpace = space.m_before;
	}
	m_headingHeight = m_heading.frameRect(paintDevice, width).height();
	// m_previousSpace sets this frame apart from the one above it. It has to be passed to the item, not
	// applied to m_items afterwards: a split table is printed through ReportFrameTablePart objects, which
	// rebuild their items from the heading and would drop a value patched in here.
	addItem( new QtExt::ReportFrameItemTextFrame(&m_heading, paintDevice, width, m_headingSpace, m_previousSpace));

	// set table
	m_table.clear();
	m_table.setTableSize(QSize(width, -1));
	configureTable();
	addItem( new QtExt::ReportFrameItemTable(&m_table, paintDevice, width, m_headingSpace));

	QtExt::ReportFrameBase::update(paintDevice, width);

}

unsigned int ReportFrameLongTable::numberOfSubFrames(QPaintDevice* paintDevice, double heightFirst, double heightRest) const {
	unsigned int tableCount = (unsigned int)m_table.fittingTableRows(paintDevice, heightFirst - m_headingHeight - 2*m_headingSpace - m_previousSpace, heightRest).size();
	return tableCount;
}

std::vector<QtExt::ReportFrameBase*> ReportFrameLongTable::subFrames(QPaintDevice* paintDevice, double heightFirst, double heightRest) {
	// int num = numberOfSubFrames(paintDevice, heightFirst, heightRest);
	std::vector<QtExt::Table*> subTables = m_table.fittingTables(paintDevice, heightFirst - m_headingHeight - 2*m_headingSpace - m_previousSpace, heightRest);

	// Q_ASSERT(num == subTables.size());
	// Q_ASSERT(num > 0);
	clearSubFrames();
	// An empty table yields no sub table at all; the heading still has to be printed, otherwise the chapter
	// loses its title. ReportFrameTablePart copes with a null table.
	QtExt::Table * firstTable = subTables.empty() ? nullptr : subTables.front();
	// only the first part continues the page the previous frame ended on, so only it carries the leading space
	m_currentSubFrames.push_back(new ReportFrameTablePart(m_report, m_textDocument, m_heading.clone(), firstTable, m_headingSpace, m_previousSpace));
	for(size_t i=1; i < subTables.size(); ++i) {
		m_currentSubFrames.push_back(new ReportFrameTablePart(m_report, m_textDocument, nullptr, subTables[i], m_headingSpace));
	}

	return m_currentSubFrames;
}


} // namespace QtExt {
