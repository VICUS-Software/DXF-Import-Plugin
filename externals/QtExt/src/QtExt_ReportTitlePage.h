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

#ifndef QtExt_ReportTitlePageH
#define QtExt_ReportTitlePageH

#include "QtExt_global.h"

#include <QPixmap>
#include <QString>
#include <QStringList>

#include <utility>
#include <vector>

class QPaintDevice;

namespace QtExt {

class Report;
class ReportFrameBase;
class TextFrame;

/*! What the standard cover page of a report shows.

	The pixmaps are NOT owned here: ReportFrameItemImage keeps a plain pointer to them, so both must outlive
	the frame they are built into - a member of the title page frame, not a local.
*/
struct QtExt_EXPORT TitlePageContent {
	/*! State of the result a check reports on its cover. */
	enum ResultState {
		RS_None,			///< No result line, the report is no check.
		RS_Passed,			///< Requirement met.
		RS_Failed,			///< Requirement not met.
		RS_Preliminary		///< Result not final yet, e.g. data missing.
	};

	/*! Adds a fact to the grid at the foot of the cover; a fact without value is left out. Plain text. */
	void addFact(const QString & label, const QString & value) {
		if (!value.trimmed().isEmpty())
			m_facts.push_back(std::make_pair(label, value.trimmed()));
	}

	/*! Customer logo in the top right corner; null prints no logo. The vendor logo is not passed in,
		buildTitlePage() puts it on the band itself - but only when this one is null. */
	const QPixmap *		m_logo = nullptr;
	/*! Figure between the logo and the title block, optional. */
	const QPixmap *		m_figure = nullptr;
	/*! Report title, already translated; printed large on the band. */
	QString				m_title;
	/*! Lines below the title, already translated and escaped: what the report contains, in one sentence. */
	QStringList			m_subtitleLines;
	/*! The figure reaches up onto the band. Off for a flat figure such as a network plan, whose lines would
		vanish on the band. */
	bool				m_figureOnBand = true;
	/*! Kind of report above the title, e.g. "Check · DIN 4108-2"; plain text. */
	QString				m_reportType;
	/*! Name of the project below the figure; plain text. */
	QString				m_project;
	/*! Result of a check: state, a word for it ("Not met") and one sentence; plain text. */
	ResultState			m_resultState = RS_None;
	QString				m_resultVerdict;
	QString				m_resultText;
	/*! Label and value of the facts in the grid at the foot of the cover; plain text. \sa addFact() */
	std::vector<std::pair<QString, QString> >	m_facts;
};

/*! Builds the standard cover page into \a frame, see ReportFrameItemCover: a band in the primary colour at the
	top of the sheet with the logo, the kind of report, the title and the subtitle, the figure on its lower edge,
	and the project, the result and the facts at the foot of the page. The date of issue is added to the facts.

	One implementation for all reports of the application, so that every cover looks alike. Call it from the
	update() of the title page frame instead of adding items there, and call
	ReportFrameBase::update() after it as usual.

	The colours are those of ReportStyle::palette(). An export gets the same cover as a description and
	rebuilds it with the means of its format, see ReportFrameItemCover::appendSemanticBlocks().

	\param width Frame width in device pixels, as handed to update().
	\param title Not used any more; the cover sets its text itself.
	\param subtitle Not used any more; the cover sets its text itself.
*/
void QtExt_EXPORT buildTitlePage(ReportFrameBase & frame, Report & report, QPaintDevice * paintDevice, double width,
					const TitlePageContent & content, TextFrame & title, TextFrame & subtitle);

} // namespace QtExt

#endif // QtExt_ReportTitlePageH
