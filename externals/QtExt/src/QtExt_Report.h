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

#ifndef QtExt_ReportH
#define QtExt_ReportH

#include <QObject>
#include <QSize>
#include <QRect>
#include <QFont>
//#include <QLabel>

#include <vector>
#include <set>

#include <IBK_NotificationHandler.h>

#include "QtExt_global.h"
#include "QtExt_PdfOutline.h"
#include "QtExt_ReportFrameBase.h"
#include "QtExt_SemanticReport.h"
#include "QtExt_HeaderFrame.h"
#include "QtExt_FooterFrame.h"
#include "QtExt_TextProperties.h"

class QWidget;
class QPrinter;
class QPainter;
class QTextDocument;
class QPaintDevice;

namespace QtExt {

class ReportSettingsBase;

/*! Base class for report-specific data bundles passed into Report::set(). */
struct QtExt_EXPORT ReportData {
	/*! Virtual destructor. */
	virtual ~ReportData() {}
};

/*! Convenience report data bundle with one payload object. */
template< class T>
struct QtExt_EXPORT ReportData1 : public ReportData {
	/*! Constructor.
		\param m1 First payload object.
	*/
	ReportData1(T* m1) :
		m_1(m1)
	{}

	T* m_1;	///< First payload object.
};

/*! Convenience report data bundle with two payload objects. */
template< class T, class U>
struct QtExt_EXPORT ReportData2 : public ReportData {
	/*! Constructor.
		\param m1 First payload object.
		\param m2 Second payload object.
	*/
	ReportData2(T* m1, U* m2) :
		m_1(m1),
		m_2(m2)
	{}

	T* m_1;	///< First payload object.
	U* m_2;	///< Second payload object.
};

/*! Convenience report data bundle with three payload objects. */
template< class T, class U, class V>
struct QtExt_EXPORT ReportData3 : public ReportData {
	/*! Constructor.
		\param m1 First payload object.
		\param m2 Second payload object.
		\param m3 Third payload object.
	*/
	ReportData3(T* m1, U* m2 = nullptr, V* m3 = nullptr) :
		m_1(m1),
		m_2(m2),
		m_3(m3)
	{}

	T* m_1;	///< First payload object.
	U* m_2;	///< Second payload object.
	V* m_3;	///< Third payload object.
};


template< class T, class U, class V, class W>
struct QtExt_EXPORT ReportData4 : public ReportData {
	ReportData4(T* m1, U* m2 = nullptr, V* m3 = nullptr, W* m4 = nullptr) :
		m_1(m1),
		m_2(m2),
		m_3(m3),
		m_4(m4)
	{}

	T* m_1;
	U* m_2;
	V* m_3;
	W* m_4;
};


class QtExt_EXPORT Notification : public IBK::NotificationHandler {
public:
	bool	m_aborted = false;
};

class QtExt_EXPORT Report : public QObject
{
	Q_OBJECT
	Q_DISABLE_COPY(Report)
public:
	/*! Constructor takes a reference to the calculation data object
		to be used for printing the report.
		\param reportSettings Report settings object used for visibility and font configuration.
		\param defaultFontSize Default body font size in points.
	*/
	explicit Report(ReportSettingsBase* reportSettings, int defaultFontSize = 11);

	/*! Destructor.
		Deletes all frames.
	*/
	~Report();

	/*! Transfers the report data to be shown in the report.
		\param data Report-specific data bundle.
	*/
	virtual void set(ReportData* data) = 0;

	/*! Function to print the complete report onto a printer.
		All geometrical information needed is taken from the printer object.
		It is necessary to call Report::set at least once before printing in order to set all relevant informations.
	*/
	virtual void print(QPrinter * printer, QFont normalFont, Notification *notify = nullptr);

	/*! Prints the page with the given page number.
		\param paintDevice Target paint device.
		\param page One-based page number in the valid range `1 <= page <= m_pageCount`.
		\param normalFont Font used for normal text rendering.
	*/
	void printPage(QPaintDevice * paintDevice, unsigned int page, QFont normalFont);

	/*! Sets the default document font used for body text.
		\param newFont New default font.
	*/
	void setDocumentFont(QFont newFont);

	/*! Sets header and footer texts.
		\param registrationMessage Registration message shown in the report.
		\param projectID Project identifier shown in the report.
		\param applicationName Application name shown in the report.
		\param userLogo Optional user logo shown in the report.
	*/
	void setHeaderFooterData(	const QString& registrationMessage,
								const QString& projectID,
								const QString& applicationName,
								const QPixmap& userLogo);

	/*! Sets the height of the user logo in the page header in [mm], see HeaderFrame::setLogoHeight().
		The header strip grows with the logo, so a taller logo shortens the text area of every page.
	*/
	void setHeaderLogoHeight(double heightMM) { m_headerFrame.setLogoHeight(heightMM); }

