#ifndef ReportSettingsBaseH
#define ReportSettingsBaseH

#include <set>
#include <QFont>

#include "QtExt_global.h"
#include "QtExt_ReportUtilities.h"

class QSettings;

namespace QtExt {

/*! Base class for persistent report preview and print settings. */
class QtExt_EXPORT ReportSettingsBase
{
public:
	/*! Built-in frame identifiers available in all reports. */
	enum BaseItems {
		ReportHeader = 0,	///< Report header frame.
		ReportFooter = 1	///< Report footer frame.
	};

	/*! Constructor. */
	ReportSettingsBase();

	/*! Destructor. */
	virtual ~ReportSettingsBase() = default;

	/*! Reads the report settings from the registry/system config.*/
	virtual void readSettings(QSettings & settings);

	/*! Stores the reprot settings in the registry/system config.*/
	virtual void writeSettings(QSettings & settings) const;

	/*! Returns true if the given frame id is in the internal frame list.
		\param id Frame identifier to check.
		\return True if the frame is enabled.
	*/
	bool hasFrameId(int id);

	/*! Should return the number of possible frame types additionally to header and footer.
		Function must be reimplemented in derived class.
	*/
	virtual int frameTypeNumber() const {
		return 0;
	}

	/*! Set with frames that can be shown in the report.*/
	std::set<int>			m_frames;	///< Set of enabled frame identifiers.

	/*! Saves state of checkbox page numbers*/
	bool					m_showPageNumbers;	///< If true page numbers are shown.

	/*! Defines the global font family to be used for diagram and report.*/
	QString					m_fontFamily;	///< Global font family used for diagram and report.

	/*! Default font for report.*/
	QFont					m_defaultFont;	///< Default report font.

	/*! Default font size in points for report.*/
	int						m_defaultFontPointSize;	///< Default report font size in points.

	/*! Text format used for main header.*/
	QtExt::FormatTags		m_mainHeaderTextFormat;	///< Text format used for the main header.

	qreal					m_outerTableFrameWidth;	///< Pen width for outer table frame line.

	qreal					m_innerTableFrameWidth;	///< Pen width for inner table frame line.

	/*! Start for additional frame ids used by derived classes. */
	static const int		m_frameIdStart = 2;

	/*! If true, header and footer are not drawn on the first page. */
	bool					m_skipFooterOnFirstPage = true;

};

} // end namespace

#endif // ReportSettingsBaseH
