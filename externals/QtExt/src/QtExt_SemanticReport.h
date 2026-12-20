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

#ifndef QtExt_SemanticReportH
#define QtExt_SemanticReportH

#include <vector>

#include "QtExt_global.h"
#include "QtExt_ReportFrameItemBase.h"

namespace QtExt {

/*! Page geometry the semantic document was laid out for.
	All block geometries are expressed in device pixels of that layout, so an exporter needs this
	to convert them into physical units.
*/
struct SemanticPageLayout {
	double		m_pageWidthMM		= 210.0;	///< Sheet width in [mm].
	double		m_pageHeightMM		= 297.0;	///< Sheet height in [mm].
	double		m_marginLeftMM		= 15.0;		///< Left page margin in [mm].
	double		m_marginTopMM		= 15.0;		///< Top page margin in [mm].
	double		m_marginRightMM		= 15.0;		///< Right page margin in [mm].
	double		m_marginBottomMM	= 15.0;		///< Bottom page margin in [mm].
	bool		m_landscape			= false;	///< True for landscape orientation.
	double		m_resolutionDPI		= 96.0;		///< Resolution the block geometries are given in [dpi].

	/*! Factor converting a layout length in device pixels into typographic points. */
	double pointsPerDevicePixel() const { return 72.0/m_resolutionDPI; }

	/*! Printable width in [pt]. */
	double contentWidthPoints() const {
		return (m_pageWidthMM - m_marginLeftMM - m_marginRightMM)*72.0/25.4;
	}

	/*! Printable height in [pt]. */
	double contentHeightPoints() const {
		return (m_pageHeightMM - m_marginTopMM - m_marginBottomMM)*72.0/25.4;
	}
};

/*! Running page decoration (header or footer) of the printed report, for exporters that can place it. */
struct SemanticPageDecoration {
	bool		m_visible			= false;	///< If false the report prints no such decoration.
	QString		m_leftHtml;						///< Left cell content.
	QString		m_centerHtml;					///< Center cell content.
	QString		m_rightHtml;					///< Right cell content.
	QByteArray	m_logoPng;						///< Optional logo placed at the right edge.
	double		m_logoHeightMM		= 0;		///< Printed logo height in [mm].
	bool		m_showPageNumbers	= false;	///< If true "page x of y" belongs into the right cell.
	bool		m_skipOnFirstPage	= false;	///< If true the decoration is omitted on page 1.
	/*! Pattern of the page number text with %1 the page and %2 the page count; an exporter that has
		page fields of its own substitutes those, so the text is not handed over ready-made. */
	QString		m_pageNumberFormat;
	QColor		m_textColor;					///< Text colour; invalid keeps the document default.
	bool		m_bold				= false;	///< True if the decoration is set bold.
	double		m_fontScale			= 1.0;		///< Text size relative to the base font of the document.
	QColor		m_ruleColor;					///< Colour of the rule towards the page; invalid leaves it out.
	double		m_ruleWidthPt		= 0;		///< Width of that rule in [pt].
};

/*! Semantic representation of one exported report frame. */
struct QtExt_EXPORT SemanticFrame {
	int							m_frameType = -1;	///< Numeric frame type identifier.
	unsigned int				m_pageNumber = 0;	///< One-based page number in the rendered report.
	bool						m_startsNewPage = false;	///< True if the printed report forces a page break before.
	/*! True for the second and every further part of a frame the printed report split over pages - the rest
		of a long table above all. A format that paginates by itself continues the previous part instead. */
	bool						m_continuesPrevious = false;
	std::vector<SemanticBlock>	m_blocks;		///< Ordered semantic blocks belonging to the frame.
	/*! Title of the table of contents this frame prints; empty on every other frame. */
	QString						m_contentsTitle;
	/*! Entries of that table of contents, see SemanticContentsEntry.
		A format that indexes the document itself replaces the whole frame with a field of its own;
		everything the printed contents shows is in the blocks as well, for the formats that cannot. */
	std::vector<SemanticContentsEntry>	m_contentsEntries;
	/*! Colour the entries of that table of contents are printed in. */
	QColor						m_contentsColor;
};

/*! Semantic representation of a complete report for non-visual exports. */
struct QtExt_EXPORT SemanticDocument {
	std::vector<SemanticFrame>	m_frames;			///< Ordered list of exported report frames.
	SemanticPageLayout			m_pageLayout;		///< Page geometry the frames were laid out for.
	SemanticPageDecoration		m_header;			///< Running page header.
	SemanticPageDecoration		m_footer;			///< Running page footer.
	QFont						m_defaultFont;		///< Base font of the printed report.
	QString						m_defaultStyleSheet;	///< Default style sheet resolving heading colors.
	QString						m_title;			///< Document title.
};

} // namespace QtExt

#endif // QtExt_SemanticReportH
