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

#include "QtExt_HtmlReportWriter.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTextDocument>
#include <QXmlStreamWriter>

namespace QtExt {

namespace {

QString blockPlainText(const SemanticBlock & block) {
	if(!block.m_html.isEmpty()) {
		QTextDocument doc;
		doc.setHtml(block.m_html);
		return doc.toPlainText();
	}
	return block.m_text;
}

QString htmlToPlainText(const QString & text) {
	if(text.isEmpty())
		return text;
	QTextDocument doc;
	doc.setHtml(text);
	return doc.toPlainText();
}

/*! Heading of \a frame, taken from its first text.
	\param titleBlockIndex Receives the block the heading was taken from when that block holds nothing but
		the heading, so the caller can leave it out - a report whose frames carry their own headings would
		otherwise print every one of them twice. Set past the end when there is nothing to leave out.
*/
QString frameTitle(const SemanticFrame & frame, unsigned int fallbackIndex, size_t & titleBlockIndex) {
	titleBlockIndex = frame.m_blocks.size();
	for(size_t i = 0; i < frame.m_blocks.size(); ++i) {
		const QString plain = blockPlainText(frame.m_blocks[i]).trimmed();
		if(plain.isEmpty())
			continue;
		const QString title = plain.section('\n', 0, 0).trimmed();
		if(title == plain)
			titleBlockIndex = i;
		return title;
	}
	for(const SemanticBlock & block : frame.m_blocks) {
		if(block.m_type != SemanticBlockType::Table)
			continue;
		for(const auto & row : block.m_table.m_cells) {
			for(const TableExportCell & cell : row) {
				if(cell.m_covered)
					continue;
				const QString plain = htmlToPlainText(cell.m_text).trimmed();
				if(!plain.isEmpty())
					return plain.section('\n', 0, 0).trimmed();
			}
		}
	}
	return QObject::tr("Frame %1").arg(fallbackIndex);
}

bool ensureDirectory(const QDir & dir, QString * errorMessage) {
	if(dir.exists())
		return true;
	if(dir.mkpath(".")) {
		return true;
	}
	if(errorMessage != nullptr)
		*errorMessage = QObject::tr("Cannot create directory '%1'.").arg(dir.absolutePath());
	return false;
}

QString writeImageFile(const QByteArray & imageData, const QString & fileName, const QDir & imageDir,
					   const QString & imageDirName, QString * errorMessage) {
	QFile imageFile(imageDir.absoluteFilePath(fileName));
	if(!imageFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
		if(errorMessage != nullptr)
			*errorMessage = QObject::tr("Cannot open file '%1' for writing.").arg(imageFile.fileName());
		return QString();
	}
	if(imageFile.write(imageData) != imageData.size()) {
		if(errorMessage != nullptr)
			*errorMessage = QObject::tr("Cannot write file '%1'.").arg(imageFile.fileName());
		return QString();
	}
	return imageDirName + "/" + fileName;
}

void writeTable(QXmlStreamWriter & xml, const TableExportModel & model) {
	if(model.m_rows == 0 || model.m_cols == 0)
		return;

	xml.writeStartElement("table");
	xml.writeAttribute("class", "report-table");

	for(unsigned int row = 0; row < model.m_rows; ++row) {
		xml.writeStartElement("tr");
		for(unsigned int col = 0; col < model.m_cols; ++col) {
			if(row >= model.m_cells.size() || col >= model.m_cells[row].size())
				continue;
			const TableExportCell & cell = model.m_cells[row][col];
			if(cell.m_covered)
				continue;

			xml.writeStartElement(row < model.m_headerRows ? "th" : "td");
			if(cell.m_colSpan > 1)
				xml.writeAttribute("colspan", QString::number(cell.m_colSpan));
			if(cell.m_rowSpan > 1)
				xml.writeAttribute("rowspan", QString::number(cell.m_rowSpan));
			if(cell.m_backgroundColor.isValid() && cell.m_backgroundColor.alpha() > 0 &&
			   cell.m_backgroundColor != Qt::transparent)
			{
				xml.writeAttribute("style", QString("background-color:%1;")
								   .arg(cell.m_backgroundColor.name(QColor::HexArgb)));
			}

			if(!cell.m_text.isEmpty())
				xml.writeCharacters(htmlToPlainText(cell.m_text));

			xml.writeEndElement();
		}
		xml.writeEndElement();
	}

	xml.writeEndElement();
}

} // namespace

QString HtmlReportWriter::formatId() const {
	return QStringLiteral("html");
}

QString HtmlReportWriter::displayName() const {
	return QObject::tr("HTML");
}

QString HtmlReportWriter::fileFilter() const {
	return QObject::tr("HTML file (*.html *.htm)");
}

QStringList HtmlReportWriter::fileExtensions() const {
	return QStringList() << QStringLiteral("html") << QStringLiteral("htm");
}

bool HtmlReportWriter::write(const SemanticDocument & document, const QString & filePath, QString * errorMessage) const {
	QFileInfo fileInfo(filePath);
	QDir baseDir = fileInfo.absoluteDir();
	if(!ensureDirectory(baseDir, errorMessage))
		return false;

	const QString imageDirName = fileInfo.completeBaseName() + QStringLiteral("_images");
	const QString imageDirAbsPath = baseDir.absoluteFilePath(imageDirName);
	QDir imageDir(imageDirAbsPath);
	if(!ensureDirectory(imageDir, errorMessage))
		return false;

	QFile outFile(filePath);
	if(!outFile.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
		if(errorMessage != nullptr)
			*errorMessage = QObject::tr("Cannot open file '%1' for writing.").arg(filePath);
		return false;
	}

	QXmlStreamWriter xml(&outFile);
	xml.setAutoFormatting(true);
	xml.writeStartDocument();
	xml.writeDTD(QStringLiteral("<!DOCTYPE html>"));
	xml.writeStartElement("html");
	xml.writeDefaultNamespace("http://www.w3.org/1999/xhtml");

	xml.writeStartElement("head");
	xml.writeEmptyElement("meta");
	xml.writeAttribute("charset", "utf-8");
	xml.writeTextElement("title", QObject::tr("Report Export"));
	xml.writeStartElement("style");
	xml.writeCharacters(
		"body{font-family:Segoe UI,Arial,sans-serif;margin:2rem;line-height:1.45;}"
		"h1,h2{color:#1f2d3d;}"
		".exported{color:#667;}"
		".report-frame{margin-bottom:2rem;}"
		".report-text{white-space:pre-wrap;}"
		".report-table{border-collapse:collapse;width:100%;margin:1rem 0;}"
		".report-table th,.report-table td{border:1px solid #9aa5b1;padding:0.35rem;vertical-align:top;}"
		".report-image{margin:1rem 0;width:100%;}"
		".report-image img{display:block;max-width:100%;height:auto;width:auto;}"
		".page-break{page-break-before:always;border:0;margin:2rem 0;}");
	xml.writeEndElement();
	xml.writeEndElement();

	xml.writeStartElement("body");
	xml.writeTextElement("h1", QObject::tr("Report Export"));
	xml.writeTextElement("p", QObject::tr("Exported: %1").arg(QDateTime::currentDateTime().toString(Qt::ISODate)));

	unsigned int imageIndex = 0;
	for(size_t frameIndex = 0; frameIndex < document.m_frames.size(); ++frameIndex) {
		const SemanticFrame & frame = document.m_frames[frameIndex];
		size_t titleBlockIndex = 0;
		xml.writeStartElement("section");
		xml.writeAttribute("class", "report-frame");
		xml.writeTextElement("h2", frameTitle(frame, static_cast<unsigned int>(frameIndex + 1), titleBlockIndex));

		for(size_t blockIndex = 0; blockIndex < frame.m_blocks.size(); ++blockIndex) {
			if(blockIndex == titleBlockIndex)
				continue;			// already written as the frame heading
			const SemanticBlock & block = frame.m_blocks[blockIndex];
			switch(block.m_type) {
				case SemanticBlockType::Text:
					xml.writeStartElement("div");
					xml.writeAttribute("class", "report-text");
					xml.writeCharacters(blockPlainText(block));
					xml.writeEndElement();
					break;

				case SemanticBlockType::Table:
					if(!block.m_caption.trimmed().isEmpty())
						xml.writeTextElement("p", block.m_caption.trimmed());
					writeTable(xml, block.m_table);
					break;

				case SemanticBlockType::Chart:
				case SemanticBlockType::Figure: {
					QString relImagePath = block.m_imagePath;
					if(relImagePath.isEmpty() && !block.m_imagePng.isEmpty()) {
						const QString imageName = QString("frame_%1_block_%2_%3.png")
							.arg(frameIndex + 1)
							.arg(blockIndex + 1)
							.arg(++imageIndex);
						relImagePath = writeImageFile(block.m_imagePng, imageName, imageDir, imageDirName, errorMessage);
						if(relImagePath.isEmpty())
							return false;
					}
					if(!relImagePath.isEmpty()) {
						xml.writeStartElement("figure");
						xml.writeAttribute("class", "report-image");
						xml.writeEmptyElement("img");
						xml.writeAttribute("src", relImagePath);
						xml.writeAttribute("alt", block.m_caption.trimmed().isEmpty() ? QObject::tr("Figure")
																				 : block.m_caption.trimmed());
						if(!block.m_caption.trimmed().isEmpty())
							xml.writeTextElement("figcaption", block.m_caption.trimmed());
						xml.writeEndElement();
					}
				} break;

				case SemanticBlockType::PageBreak:
					xml.writeEmptyElement("hr");
					xml.writeAttribute("class", "page-break");
					break;

				case SemanticBlockType::Unsupported:
				default:
					break;
			}
		}

		xml.writeEndElement();
	}

	xml.writeEndElement();
	xml.writeEndElement();
	xml.writeEndDocument();
	return !xml.hasError();
}

} // namespace QtExt
