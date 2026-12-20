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

#ifndef QtExt_HtmlReportWriterH
#define QtExt_HtmlReportWriterH

#include "QtExt_global.h"
#include "QtExt_ReportDocumentWriter.h"

namespace QtExt {

/*! Semantic report writer that exports reports as HTML. */
class QtExt_EXPORT HtmlReportWriter : public ReportDocumentWriter {
public:
	/*! Returns the internal format identifier.
		\return Format identifier.
	*/
	QString formatId() const override;

	/*! Returns the localized format name.
		\return Display name for the UI.
	*/
	QString displayName() const override;

	/*! Returns the file dialog filter string.
		\return File filter string.
	*/
	QString fileFilter() const override;

	/*! Returns supported file extensions.
		\return Supported file extensions without leading dot.
	*/
	QStringList fileExtensions() const override;

	/*! Writes the semantic document as HTML.
		\param document Semantic report document to export.
		\param filePath Target file path.
		\param errorMessage Optional output parameter for localized error details.
		\return True if export succeeded.
	*/
	bool write(const SemanticDocument & document, const QString & filePath,
			   QString * errorMessage = nullptr) const override;
};

} // namespace QtExt

#endif // QtExt_HtmlReportWriterH
