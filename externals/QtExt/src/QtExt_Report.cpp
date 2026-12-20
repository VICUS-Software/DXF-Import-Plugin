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

#include "QtExt_Report.h"

#include <algorithm>
#include <utility>

#include <QPrinter>
#include <QPainter>
#include <QApplication>
//#include <QDebug>
#include <QAbstractTextDocumentLayout>
#include <QBuffer>
#include <QDebug>
#include <QDate>
#include <QPixmap>
#include <QPaintDevice>
#include <QTextStream>
#include <QMessageBox>
#include <QTextOption>
#include <QDebug>

#include "QtExt_Table.h"
#include "QtExt_TextFrame.h"
#include "QtExt_PainterSaver.h"
#include "QtExt_ReportSettingsBase.h"
#include "QtExt_ReportStyle.h"
#include "QtExt_Logger.h"

namespace QtExt {

Report::Report(ReportSettingsBase* reportSettings, int defaultFontSize) :
		m_textDocument(new QTextDocument),
		m_reportSettings(reportSettings),
		m_data(nullptr),
		m_textProperties( reportSettings->m_fontFamily, defaultFontSize, m_textDocument),
		m_scale(1.0),
		m_pageCount(0),
		m_showPageNumbers(false),
		m_headerFrame( this, m_textDocument),
		m_footerFrame( this, m_textDocument),
		m_fontFamily(reportSettings->m_fontFamily),
		m_demopix(":/Demo_quer.png")
{
	QTextOption topt = m_textDocument->defaultTextOption();
	topt.setWrapMode(QTextOption::WordWrap);
	m_textDocument->setDefaultTextOption(topt);
}

Report::~Report() {
	cleanFrameList();
	delete m_data;
}


void Report::setDocumentFont(QFont newFont){

	m_textDocument->setDefaultFont( newFont );
//#ifdef Q_OS_LINUX

//	QString css =
//			"body {"
//			"	font-family: Tahoma, Geneva, sans-serif;"
//			"	font-size: 11pt;"
//			"}"
//			"h1 { font-family:Times; font-weight:bold; font-size: large;}"
//			"h2 {"
//			"	font-size: 12pt;"
//			"	font-weight: bold;"
//			"}";
//#else
//	int fontSizePoints = newFont.pointSize();
//	QString css = QString("body { font-size:%1pt; }").arg(fontSizePoints);
//#endif
//	m_textDocument->setDefaultStyleSheet(css);

}


void Report::setHeaderFooterData(	const QString& registrationMessage,
							const QString& projectID,
							const QString& applicationName,
							const QPixmap& userLogo)
{

	m_headerFrame.setHeaderData( applicationName, registrationMessage, userLogo );
	m_footerFrame.setFooterData( projectID );

}

std::set<int> Report::frameKinds() const {
	std::set<int> res;
	for(const auto& frameInfo : m_reportFramesRegistered) {
		res.insert(frameInfo.first);
	}
	return res;
}

std::vector<ReportFrameBase*> Report::frameByKind(int kind) const {
	std::vector<ReportFrameBase*> res;
	for(auto it : m_reportFramesRegistered) {
		if(it.first == kind)
			res.push_back(it.second);
	}
	return res;
}


void Report::setupPageGeometry(QPrinter * printer) {
	const QPageLayout & layout = printer->pageLayout();
	m_pageMargins = layout.marginsPixels(printer->resolution());

	// The paint rect of the STANDARD mode, whatever mode the caller chose: the layout always works in the
	// printable area, while a full page printer reports the whole sheet. Asked from a copy of the layout
	// instead of subtracting the margins, so the rounding is Qt's own and a standard mode caller keeps the
	// numbers it had. print() moves the painter onto the printable area where the mode calls for it.
	QPageLayout printableLayout = layout;
	printableLayout.setMode(QPageLayout::StandardMode);

	m_effectivePageSize = printableLayout.paintRectPixels(printer->resolution()).size();
	// global scaling factor/resolution in pix/mm
	m_scale = m_effectivePageSize.width() / printableLayout.paintRect(QPageLayout::Millimeter).width();
}


void Report::print(QPrinter * printer, QFont normalFont, Notification *notificationHandler) {
	updateVisibility();

	// remember pointers to function parameters
	m_textDocument->documentLayout()->setPaintDevice(printer);
	setDocumentFont(normalFont);

	// Prepare the printing by calculating the necessary frame geometries
	setupPageGeometry(printer);

	// now calculate the frames and their location on the various pages
	layoutDocument(printer);

	QPainter p;
	bool res = p.begin(printer);
	if(!res) {
		QMessageBox::critical(nullptr, tr("Cannot print report."),tr("Creating paint device failed."));
		return;
	}

	// In full page mode the printer's origin is the paper corner. Every frame position was computed for the
	// printable area, so the painter is moved onto it here - and a frame that deliberately draws past it,
	// the band of the cover page, then lands on the sheet instead of outside the page rect, which
	// QPrintPreviewWidget renders at 29 % opacity.
	if (printer->pageLayout().mode() == QPageLayout::FullPageMode)
		p.translate(m_pageMargins.left(), m_pageMargins.top());

	p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform, true);
	// Do the actual printing