	/*! Return a set of all existing frame kinds.*/
	std::set<int> frameKinds() const;

	/*! Return the frames of the given kind or an empty vector in case of frame of given kind doesn't exist.*/
	std::vector<ReportFrameBase*> frameByKind(int kind) const;

	/*! Return a pointer to the internal report settings object.*/
	ReportSettingsBase* reportSettings() const {
		return m_reportSettings;
	}

	/*! Returns the text document the frames render their text and tables with.
		\return Global text document of the report.
	*/
	const QTextDocument* textDocument() const {
		return m_textDocument;
	}

	/*! Creates an ordered semantic representation of the report
		for non-visual exports (e.g. AsciiDoc).
	*/
	SemanticDocument semanticDocument(QPaintDevice * paintDevice, QFont normalFont);

	// this needs to be done to have proper init lists for constructor
protected:
	/*! Global text document. For shared use in tables and textFrames.*/
	QTextDocument*					m_textDocument;

	/*! Pointer to the report settings (can be derived class).*/
	ReportSettingsBase*				m_reportSettings;

	/*! Data for report frames to show.*/
	ReportData*						m_data;

public:
	/*! Globally defined text properties for the whole report. */
	TextProperties					m_textProperties;

	/*! Global scale factor in pixel/mm (mainly used for diagrams).*/
	double							m_scale;

	/*! The size available for printing on each page.*/
	QSize							m_effectivePageSize;

	/*! Page margins in device pixels; zero where the paint device has none of its own.
		The layout does not need them - it works inside the printable area - but a frame that deliberately
		draws past it does, and only the caller of print() knows what it set on the printer.
	*/
	QMarginsF						m_pageMargins;

	/*! Height of the printable area of one page in device pixels, header and footer excluded.
		Valid while the frames are updated: header and footer are laid out before them. A frame uses this to
		size an item to the page, e.g. a figure that should fill the sheet it starts. */
	int mainFrameHeight() const {
		return m_effectivePageSize.height() - m_headerRect.height() - m_footerRect.height();
	}

	/*! Height of the footer strip reserved on every page in device pixels.
		A frame that knows the footer is not drawn on its page - the cover, see
		ReportSettingsBase::m_skipFooterOnFirstPage - adds it back to mainFrameHeight(). */
	int footerHeight() const { return m_footerRect.height(); }

	/*! True while semanticDocument() lays the frames out.
		A frame whose printed form relies on something the semantic model cannot carry - the cover page,
		whose white title needs the band behind it - builds its plain form instead.
	*/
	bool isSemanticExport() const { return m_semanticExport; }

	/*! Layout position of the frame updateFrames() is currently working on, 0 based.

		Only meaningful from inside the update() of a frame or of something it calls: a frame that wants to
		know later which page it ended up on remembers this index and asks framePage() with it once the pass
		is through - a table of contents printing page numbers does exactly that.
	*/
	size_t currentFrameIndex() const;

	/*! Kind the frame updateFrames() is currently working on was registered with, see registerFrame();
		0 outside a pass. Only meaningful where currentFrameIndex() is. */
	int currentFrameKind() const;

	/*! Page the frame at layout position \a frameIndex was laid out on, 1 based.
		Zero while the pass has not reached that frame and for an index out of range. A frame split over
		several pages reports the page it starts on.
	*/
	unsigned int framePage(size_t frameIndex) const;
	/*! Items the frame being updated holds so far, see HeadingEntry::m_itemIndex. */
	size_t currentItemCount() const;

	/*! Page the first laid out frame registered under \a frameKind is on, 1 based; hidden frames are skipped.
		Zero where the document prints no frame of that kind. That is the page a chapter starts on.
	*/
	unsigned int frameKindPage(int frameKind) const;

	/*! One numbered heading of the document as the last completed layout pass recorded it. */
	struct HeadingEntry {
		HeadingEntry(unsigned int level, const QString & number, const QString & title, size_t frameIndex) :
			m_level(level),
			m_number(number),
			m_title(title),
			m_frameIndex(frameIndex)
		{}

		/*! Needed by the comparison that decides whether another layout pass is due. The frame index is
			left out on purpose: it is bookkeeping of the pass, not printed content. */
		bool operator==(const HeadingEntry & other) const {
			return m_level == other.m_level && m_number == other.m_number &&
				   m_title == other.m_title && m_page == other.m_page;
		}

