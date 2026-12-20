#include "QtExt_ReportFrameTablePart.h"
#include "QtExt_ReportStyle.h"

#include "QtExt_ReportFrameItemTable.h"
#include "QtExt_ReportFrameItemTextFrame.h"
#include "QtExt_TextFrame.h"
#include "QtExt_Table.h"


namespace QtExt {

ReportFrameTablePart::ReportFrameTablePart(QtExt::Report* report, QTextDocument* textDocument, QtExt::TextFrame* heading, QtExt::Table* table, qreal headingSpace, qreal spaceBefore) :
	QtExt::ReportFrameBase(report, textDocument),
	m_heading(heading),
	m_table(table),
	m_headingSpace(headingSpace),
	m_spaceBefore(spaceBefore)
{}

ReportFrameTablePart::~ReportFrameTablePart() {
	delete m_heading;
	delete m_table;
	delete m_note;
}

void ReportFrameTablePart::update(QPaintDevice* paintDevice, double width) {

	if(m_heading != nullptr) {
		// set heading text; the leading space belongs to whatever comes first in this part
		addItem( new QtExt::ReportFrameItemTextFrame(m_heading, paintDevice, width, m_headingSpace, m_spaceBefore));
	}

	if(m_table != nullptr)
		addItem( new QtExt::ReportFrameItemTable(m_table, paintDevice, width, m_headingSpace,
												 m_heading == nullptr ? m_spaceBefore : 0));

	if(m_note != nullptr)
		addItem(new QtExt::ReportFrameItemTextFrame(m_note, paintDevice, width), ReportStyle::BR_Note, paintDevice);

	QtExt::ReportFrameBase::update(paintDevice, width);
}

unsigned int ReportFrameTablePart::numberOfSubFrames(QPaintDevice* , double , double ) const {
	return 1;
}

std::vector<QtExt::ReportFrameBase*> ReportFrameTablePart::subFrames(QPaintDevice* , double , double ) {
	std::vector<QtExt::ReportFrameBase*> res;
	res.push_back(this);
	return res;
}

} // namespace QtExt {