	// get print range from printer
	int startPage = printer->fromPage();
	int lastPage = printer->toPage();
	if (startPage == 0)
		startPage = 1;
	if (lastPage == 0)
		lastPage = m_pageCount;

#ifdef DRAW_DEBUG_FRAMES

	QPen framepen(Qt::red);
	framepen.setStyle(Qt::DashDotLine);
	p.setPen(framepen);
	p.drawRect(m_mainFrame);

	framepen.setColor(Qt::green);
	framepen.setStyle(Qt::DotLine);
	p.setPen(framepen);
	QRect pageRect(0,0, m_effectivePageSize.width(), m_effectivePageSize.height());
	p.drawRect(pageRect);

	p.setPen(Qt::black);
#endif //DRAW_DEBUG_FRAMES

	// print only selected pages
	for (int i=startPage; i<= lastPage; ++i) {
		paintPage(&p, i);
		if (i < lastPage)
			printer->newPage();

		if (notificationHandler != nullptr)
			notificationHandler->notify((double)i / (double)lastPage);
	}

	p.end();

}

void Report::printPage(QPaintDevice * paintDevice, unsigned int page, QFont normalFont) {
	// remember pointers to function parameters
	m_textDocument->documentLayout()->setPaintDevice(paintDevice);
	setDocumentFont(normalFont);

	// Prepare the printing by calculating the necessary frame geometries
	m_effectivePageSize = QSize(paintDevice->width(), paintDevice->height());

	// Calculate global scaling factor/resolution in pix/mm
	m_scale = m_effectivePageSize.width() / double(paintDevice->widthMM());  // in pixel/mm

	// a plain paint device has no margins of its own - what it offers IS the page
	m_pageMargins = QMarginsF();

	// now calculate the frames and their location on the various pages
	layoutDocument(paintDevice);

	QPainter p;
	p.begin(paintDevice);
	paintPage(&p, page);
	p.end();
}