		/*! 1 for a chapter, 2 for a section of it, 3 for a subsection. */
		unsigned int		m_level;
		/*! "2" for a chapter, "2.3" for a section, "2.3.1" for a subsection. */
		QString				m_number;
		/*! Title without its number. */
		QString				m_title;
		/*! Layout position of the frame that printed the heading; resolved into m_page after the pass. */
		size_t				m_frameIndex;
		/*! Page the heading was printed on, 1 based; zero while it is not known yet. */
		unsigned int		m_page = 0;
		/*! Index of the item of its frame that prints the heading: the item added right after the numbering
			call. A frame split over pages moves the heading to the part holding this item. */
		size_t				m_itemIndex = 0;
	};

	/*! Chapter heading text: the number of the chapter, a non breaking space and \a title.

		The chapters are numbered in the order they are laid out, so this must be called exactly where a
		chapter heading is really emitted. A chapter continued in a further frame repeats its heading and
		therefore its title: an unchanged title keeps the number and does not open a new chapter.
	*/
	QString numberedChapter(const QString & title);

	/*! Section heading text: the number of the next section of the current chapter, a non breaking space
		and \a title, e.g. "2.3 Room overview".

		A section before the first chapter carries no number - there is nothing to count it under.
	*/
	QString numberedSection(const QString & title);

	/*! Subsection heading text: the number of the next subsection of the current section, e.g.
		"2.3.1 Outside wall 24 cm".

		A subsection before the first section of a chapter becomes a section: an entry one level below
		nothing would carry a number the document cannot explain.
	*/
	QString numberedSubSection(const QString & title);

	/*! The headings of the document in printed order, as the last completed layout pass produced them.

		What a table of contents lists. It is laid out before the chapters below it and therefore prints the
		result of the pass before; layoutDocument() repeats the pass until that result stops changing.
		Empty before the first pass and for a report whose frames do not number their headings.
	*/
	const std::vector<HeadingEntry> & headings() const { return m_headings; }

	/*! Document properties written into an exported PDF together with the bookmarks, see addPdfOutline().
		Empty by default, a report fills in what it knows about itself.
	*/
	virtual PdfDocumentInfo pdfDocumentInfo() const { return PdfDocumentInfo(); }

	/*! Lays the document out until the heading list stops changing.

		The entry point of every layout: print(), printPage() and semanticDocument() go through here. A
		document whose frames number no headings settles after the first pass, so a report that does not use
		the numbering pays nothing for it.
	*/
	void layoutDocument(QPaintDevice * paintDevice);

	/*! Total number of pages as calculated by calculateFrames().*/
	unsigned int					m_pageCount;

	bool							m_showPageNumbers;		///< If true page numbers will be shown in footer.

	/*! Set a logfile. Logging is enabled if the logfilename is not empty.*/
	void setLogfile(const std::string& newLogfile);

	/*! Returns whether item rectangles are visualized.
		\return True if item rectangles are drawn.
	*/
	bool drawItemRect() const;

	/*! Enables or disables visualization of item rectangles.
		\param newDrawItemRect New visualization state.
	*/
	void setDrawItemRect(bool newDrawItemRect);

signals:
	/*! Send current progress state.
		Maximum is FrameCount * 2.
	*/
	void progress(size_t) const;

public slots:


protected:
	/*! Adds a new frame to the report.
		\param newFrame Frame instance. Ownership is transferred to Report.
		\param frameKind Numeric frame kind identifier.
	*/
	virtual void registerFrame( QtExt::ReportFrameBase* newFrame, int frameKind = 0);

	/*! Adds a new frame to the report.
		\param newFrame Frame instance. Ownership is transferred to Report.
		\param frameKind Typed frame kind identifier.
	*/
	template<typename T>
	inline void registerFrame( QtExt::ReportFrameBase* newFrame, const T& frameKind = T()) {
		registerFrame(newFrame, static_cast<int>(frameKind));
	}

	/*! Overwrite this function in derived class.
		Function set all frames to be shown with their parameter.*/
	virtual void setFrames() = 0;

	/*! Returns all frames with the given type.
		\param type Numeric frame type identifier.
		\return List of frames with matching type.
	*/
	std::vector<QtExt::ReportFrameBase*> framesbyType(int type);

	/*! Clean the current frame list and delete all frames.*/
	void cleanFrameList();

	/*! Paints the given page onto the supplied painter.
		\param p Painter used for output.
		\param page One-based page number in the valid range `1 <= page <= m_pageCount`.
	*/
	void paintPage(QPainter * p, unsigned int page);

	/*! Calculates the sizes and locations of the individual frames
		that make up the report.
		Setting visibilty of individual frames should be done before.
		e.g. in a overloaded update function in  a derived class.

		This is ONE pass over the frames in document order: every visible frame gets exactly one update()
		call, hidden ones are skipped, and a frame split over pages reuses the heading built here. The
		heading numbers start over with every pass, see numberedChapter().

		Callers go through layoutDocument(), which repeats the pass until the table of contents has settled;
		a derived report that carries state of its own per pass resets it by overriding this function.
	*/
	virtual void updateFrames(QPaintDevice* paintDevice);

