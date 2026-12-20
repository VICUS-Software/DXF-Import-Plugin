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

#ifndef QtExt_ReportDocumentWriterH
#define QtExt_ReportDocumentWriterH

#include <QString>
#include <QStringList>

#include "QtExt_global.h"
#include "QtExt_SemanticReport.h"

namespace QtExt {

/*! Interface for semantic report exporters that serialize a SemanticDocument into a file format. */
class QtExt_EXPORT ReportDocumentWriter {
public:
	/*! Destructor. */
	virtual ~ReportDocumentWriter() = default;

	/*! Returns a stable internal format identifier.
		\return Format identifier such as "asciidoc" or "html".
	*/
	virtual QString formatId() const = 0;

	/*! Returns the display name shown in the export UI.
		\return Localized format display name.
	*/
	virtual QString displayName() const = 0;

	/*! Returns the file dialog filter string for this format.
		\return File filter string.
	*/
	virtual QString fileFilter() const = 0;

	/*! Returns supported file name extensions without leading dot.
		\return List of supported file extensions.
	*/
	virtual QStringList fileExtensions() const = 0;

	/*! Writes the semantic document to the target file.
		\param document Semantic report document to export.
		\param filePath Target file path.
		\param errorMessage Optional output parameter for localized error details.
		\return True if export succeeded.
	*/
	virtual bool write(const SemanticDocument & document, const QString & filePath,
					   QString * errorMessage = nullptr) const = 0;
};

} // namespace QtExt

#endif // QtExt_ReportDocumentWriterH
