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

#ifndef QtExt_OdtReportWriterH
#define QtExt_OdtReportWriterH

#include <map>
#include <vector>

#include <QByteArray>
#include <QFont>

#include "QtExt_global.h"
#include "QtExt_ReportDocumentWriter.h"

namespace QtExt {

/*! One additional part of the ODF package that QTextDocumentWriter cannot produce itself. */
struct OdtPackagePart {
	QString		m_path;			///< Path inside the package, e.g. "styles.xml".
	QString		m_mediaType;	///< Media type for the manifest, e.g. "text/xml".
	QByteArray	m_data;			///< Part content.
};

/*! Everything a package post-process has to apply on top of what QTextDocumentWriter produced. */
struct OdtPackagePatch {
	std::vector<OdtPackagePart>	m_parts;			///< Parts to insert.
	std::map<int, int>			m_headingLevels;	///< Paragraph style index -> outline level.
	/*! One-based index of an embedded image -> package path replacing it. Qt writes the images as
		Pictures/PictureN in document order, which is the order they were inserted in. */
	std::map<int, QString>		m_imageReplacements;
	/*! Background colours of the cells of every inserted table, one flat row-major list per table
		in creation order, empty string for none.
		QTextOdfWriter drops the cell background entirely, so the post-process patches it into the
		cell styles - the only way the row shading of the printed report covers the full cell height
		instead of just the text line. Addressed per table so a mismatch can never drift into the
		following tables. */
	std::vector<std::vector<QString>>	m_cellBackgrounds;
	/*! Number of header rows of every inserted table, same order as m_cellBackgrounds. QTextOdfWriter
		drops QTextTableFormat::headerRowCount(), so a table split over pages loses its column headings. */
	std::vector<unsigned int>			m_tableHeaderRows;
	/*! Paragraph style index -> font size of that style in [pt].

		The size of a paragraph that carries no text is decided by its style: QTextOdfWriter writes no
		character format for an empty one, and a reader measures the line by the paragraph mark, which
		takes the font of the style. Two paragraphs need that:
		- QTextCursor::insertTable() leaves an empty paragraph before and after every table, and a full
		  line of the body font above and below each table is white the printed report does not have.
		  It cannot be deleted, a table needs a paragraph on either side to remain addressable, so it is
		  taken down to one point instead.
		- the insets and the rule of the cover band are paragraphs of nothing but colour, and their
		  height is what makes the band. */
	std::map<int, double>		m_paragraphFontSizes;
	/*! Paragraph style index -> XML element written right behind the paragraph that uses it.
		A table of contents is a field of the format and not text, so QTextDocument cannot hold it: the
		writer leaves a paragraph of its own in front of it and hands the element over ready serialized.
		That paragraph is collapsed through m_paragraphFontSizes and carries the page break the field
		itself cannot express. */
	std::map<int, QByteArray>	m_insertedAfterParagraph;
	/*! Paragraph style index -> name of the master page the paragraph opens.
		A cover page without the running header and footer is a second master page in ODF, and the
		paragraph that opens a page is what selects it. QTextDocument has no notion of a master page,
		so the assignment is patched into the paragraph style. */
	std::map<int, QString>		m_masterPages;
};

/*! Semantic report writer that exports reports as OpenDocument Text. */
class QtExt_EXPORT OdtReportWriter : public ReportDocumentWriter {
public:
	/*! Constructor.
		\param fontFamily Family the exported document is set in instead of the font of the report, also for the
			labels of vector diagrams; empty keeps the font of the report. An application whose report font is
			not installed on the machines the document is opened on passes one that is - TextMaker and Word
			substitute a missing face with one of their own choosing.
	*/
	explicit OdtReportWriter(const QString & fontFamily = QString()) : m_fontFamily(fontFamily) {}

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

	/*! Writes the semantic document as OpenDocument Text.
		\param document Semantic report document to export.
		\param filePath Target file path.
		\param errorMessage Optional output parameter for localized error details.
		\return True if export succeeded.
	*/
	bool write(const SemanticDocument & document, const QString & filePath,
			   QString * errorMessage = nullptr) const override;

protected:
	/*! Adds the package parts QTextDocumentWriter cannot produce and applies the content.xml
		rewrites needed for real ODF headings.

		Qt's ODF writer emits only mimetype, content.xml, the manifest and the pictures - no
		styles.xml, so the reader falls back to its own locale dependent default page style, and it
		writes every heading as an ordinary text:p. Repacking the archive fixes both, but needs a
		ZIP library. The base implementation therefore does nothing and returns true, keeping QtExt
		free of that dependency; a derived writer overrides it.

		\param filePath Package written by QTextDocumentWriter, patched in place.
		\param patch Parts to insert and rewrites to apply.
		\param errorMessage Optional output parameter for localized error details.
		\return True if patching succeeded.
	*/
	virtual bool patchPackage(const QString & filePath, const OdtPackagePatch & patch,
							  QString * errorMessage) const;

	/*! Builds styles.xml from the page layout, the base font and the running page decoration.
		\param document Semantic report document being exported.
		\return Serialized styles.xml content.
	*/
	QByteArray buildStylesXml(const SemanticDocument & document) const;

	/*! \a font with its family replaced by m_fontFamily, unchanged if that is empty. */
	QFont exportFont(const QFont & font) const;

private:
	/*! Family the document is set in instead of the font of the report, see the constructor. */
	QString		m_fontFamily;
};

} // namespace QtExt

#endif // QtExt_OdtReportWriterH