	/*! Set visibility of header.
		\param visible If true header is visible.
	*/
	void setHeaderVisible(bool visible);

	/*! Set visibility of footer.
		\param visible If true footer is visible.
	*/
	void setFooterVisible(bool visible);

	/*! Set visibility of the given frame.
		\param frame Pointer to frame.
		\param visible If true footer is visible.
	*/
	void setFrameVisibility(QtExt::ReportFrameBase* frame, bool visible);

	/*! Set visibility of all frames with the given frame kind.
		\param frameKinds set of frame kinds.
		\param visible If true the frames are visible.
	*/
	void setFrameVisibility(const std::set<int>& frameKinds, bool visible);

	/*! Set visibility for frames of given frame type according report settings.
		\param type Report frame type (see ReportSettings).
	*/
	void setFramesVisibility(int type);

	/*! Returns visibility of a frame with the given type based on derived report settings.
		\param frame Frame instance to inspect.
		\param frameType Numeric frame type identifier.
		\param visible Current visibility state before special handling.
		\return Effective visibility state.
	*/
	virtual bool hasSpecialVisibility(ReportFrameBase* , int , bool ) {
		return true;
	}

	/*! Updates the visibilty flags of all frames according report settings.*/
	void updateVisibility();

	/*! Set if page numbers should be shown.*/
	void setShowPageNumbers(bool enabled);

private:
	struct FrameInfo {
		FrameInfo(ReportFrameBase* frame = nullptr, int type = -1) :
			m_rect(QRect(0,0,0,0)),
			m_pageNumber(0),
			m_frame(frame),
			m_frameType(type)
		{}
		FrameInfo(std::pair<int, ReportFrameBase*> frameType) :
			m_rect(QRect(0,0,0,0)),
			m_pageNumber(0),
			m_frame(frameType.second),
			m_frameType(frameType.first)
		{}
		QRect				m_rect;
		unsigned int		m_pageNumber;
		ReportFrameBase*	m_frame;
		int					m_frameType;
		/*! True for a further part of a frame split over pages, false for the first one. */
		bool				m_continuation = false;
	};

	void setCurrentFrameInfo(FrameInfo& frameInfo, QRect& currentFrame, int currentPage);

	/*! Fills m_effectivePageSize, m_scale and m_pageMargins from the page layout of \a printer.

		The report always lays out inside the printable area. In full page mode paintRect is the whole
		sheet, so the margins are taken out here and print() moves the painter onto the printable area; a
		caller that leaves the printer in the standard mode gets exactly what it got before.
	*/
	void setupPageGeometry(QPrinter * printer);

	/*! One common header for all sub frames */
	HeaderFrame						m_headerFrame;

	/*! One common footer for all sub frames */
	FooterFrame						m_footerFrame;

	/// The font family to be used for the report.
	QString							m_fontFamily;

	/*! Frame rects of printing elements.*/
	std::vector< FrameInfo >		m_reportFramesInfos;

	/*! Headings collected by the pass currently running; published into m_headings at its end. */
	std::vector<HeadingEntry>		m_passHeadings;

	/*! Headings of the last completed layout pass, see headings(). */
	std::vector<HeadingEntry>		m_headings;

	/*! True when the last pass produced a different heading list than the one before it. */
	bool							m_headingsChanged = false;

	/*! Number of chapters numbered so far in the running pass. */
	unsigned int					m_chapterCounter = 0;

	/*! Number of sections numbered so far in the current chapter. */
	unsigned int					m_sectionCounter = 0;

	/*! Number of subsections numbered so far in the current section. */
	unsigned int					m_subSectionCounter = 0;

	/*! Title of the chapter being numbered, so that a chapter continued in a further frame keeps its
		number. */
	QString							m_currentChapterTitle;

	/*! Frame rect of header.*/
	QRect							m_headerRect;

	/*! Frame rect of footer.*/
	QRect							m_footerRect;

	/*! Set by semanticDocument() around its layout pass, see isSemanticExport(). */
	bool							m_semanticExport = false;

	/*! Pixmap with demo logo.*/
	QPixmap							m_demopix;

	/*! Contains the list of pointers for all report frames registered to this report. */
	std::vector< std::pair<int, ReportFrameBase*> > m_reportFramesRegistered;

	/*! Contains the list of pointers for all report frames registered to this report. */
	std::string						m_logfile;

	/*! If true a rect will be drawn around of each report item.
		It can be useful for debugging purposes.
	*/
	bool							m_drawItemRect = false;

	friend class ReportPreview;
};

} // namespace QtExt {

/*! @file QtExt_Report.h
	@brief Contains the base class for reports.
*/


#endif // QtExt_ReportH
