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

#ifndef QtExt_PdfOutlineH
#define QtExt_PdfOutlineH

#include <vector>

#include <QString>

#include "QtExt_global.h"

namespace QtExt {

/*! One bookmark of a PDF document. */
struct QtExt_EXPORT PdfOutlineEntry {
	/*! 1 for a chapter, 2 for a section of it, 3 for a subsection. */
	unsigned int	m_level = 1;
	/*! Text shown in the bookmark panel, usually number and title of the heading. */
	QString			m_title;
	/*! Page the bookmark jumps to, 1 based, in the physical order of the pages. */
	unsigned int	m_page = 1;
};

/*! Document properties of a PDF document, an empty value is left as it is. */
struct QtExt_EXPORT PdfDocumentInfo {
	QString			m_title;
	QString			m_author;
	QString			m_subject;
	QString			m_creator;
};

/*! Adds bookmarks and document properties to a PDF file written by QPrinter.

	Qt has no API for either. The file is extended by an incremental update as defined in the PDF reference:
	the original bytes stay untouched, behind them follow the bookmark objects, a new catalog that refers to them
	and opens the bookmark panel, a new information dictionary and a cross reference section for these objects
	that points back to the original one. Every PDF reader resolves this to the newest version of each object.

	Only the structure QPrinter writes is supported: a classic cross reference table and a page tree. A file with
	a cross reference stream is left unchanged.

	\param fileName The PDF file, changed in place.
	\param entries Bookmarks in document order. A level that jumps deeper than one below the entry before is
		attached to that entry.
	\param info Document properties.
	\param errorMessage Receives the reason when the function returns false.
	\return True when the file was extended, false when it is unchanged.
*/
QtExt_EXPORT bool addPdfOutline(const QString & fileName, const std::vector<PdfOutlineEntry> & entries,
								const PdfDocumentInfo & info, QString * errorMessage = nullptr);

} // namespace QtExt

#endif // QtExt_PdfOutlineH
