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

#ifndef QtExt_ReportFrameFlowH
#define QtExt_ReportFrameFlowH

#include <memory>
#include <vector>

#include <QFont>
#include <QPixmap>
#include <QString>

#include "QtExt_global.h"
#include "QtExt_ReportFrameBase.h"
#include "QtExt_ReportFrameItemConstructionView.h"
#include "QtExt_ReportStyle.h"
#include "QtExt_ReportTableSpec.h"
#include "QtExt_Table.h"
#include "QtExt_TextFrame.h"

namespace QtExt {

/*! Frame whose content is added block by block in reading order: headings, texts, hints, tables and figures.

	The frame owns everything it lays out, so a derived frame can add any number of blocks; update() of the
	derived frame calls begin() first and rebuilds all blocks on every layout pass, then
	ReportFrameFlow::update() (the base version of ReportFrameBase).

	Page breaks: the report may break the page after every block except a heading, so a heading always stands on
	the page of the block below it. setBreaksAllowed(false) keeps the blocks added from then on together (e.g. one
	data sheet), allowBreak() opens a break after the block added last. Long tables are split into parts of
	parts of half a page, each with the header, with a possible break between them.
*/
class QtExt_EXPORT ReportFrameFlow : public ReportFrameBase {
public:
	/*! Pixel width of a figure over the whole text width. */
	static const int FULL_RENDER_WIDTH = 2400;
	/*! Rows of a table part of a short table; a longer table is split into parts of half a page, see
		rowsPerPart(), each with the header repeated. */
	static const unsigned int MAX_TABLE_ROWS = 22;

	/*! \a newPage starts the frame on a new page. */
	ReportFrameFlow(Report * report, QTextDocument * textDocument, bool newPage = true);

	/*! Pixel width a figure over \a share of the text width is rendered at. */
	static int renderWidth(double share = 1);
	/*! \a value with \a decimals decimals in the report language, "-" for a value of 0 when \a dashForZero is set. */
	static QString n(double value, int decimals, bool dashForZero = false);
	/*! \a text in the small, muted note style. */
	static QString note(const QString & text);

protected:
	/*! Clears all blocks; call first in update(). */
	void begin();

	/*! Adds a text block (HTML). */
	void addText(const QString & html, ReportStyle::BlockRole role, QPaintDevice * paintDevice, double width);
	/*! Adds a heading of \a role. */
	void addHeading(const QString & text, ReportStyle::BlockRole role, QPaintDevice * paintDevice, double width);
	/*! Adds the numbered chapter heading \a title, see Report::numberedChapter(). */
	void addChapter(const QString & title, QPaintDevice * paintDevice, double width);
	/*! Adds the numbered section heading \a title, see Report::numberedSection(). */
	void addSection(const QString & title, QPaintDevice * paintDevice, double width);
	/*! Adds the numbered sub-section heading \a title, see Report::numberedSubSection(). */
	void addSubSection(const QString & title, QPaintDevice * paintDevice, double width);
	/*! Number of the section titled \a title as the last layout pass printed it, empty while unknown. */
	QString sectionNumber(const QString & title) const;
	/*! Adds a hint between two amber rules, for what limits the meaning of a result. */
	void addHint(const QString & html, QPaintDevice * paintDevice, double width);
	/*! Adds a table over \a share of the width, split into parts of MAX_TABLE_ROWS rows. */
	void addTable(const ReportTableSpec & spec, QPaintDevice * paintDevice, double width, double share = 1);
	/*! Adds a figure over \a share of the width. */
	void addPixmap(const QPixmap & pixmap, ReportStyle::BlockRole role, QPaintDevice * paintDevice, double width,
				   double share = 1);
	/*! Adds two figures side by side, the left one over \a leftShare, the right one over the rest of the width. */
	void addPixmapPair(const QPixmap & left, double leftShare, const QPixmap & right, ReportStyle::BlockRole role,
					   QPaintDevice * paintDevice, double width);
	/*! Adds a figure over \a pixmapShare of the width left of a table. */
	void addPixmapAndTable(const QPixmap & pixmap, double pixmapShare, const ReportTableSpec & spec,
						   QPaintDevice * paintDevice, double width);
	/*! Adds the section drawing of a construction over \a viewShare of the width left of a table. */
	void addConstructionAndTable(const ConstructionViewSetup1D & setup, double viewShare, const ReportTableSpec & spec,
								 QPaintDevice * paintDevice, double width);

	/*! Whether a page may break after the blocks added from now on; headings never end a page. */
	void setBreaksAllowed(bool allowed) { m_breaksAllowed = allowed; }
	/*! Allows a page break after the block added last. */
	void allowBreak();

	/*! The normal font of the report, the base of the figures. */
	QFont font() const;

private:
	/*! Builds the table of \a spec with the width \a tableWidth. */
	Table * table(const ReportTableSpec & spec, double tableWidth);
	/*! Rows of a part of \a spec so that two parts with their headers fill a page. */
	unsigned int rowsPerPart(const ReportTableSpec & spec, QPaintDevice * paintDevice, double tableWidth) const;
	/*! Marks the block added last as possible end of a page, unless it is a heading. */
	void breakAfter(ReportStyle::BlockRole role);

	bool													m_breaksAllowed = true;

	std::vector<std::unique_ptr<TextFrame> >				m_texts;
	std::vector<std::unique_ptr<Table> >					m_tables;
	std::vector<std::unique_ptr<QPixmap> >					m_pixmaps;
	std::vector<std::unique_ptr<ConstructionViewSetup1D> >	m_views;
};

} // namespace QtExt

#endif // QtExt_ReportFrameFlowH
