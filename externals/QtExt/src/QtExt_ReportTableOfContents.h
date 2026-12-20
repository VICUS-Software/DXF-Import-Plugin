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

#ifndef QtExt_ReportTableOfContentsH
#define QtExt_ReportTableOfContentsH

#include <QCoreApplication>
#include <QString>

#include "QtExt_global.h"
#include "QtExt_ReportFrameLongTable.h"

class QPaintDevice;

namespace QtExt {

class Report;

/*! Table of contents of a report: the numbered headings, the sections indented below their chapter, and
	the page each of them starts on.

	Derive the table of contents frame of a report from this class and hand the two texts to the
	constructor - the frame itself needs no code of its own. Everything the reports used to state one by
	one lives here: the page the contents open, the heading and its distance, the two columns and their
	widths, and the note printed while the list is still empty.

	A long table, because a document with many chapters produces a list that runs over a page. A table of
	contents built as a single item cannot break and is cut off at the bottom of its page.

	The list comes from Report::headings(), which the layout pass before this one produced - a table of
	contents is laid out before the chapters it lists. Report::layoutDocument() repeats the pass until the
	list stops changing, so the printed document always carries the settled one; only the very first pass
	of a fresh document sees an empty list.
*/
class QtExt_EXPORT ReportFrameTOCBase : public ReportFrameLongTable {
	Q_DECLARE_TR_FUNCTIONS(ReportFrameTOCBase)
	Q_DISABLE_COPY(ReportFrameTOCBase)
public:
	/*! Only constructor.
		\param report Reference to report (owner).
		\param textDocument Current textDocument responsible for rendering text.
		\param caption Caption of the chapter, already translated, e.g. "Table of contents".
		\param emptyNote Printed instead of the list while it holds nothing, already translated.
	*/
	ReportFrameTOCBase(Report * report, QTextDocument * textDocument,
					   const QString & caption, const QString & emptyNote);

	/*! Records the frame width, which configureTable() needs and is not handed. */
	void update(QPaintDevice * paintDevice, double width) override;

	/*! Heading of the contents, in the rhythm of a chapter title. */
	void configureHeading() override;

	/*! Entries of the contents, one row per heading. */
	void configureTable() override;

	/*! True: this is the frame an exporter replaces with an index field of its own. */
	bool isTableOfContents() const override { return true; }

	/*! Caption of the contents, which such a field prints as its own title. */
	QString contentsTitle() const override { return m_caption; }

	/*! The listed headings, the same ones configureTable() prints. */
	std::vector<SemanticContentsEntry> contentsEntries() const override;

private:
	QString			m_caption;			///< Caption of the chapter.
	QString			m_emptyNote;		///< Printed while the list holds nothing.

	/*! Frame width in device pixels, taken from update(). The page number column is a share of it, and
		Table::tableSize() cannot give it: that one is measured from the drawn lines of the table, which
		do not exist while the table is still being filled. */
	double			m_width = 0;
};

} // namespace QtExt

#endif // QtExt_ReportTableOfContentsH