SemanticDocument Report::semanticDocument(QPaintDevice * paintDevice, QFont normalFont) {
	// Rebuild frames from current report state before semantic collection.
	// Some frame update implementations append items, therefore export must
	// start from a fresh frame list to avoid duplicated content.
	cleanFrameList();
	setFrames();
	updateVisibility();

	m_textDocument->documentLayout()->setPaintDevice(paintDevice);
	setDocumentFont(normalFont);

	SemanticDocument doc;

	QPrinter * printer = dynamic_cast<QPrinter*>(paintDevice);
	if(printer != nullptr) {
		const QPageLayout & printerLayout = printer->pageLayout();
		setupPageGeometry(printer);

		// All block geometries below are in device pixels of this printer, so an exporter needs
		// its resolution and page geometry to convert them into physical units.
		const QSizeF fullPageMM = printerLayout.fullRect(QPageLayout::Millimeter).size();
		const QMarginsF marginsMM = printerLayout.margins(QPageLayout::Millimeter);
		doc.m_pageLayout.m_pageWidthMM = fullPageMM.width();
		doc.m_pageLayout.m_pageHeightMM = fullPageMM.height();
		doc.m_pageLayout.m_marginLeftMM = marginsMM.left();
		doc.m_pageLayout.m_marginTopMM = marginsMM.top();
		doc.m_pageLayout.m_marginRightMM = marginsMM.right();
		doc.m_pageLayout.m_marginBottomMM = marginsMM.bottom();
		doc.m_pageLayout.m_landscape = printerLayout.orientation() == QPageLayout::Landscape;
		doc.m_pageLayout.m_resolutionDPI = printer->resolution();
	}
	else {
		m_effectivePageSize = QSize(paintDevice->width(), paintDevice->height());
		m_scale = m_effectivePageSize.width() / double(paintDevice->widthMM());
		m_pageMargins = QMarginsF();
		doc.m_pageLayout.m_resolutionDPI = paintDevice->logicalDpiX();
	}

	// The frames build their exportable form while this is set: what a frame draws with the painter is not
	// necessarily what the semantic model can carry, see isSemanticExport().
	m_semanticExport = true;
	layoutDocument(paintDevice);
	m_semanticExport = false;

	doc.m_defaultFont = normalFont;
	doc.m_defaultStyleSheet = m_textDocument->defaultStyleSheet();

	// The running page decoration is not part of the frame list, so it has to be handed over
	// separately - an exporter that can place a header and a footer would otherwise lose the project
	// identification, the date and the page numbers the printed report carries on every page.
	// The rule of both is the band of the corporate accent the printed page carries, see
	// HeaderFrame::print(); a border width is given in pixels of a 96 dpi grid, the ODF wants points.
	const double ruleWidthPt = 0.75*ReportStyle::HEADER_FOOTER_RULE_WIDTH;

	doc.m_header.m_visible = !m_headerFrame.m_isHidden;
	doc.m_header.m_leftHtml = m_headerFrame.registrationMessage();
	// No application name: the printed header never shows it, HeaderFrame writes the header text over it.
	doc.m_header.m_skipOnFirstPage = m_reportSettings != nullptr && m_reportSettings->m_skipFooterOnFirstPage;
	// the header text is the report title in the corporate colour, the footer plain and one size down
	doc.m_header.m_textColor = ReportStyle::palette().m_primary;
	doc.m_header.m_bold = true;
	doc.m_header.m_ruleColor = ReportStyle::palette().m_accent;
	doc.m_header.m_ruleWidthPt = ruleWidthPt;
	if(!m_headerFrame.userLogo().isNull()) {
		QBuffer buffer(&doc.m_header.m_logoPng);
		if(buffer.open(QIODevice::WriteOnly))
			m_headerFrame.userLogo().save(&buffer, "PNG");
		doc.m_header.m_logoHeightMM = m_headerFrame.logoHeight();
	}

	doc.m_footer.m_visible = !m_footerFrame.m_isHidden;
	doc.m_footer.m_leftHtml = FooterFrame::currentDateText();
	doc.m_footer.m_centerHtml = m_footerFrame.projectID();
	doc.m_footer.m_showPageNumbers = m_showPageNumbers;
	doc.m_footer.m_pageNumberFormat = FooterFrame::pageNumberFormat();
	doc.m_footer.m_skipOnFirstPage = doc.m_header.m_skipOnFirstPage;
	// the printed footer sets its three cells in <small>, which is 0.8 of the body size
	doc.m_footer.m_fontScale = 0.8;
	doc.m_footer.m_ruleColor = ReportStyle::palette().m_accent;
	doc.m_footer.m_ruleWidthPt = ruleWidthPt;

	for(const FrameInfo & info : m_reportFramesInfos) {
		if(info.m_frame == nullptr || info.m_pageNumber == 0 || info.m_frame->m_isHidden)
			continue;
		SemanticFrame frame;
		frame.m_frameType = info.m_frameType;
		frame.m_pageNumber = info.m_pageNumber;
		frame.m_startsNewPage = info.m_frame->m_onNewPage;
		frame.m_continuesPrevious = info.m_continuation;
		frame.m_blocks = info.m_frame->semanticBlocks();
		// A frame that prints the table of contents also hands over the headings behind it: an exporter
		// that can index the document builds its own field from them, one that cannot prints the blocks.
		if(info.m_frame->isTableOfContents()) {
			frame.m_contentsTitle = info.m_frame->contentsTitle();
			frame.m_contentsColor = ReportStyle::palette().m_primary;
			frame.m_contentsEntries = info.m_frame->contentsEntries();
		}
		doc.m_frames.push_back(std::move(frame));
	}
	return doc;
}

