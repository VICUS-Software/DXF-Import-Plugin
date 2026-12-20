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

#include "QtExt_AsciiDocReportWriter.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QPainter>
#include <QRegularExpression>
#include <QStringList>
#include <QTextDocument>
#include <QTextStream>
#include <cmath>
#include <map>

namespace QtExt {

namespace {

QString blockText(const SemanticBlock & block) {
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
	static const QRegularExpression headingRx(
		"<h([1-6])[^>]*>(.*?)</h\\1>",
		QRegularExpression::CaseInsensitiveOption | QRegularExpression::DotMatchesEverythingOption);
	titleBlockIndex = frame.m_blocks.size();
	for(size_t i = 0; i < frame.m_blocks.size(); ++i) {
		const SemanticBlock & block = frame.m_blocks[i];
		if(block.m_type != SemanticBlockType::Text)
			continue;
		const QString plain = blockText(block).trimmed();
		if(!block.m_html.isEmpty()) {
			QRegularExpressionMatch headingMatch = headingRx.match(block.m_html);
			if(headingMatch.hasMatch()) {
				QTextDocument headingDoc;
				headingDoc.setHtml(headingMatch.captured(2));
				const QString heading = headingDoc.toPlainText().trimmed();
				if(!heading.isEmpty()) {
					if(heading == plain)
						titleBlockIndex = i;
					return heading;
				}
			}
		}
		if(!plain.isEmpty()) {
			const QString title = plain.section('\n', 0, 0).trimmed();
			if(title == plain)
				titleBlockIndex = i;
			return title;
		}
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

QString inlineCellText(const QString & text) {
	QString cleaned = text;
	cleaned.replace('\n', ' ');
	cleaned.replace('\r', ' ');
	cleaned.replace('|', "\\|");
	return cleaned.trimmed();
}

QString blockTextFormatted(const QString & text) {
	QString res = text;
	if(res.isEmpty())
		return res;
	res.replace("\r\n", "\n");
	res.replace('\r', '\n');
	return res;
}

qreal columnWidthAt(const TableExportModel & model, unsigned int col) {
	if(col < model.m_columnFormats.size())
		return model.m_columnFormats[col].m_size;
	if(model.m_cols == 0)
		return 0;
	return model.m_size.width() / static_cast<qreal>(model.m_cols);
}

qreal rowHeightAt(const TableExportModel & model, unsigned int row) {
	if(row < model.m_rowFormats.size())
		return model.m_rowFormats[row].m_size;
	if(model.m_rows == 0)
		return 0;
	return model.m_size.height() / static_cast<qreal>(model.m_rows);
}

QSize swatchSizeForCell(const TableExportModel & model, unsigned int row, unsigned int col, const TableExportCell & cell) {
	qreal width = 0;
	qreal height = 0;
	for(unsigned int c = 0; c < cell.m_colSpan; ++c)
		width += columnWidthAt(model, col + c);
	for(unsigned int r = 0; r < cell.m_rowSpan; ++r)
		height += rowHeightAt(model, row + r);
	width -= (cell.m_leftMargin + cell.m_rightMargin);
	height -= (cell.m_topMargin + cell.m_bottomMargin);
	return QSize(
		std::max(1, static_cast<int>(std::round(width))),
		std::max(1, static_cast<int>(std::round(height))));
}

QString colorSwatchPath(const QColor & color, const QSize & swatchSize, QDir & imageDir, const QString & imageDirName,
						unsigned int & imageIndex, std::map<QString, QString> & swatchCache) {
	const QString key = QString("%1_%2_%3_%4_%5_%6")
		.arg(color.red())
		.arg(color.green())
		.arg(color.blue())
		.arg(color.alpha())
		.arg(swatchSize.width())
		.arg(swatchSize.height());
	auto it = swatchCache.find(key);
	if(it != swatchCache.end())
		return it->second;

	const QString imageName = QString("swatch_%1_%2_%3_%4_%5_%6_%7.png")
		.arg(color.red())
		.arg(color.green())
		.arg(color.blue())
		.arg(color.alpha())
		.arg(swatchSize.width())
		.arg(swatchSize.height())
		.arg(++imageIndex);
	const QString absolutePath = imageDir.absoluteFilePath(imageName);

	QImage image(swatchSize, QImage::Format_ARGB32_Premultiplied);
	image.fill(Qt::transparent);
	QPainter painter(&image);
	painter.setRenderHint(QPainter::Antialiasing, false);
	painter.setPen(Qt::NoPen);
	painter.setBrush(QBrush(color));
	painter.drawRect(QRect(0, 0, image.width(), image.height()));
	painter.end();
	image.save(absolutePath, "PNG");

	const QString relativePath = imageDirName + "/" + imageName;
	swatchCache[key] = relativePath;
	return relativePath;
}

void writeTable(QTextStream & out, const TableExportModel & model,
				QDir & imageDir, const QString & imageDirName, unsigned int & imageIndex,
				std::map<QString, QString> & swatchCache) {
	if(model.m_rows == 0 || model.m_cols == 0)
		return;

	QString colsSpec = QString::number(model.m_cols) + "*";
	if(model.m_columnFormats.size() == model.m_cols) {
		qreal sum = 0;
		for(const auto & c : model.m_columnFormats)
			sum += std::max<qreal>(0, c.m_size);
		if(sum > 0) {
			QStringList widths;
			widths.reserve(static_cast<int>(model.m_cols));
			for(const auto & c : model.m_columnFormats) {
				const qreal p = std::max<qreal>(1, std::round(100.0 * std::max<qreal>(0, c.m_size) / sum));
				widths << QString::number(static_cast<int>(p)) + "%";
			}
			colsSpec = widths.join(',');
		}
	}
	out << "[cols=\"" << colsSpec << "\"]\n";
	out << "|===\n";
	for(unsigned int row = 0; row < model.m_rows; ++row) {
		if(row == model.m_headerRows && model.m_headerRows > 0)
			out << "\n";
		for(unsigned int col = 0; col < model.m_cols; ++col) {
			if(row >= model.m_cells.size() || col >= model.m_cells[row].size())
				continue;
			const TableExportCell & cell = model.m_cells[row][col];
			if(cell.m_covered)
				continue;

			QString span;
			if(cell.m_colSpan > 1 && cell.m_rowSpan > 1)
				span = QString("%1.%2+|").arg(cell.m_colSpan).arg(cell.m_rowSpan);
			else if(cell.m_colSpan > 1)
				span = QString("%1+|").arg(cell.m_colSpan);
			else if(cell.m_rowSpan > 1)
				span = QString(".%1+|").arg(cell.m_rowSpan);
			else
				span = "|";

			QString plainText = htmlToPlainText(cell.m_text);
			QString cellPrefix;
			const QColor bg = cell.m_backgroundColor;
			const bool hasText = !plainText.trimmed().isEmpty();
			const bool hasCustomBackground = bg.isValid() && bg.alpha() > 0 &&
				bg != Qt::transparent && bg != model.m_background;
			if(hasCustomBackground && !hasText) {
				const QSize swatchSize = swatchSizeForCell(model, row, col, cell);
				const QString swatchRelPath = colorSwatchPath(bg, swatchSize, imageDir, imageDirName, imageIndex, swatchCache);
				cellPrefix = QString("image:%1[\"\",width=%2,height=%3]").arg(swatchRelPath)
					.arg(swatchSize.width())
					.arg(swatchSize.height());
			}
			out << span << cellPrefix;
			if(!hasText)
				out << " ";
			out << inlineCellText(plainText) << "\n";
		}
	}
	out << "|===\n\n";
}

} // End anonymous namespace

QString AsciiDocReportWriter::formatId() const {
	return QStringLiteral("asciidoc");
}

QString AsciiDocReportWriter::displayName() const {
	return QObject::tr("AsciiDoc");
}

QString AsciiDocReportWriter::fileFilter() const {
	return QObject::tr("AsciiDoc file (*.adoc)");
}

QStringList AsciiDocReportWriter::fileExtensions() const {
	return QStringList() << QStringLiteral("adoc");
}

bool AsciiDocReportWriter::write(const SemanticDocument & document, const QString & filePath,
								 QString * errorMessage) const {
	QFileInfo fileInfo(filePath);
	QDir baseDir = fileInfo.absoluteDir();
	if(!baseDir.exists() && !baseDir.mkpath(".")) {
		if(errorMessage != nullptr)
			*errorMessage = QObject::tr("Cannot create directory '%1'.").arg(baseDir.absolutePath());
		return false;
	}

	const QString imageDirName = fileInfo.completeBaseName() + QStringLiteral("_images");
	const QString imageDirAbsPath = baseDir.absoluteFilePath(imageDirName);
	QDir imageDir(imageDirAbsPath);
	if(!imageDir.exists() && !baseDir.mkpath(imageDirName)) {
		if(errorMessage != nullptr)
			*errorMessage = QObject::tr("Cannot create image directory '%1'.").arg(imageDirAbsPath);
		return false;
	}
	imageDir = QDir(imageDirAbsPath);

	QFile outFile(filePath);
	if(!outFile.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
		if(errorMessage != nullptr)
			*errorMessage = QObject::tr("Cannot open file '%1' for writing.").arg(filePath);
		return false;
	}

	QTextStream out(&outFile);
	out.setEncoding(QStringConverter::Utf8);
	out << "= Report Export\n";
	out << ":toc:\n\n";
	out << QObject::tr("Exported: %1").arg(QDateTime::currentDateTime().toString(Qt::ISODate)) << "\n\n";

	unsigned int imageIndex = 0;
	std::map<QString, QString> swatchCache;
	for(size_t frameIndex = 0; frameIndex < document.m_frames.size(); ++frameIndex) {
		const SemanticFrame & frame = document.m_frames[frameIndex];

		size_t titleBlockIndex = 0;
		out << "== " << frameTitle(frame, static_cast<unsigned int>(frameIndex + 1), titleBlockIndex);
		out << "\n\n";

		for(size_t blockIndex = 0; blockIndex < frame.m_blocks.size(); ++blockIndex) {
			if(blockIndex == titleBlockIndex)
				continue;			// already written as the frame heading
			const SemanticBlock & block = frame.m_blocks[blockIndex];
			switch(block.m_type) {
				case SemanticBlockType::Text: {
					const QString text = blockText(block);
					if(!text.trimmed().isEmpty())
						out << blockTextFormatted(text) << "\n\n";
				} break;

				case SemanticBlockType::Table: {
					writeTable(out, block.m_table, imageDir, imageDirName, imageIndex, swatchCache);
				} break;

				case SemanticBlockType::Chart:
				case SemanticBlockType::Figure: {
					QString relImagePath = block.m_imagePath;
					if(relImagePath.isEmpty() && !block.m_imagePng.isEmpty()) {
						const QString imageName = QString("frame_%1_block_%2_%3.png")
							.arg(frameIndex + 1)
							.arg(blockIndex + 1)
							.arg(++imageIndex);
						QFile imageFile(imageDir.absoluteFilePath(imageName));
						if(imageFile.open(QIODevice::WriteOnly | QIODevice::Truncate))
							imageFile.write(block.m_imagePng);
						relImagePath = imageDirName + "/" + imageName;
					}
					if(!relImagePath.isEmpty()) {
						QString caption = block.m_caption.trimmed();
						if(caption.isEmpty())
							caption = QObject::tr("Figure");
						out << "image::" << relImagePath << "[" << caption << "]\n\n";
					}
				} break;

				case SemanticBlockType::PageBreak: {
					out << "<<<\n\n";
				} break;

				case SemanticBlockType::Unsupported:
				default:
					break;
			}
		}
	}

	return true;
}

} // namespace QtExt