size_t Report::currentFrameIndex() const {
	// the info of a frame is appended before its update() runs, so the last one is the frame being updated
	return m_reportFramesInfos.empty() ? 0 : m_reportFramesInfos.size() - 1;
}


int Report::currentFrameKind() const {
	// see currentFrameIndex(): the last info belongs to the frame being updated
	return m_reportFramesInfos.empty() ? 0 : m_reportFramesInfos.back().m_frameType;
}


size_t Report::currentItemCount() const {
	if (m_reportFramesInfos.empty() || m_reportFramesInfos.back().m_frame == nullptr)
		return 0;
	return m_reportFramesInfos.back().m_frame->itemCount();
}


unsigned int Report::framePage(size_t frameIndex) const {
	if (frameIndex >= m_reportFramesInfos.size())
		return 0;
	return m_reportFramesInfos[frameIndex].m_pageNumber;
}


unsigned int Report::frameKindPage(int frameKind) const {
	for (std::vector<FrameInfo>::const_iterator it = m_reportFramesInfos.begin();
		 it != m_reportFramesInfos.end(); ++it)
	{
		// a hidden frame is listed as well, but never laid out and stays on page 0
		if (it->m_frameType == frameKind && it->m_pageNumber > 0)
			return it->m_pageNumber;
	}
	return 0;
}


/*! Non breaking space between a heading number and its title: the two belong together and must not be
	separated by a line break. */
static const char * const NUMBER_GAP = "&nbsp;";


QString Report::numberedChapter(const QString & title) {
	// A chapter printed over several frames repeats its heading; the unchanged title tells it apart from
	// the next chapter, which keeps the numbers of a room or component chapter right as well - their
	// titles carry the name.
	if (title != m_currentChapterTitle) {
		++m_chapterCounter;
		m_sectionCounter = 0;
		m_subSectionCounter = 0;
		m_currentChapterTitle = title;
		m_passHeadings.push_back(HeadingEntry(1, QString::number(m_chapterCounter), title,
											  currentFrameIndex()));
	m_passHeadings.back().m_itemIndex = currentItemCount();
	}
	return QString::number(m_chapterCounter) + NUMBER_GAP + title;
}


QString Report::numberedSection(const QString & title) {
	// nothing to count it under - a section heading before the first chapter stays unnumbered
	if (m_chapterCounter == 0)
		return title;

	++m_sectionCounter;
	m_subSectionCounter = 0;
	const QString number = QString("%1.%2").arg(m_chapterCounter).arg(m_sectionCounter);
	m_passHeadings.push_back(HeadingEntry(2, number, title, currentFrameIndex()));
	m_passHeadings.back().m_itemIndex = currentItemCount();
	return number + NUMBER_GAP + title;
}


QString Report::numberedSubSection(const QString & title) {
	// one level below nothing: the entry becomes a section of the chapter instead
	if (m_sectionCounter == 0)
		return numberedSection(title);

	++m_subSectionCounter;
	const QString number = QString("%1.%2.%3").arg(m_chapterCounter).arg(m_sectionCounter)
							.arg(m_subSectionCounter);
	m_passHeadings.push_back(HeadingEntry(3, number, title, currentFrameIndex()));
	m_passHeadings.back().m_itemIndex = currentItemCount();
	return number + NUMBER_GAP + title;
}


void Report::layoutDocument(QPaintDevice * paintDevice) {
	// A table of contents lists what only exists once the chapters below it have been laid out: their
	// headings and the pages everything ended up on. It is laid out before them and therefore prints the
	// result of the pass before, which means the document has to be laid out until that result stops
	// changing. Three passes are what it takes from scratch: the first collects the headings, the second
	// lays the document out with the now complete list and yields the pages it leads to, the third confirms
	// them.
	const unsigned int MAX_PASSES = 3;
	for (unsigned int pass = 0; pass < MAX_PASSES; ++pass) {
		updateFrames(paintDevice);
		if (!m_headingsChanged)
			return;
	}
	// Not settled: a heading sitting exactly on a page boundary can move back and forth between two passes,
	// and looping on that would never end. The document is laid out and consistent in itself; only a page
	// number of the table of contents may be one off.
}


void Report::updateFrames(QPaintDevice* paintDevice) {

	m_textProperties.update(m_textDocument, paintDevice);

	// one pass over the frames starts here, so the heading numbers start over with it
	m_chapterCounter = 0;
	m_sectionCounter = 0;
	m_subSectionCounter = 0;
	m_currentChapterTitle.clear();
	m_passHeadings.clear();

	// calculate header and footer
	if( !m_headerFrame.m_isHidden) {
		m_headerFrame.update(paintDevice, m_effectivePageSize.width());
		m_headerRect = m_headerFrame.wholeFrameRect().toRect();
	}
	else {
		m_headerRect = QRect(0,0,0,0);
	}

	if( !m_footerFrame.m_isHidden) {
		m_footerFrame.update(paintDevice, m_effectivePageSize.width());
		m_footerRect = m_footerFrame.wholeFrameRect().toRect();
	}
	else {
		m_footerRect = QRect(0,m_effectivePageSize.height(),0,0);
	}



	// calculate page frame excluding header and footer
	QRect mainFrame = QRect(0, m_headerRect.height(),
						 m_effectivePageSize.width(),
						 m_effectivePageSize.height() - m_footerRect.height() - m_headerRect.height());

	// calculate remaining frames
	QRect currentFrame = mainFrame;
	unsigned int currentPage = 1; // we start on page 1

	// list must be created from this function
	m_reportFramesInfos.clear();

	// For every frame we follow these steps:
	// 1. estimate required size (height) of frame
	// 2. check if frame still fits into remaining space on current page
	//    if not, start a new page
	// 3. store frame geometry and reduce m_remainingFrame accordingly.

	// to change the order of frames appearing in the report, change the order
	// of the enumeration values in ReportFrame
	for (unsigned int i=0; i<m_reportFramesRegistered.size(); ++i) {


		m_reportFramesInfos.push_back(m_reportFramesRegistered[i]);
		QtExt::ReportFrameBase* frame = m_reportFramesRegistered[i].second;
		if (frame->m_isHidden ){
			continue;
		}


		frame->update(paintDevice, m_effectivePageSize.width());

		if(frame->m_onNewPage) {
			++currentPage;
			currentFrame = mainFrame; // reset frame to full content frame
		}

		// A frame that begins a page prints its first item against the page header, so the distance that
		// item carries to set itself apart from what stood above it has nothing to separate any more - and
		// would give the page a different top margin than the one before it.
		if(currentFrame.height() == mainFrame.height())
			frame->dropLeadingSpace();

		double h = frame->wholeFrameRect().height();
		double restHeight = currentFrame.height();
		double mainHeight = mainFrame.height();

		if (restHeight < h) {
			unsigned int subFrameNumber = frame->numberOfSubFrames(paintDevice, currentFrame.height(), mainFrame.height());
			// frame is not divisible
			if(subFrameNumber == 1) {
				if(restHeight < mainHeight) {
					++currentPage;
					currentFrame = mainFrame; // reset frame to full content frame
					restHeight = mainHeight;
					frame->dropLeadingSpace();	// it begins the new page, see above
				}
				else {
					// frame is too high and not divisible - what to do?
				}
				setCurrentFrameInfo(m_reportFramesInfos.back(), currentFrame, currentPage);
			}
			// frame is divisible
			else {
				std::vector<ReportFrameBase*> subFrames = frame->subFrames(paintDevice, currentFrame.height(), mainFrame.height());
				Q_ASSERT(!subFrames.empty());
				for(auto subFrame : subFrames) {
					subFrame->update(paintDevice, m_effectivePageSize.width());
				}

				// headings printed further down the frame belong to the part holding their item
				const size_t splitIndex = m_reportFramesInfos.size() - 1;
				for (HeadingEntry & h : m_passHeadings) {
					if (h.m_frameIndex != splitIndex)
						continue;
					size_t itemsBefore = 0;
					for (size_t si = 0; si < subFrames.size(); ++si) {
						itemsBefore += subFrames[si]->itemCount();
						if (h.m_itemIndex < itemsBefore || si + 1 == subFrames.size()) {
							h.m_frameIndex = splitIndex + si;
							break;
						}
					}
				}

				m_reportFramesInfos.back().m_frame = subFrames.front();
				// The parts rebuild their items from the heading, so a leading space dropped on the frame
				// they came from is back on this one. Where this part begins the page it has to go again,
				// or a split table starts lower than an unsplit one on the same kind of page.
				if(currentFrame.height() == mainFrame.height())
					m_reportFramesInfos.back().m_frame->dropLeadingSpace();
				h = m_reportFramesInfos.back().m_frame->wholeFrameRect().height();
				if(restHeight < h) {
					++currentPage;
					currentFrame = mainFrame; // reset frame to full content frame
					restHeight = mainHeight;
					m_reportFramesInfos.back().m_frame->dropLeadingSpace();	// it begins the new page
				}
				setCurrentFrameInfo(m_reportFramesInfos.back(), currentFrame, currentPage);
				for(size_t si=1; si<subFrames.size(); ++si) {
					++currentPage;
					currentFrame = mainFrame; // reset frame to full content frame
					subFrames[si]->dropLeadingSpace();	// every further part begins a page of its own
					m_reportFramesInfos.push_back(FrameInfo());
					m_reportFramesInfos.back().m_frame = subFrames[si];
					m_reportFramesInfos.back().m_frameType = m_reportFramesRegistered[i].first;
					m_reportFramesInfos.back().m_continuation = true;
					setCurrentFrameInfo(m_reportFramesInfos.back(), currentFrame, currentPage);
				}
			}
		}
		else {
			setCurrentFrameInfo(m_reportFramesInfos.back(), currentFrame, currentPage);
		}

		// notify others
		emit progress(i+1);

	}
	m_pageCount = currentPage;

	// The pages are only known now: the frame infos are filled while the pass walks the document. What the
	// table of contents printed came from the pass before, so the two lists decide whether another one is due.
	for (std::vector<HeadingEntry>::iterator it = m_passHeadings.begin(); it != m_passHeadings.end(); ++it)
		it->m_page = framePage(it->m_frameIndex);
	m_headingsChanged = (m_passHeadings != m_headings);
	m_headings = m_passHeadings;
}

void Report::registerFrame( QtExt::ReportFrameBase* newFrame, int frameKind ){
	Q_ASSERT(newFrame != nullptr);

	// allocate memories for a new added frame
	newFrame->m_isHidden = !m_reportSettings->hasFrameId(frameKind);
	newFrame->setDrawItemRect(m_drawItemRect);
	m_reportFramesRegistered.push_back( std::pair<int, QtExt::ReportFrameBase*>(frameKind, newFrame) );
//	m_reportFramesInfos.push_back( FrameInfo() );

}

std::vector<QtExt::ReportFrameBase*> Report::framesbyType(int type) {
	std::vector<QtExt::ReportFrameBase*> res;
	for( const auto& ft : m_reportFramesRegistered) {
		if(ft.first == type)
			res.push_back(ft.second);
	}
	return res;
}


void Report::cleanFrameList() {
	for(auto it = m_reportFramesRegistered.begin(); it!=m_reportFramesRegistered.end(); ++it) {
		delete it->second;
	}
	m_reportFramesRegistered.clear();
	m_reportFramesInfos.clear();
}


void Report::paintPage(QPainter * p, unsigned int page) {

//	const char * const FUNC_ID = "[Report::paintPage]";

	bool skipFirstPage = m_reportSettings->m_skipFooterOnFirstPage && page == 1;
	bool drawHeader = !m_headerFrame.m_isHidden && !skipFirstPage;
	bool drawFooter = !m_footerFrame.m_isHidden && !skipFirstPage;

	if (drawHeader) {
		m_headerFrame.print(p, m_headerRect);
	}

	if (drawFooter) {
		m_footerFrame.setPage(page);
		m_footerFrame.print(p, m_footerRect);
	}

	// loop over all frames
	for (size_t i=0, endI = m_reportFramesInfos.size(); i<endI; ++i) {

		// skip frames that are not on this page
		if (m_reportFramesInfos[i].m_pageNumber != page)
			continue;

//		Q_ASSERT_X( m_reports[i], FUNC_ID, "The frame must exist.");

		// skip hidden frames
		if (m_reportFramesInfos[i].m_frame->m_isHidden)
			continue;

#ifdef DRAW_DEBUG_FRAMES
		// debug printing of frames
		QPen framepen(Qt::blue);
		framepen.setStyle(Qt::DashDotLine);
		p->setPen(framepen);
		p->drawRect(m_frames[i]);
#endif // DRAW_DEBUG_FRAMES

		m_reportFramesInfos[i].m_frame->print(p, m_reportFramesInfos[i].m_rect);

		emit progress(i + m_reportFramesInfos.size() + 1);
	}

#ifdef TYPE_DEMO
	QRect demoframe = QRect(0, m_headerRect.height(),
						 m_effectivePageSize.width(),
						 m_effectivePageSize.height() - m_footerRect.height() - m_headerRect.height());
	qreal opacity = p->opacity();
	p->setOpacity(0.5);
	p->drawPixmap(demoframe, m_demopix, m_demopix.rect());
	p->setOpacity(opacity);
#endif
}

void Report::setHeaderVisible(bool visible) {
	m_headerFrame.m_isHidden = !visible;
}

void Report::setFooterVisible(bool visible) {
	m_footerFrame.m_isHidden = !visible;
}

void Report::setFrameVisibility(QtExt::ReportFrameBase* frame, bool visible) {
	for(auto it=m_reportFramesRegistered.begin(); it!=m_reportFramesRegistered.end(); ++it) {
		if(it->second == frame) {
			it->second->m_isHidden = !visible;
			break;
		}
	}
}

void Report::setFrameVisibility(const std::set<int>& frameKinds, bool visible) {
	for(auto it = m_reportFramesRegistered.begin(); it!=m_reportFramesRegistered.end(); ++it) {
		auto fit = frameKinds.find(it->first);
		if(fit != frameKinds.end())
			it->second->m_isHidden = !visible;
	}
}

void Report::setFramesVisibility(int type) {
	bool visible = m_reportSettings->hasFrameId(type);
	bool mainVisible = visible;
	std::vector<QtExt::ReportFrameBase*> vect = framesbyType(type);
//	Q_ASSERT(!vect.empty());

	if(vect.size() == 1) {
		setFrameVisibility(vect.front(), visible);
	}
	else {
		for(const auto& it : vect) {
			visible = hasSpecialVisibility(it, type, mainVisible);
			setFrameVisibility(it, visible);
			visible = mainVisible;
		}
	}
}

void Report::updateVisibility() {

	setHeaderVisible(m_reportSettings->hasFrameId(ReportSettingsBase::ReportHeader));
	setFooterVisible(m_reportSettings->hasFrameId(ReportSettingsBase::ReportFooter));
	setShowPageNumbers(m_reportSettings->m_showPageNumbers);
	int typeNumber = m_reportSettings->frameTypeNumber();
	if(typeNumber > 0) {
		for(int i=2; i<typeNumber+2; ++i)
			setFramesVisibility(i);
	}
	else {
		for(auto& fr : m_reportFramesRegistered) {
			fr.second->m_isHidden = false;
		}
	}
}

void Report::setShowPageNumbers(bool enabled) {
	m_showPageNumbers = enabled;
}

void Report::setCurrentFrameInfo(FrameInfo& frameInfo, QRect& currentFrame, int currentPage) {
	int y = currentFrame.top();
	int h = frameInfo.m_frame->wholeFrameRect().height();
	frameInfo.m_rect = QRect(0, y, m_effectivePageSize.width(), h);
	currentFrame.setTop(y + h);
	frameInfo.m_pageNumber = currentPage;
}

bool Report::drawItemRect() const {
	return m_drawItemRect;
}

void Report::setDrawItemRect(bool newDrawItemRect) {
	m_drawItemRect = newDrawItemRect;
	m_headerFrame.setDrawItemRect(newDrawItemRect);
	m_footerFrame.setDrawItemRect(newDrawItemRect);
	for(auto& fi : m_reportFramesInfos) {
		fi.m_frame->setDrawItemRect(newDrawItemRect);
	}
}

void Report::setLogfile(const std::string& logfile) {
	m_logfile = logfile;
	Logger::instance().set(m_logfile);
}


} // namespace QtExt {
