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

#include "QtExt_TextProperties.h"

#include <memory>

#include <QTextDocument>
#include <QAbstractTextDocumentLayout>
#include <QTextBlock>

namespace QtExt {

TextProperties::TextProperties(const QString& fontFamily, int fontPointSize,
							   QTextDocument* textDocument, QPaintDevice* paintDevice,
							   HeightMeasurementMode heightMeasurementMode) :
	m_normalFont(fontFamily, fontPointSize),
	m_heightMeasurementMode(heightMeasurementMode)
{
	m_normalFont.setKerning(false);
	update(textDocument, paintDevice);
}

void TextProperties::update(QTextDocument* textDocument, QPaintDevice* paintDevice) {

	Q_ASSERT(textDocument);
	std::unique_ptr<QTextDocument> m_textDocument(textDocument->clone());
	if( paintDevice)
		m_textDocument->documentLayout()->setPaintDevice(paintDevice);
	m_textDocument->setDefaultFont(m_normalFont);

	const QString testString = QStringLiteral(
		"QWERTZUIOP\u00dcASDFGHJKL\u00d6\u00c4YXCVBNM;:_"
		"qwertzuiop\u00fcasdfghjkl\u00f6\u00e4yxcvbnm,.-"
	);

	auto assignTextSize = [&](const QString & htmlText, TextSizes & target) {
		m_textDocument->setHtml(htmlText);
		m_textDocument->idealWidth(); // forces creating of layout and text lines

		const QTextBlock block = m_textDocument->firstBlock();
		QTextLayout* layout = block.layout();
		if (layout == nullptr || layout->lineCount() == 0) {
			target.height = 0;
			target.ascent = 0;
			target.descent = 0;
			return;
		}

		const QTextLine firstLine = layout->lineAt(0);
		target.ascent = firstLine.ascent();
		target.descent = firstLine.descent();

		if (m_heightMeasurementMode == HMM_BlockBoundingRect)
			target.height = m_textDocument->documentLayout()->blockBoundingRect(block).height();
		else
			target.height = firstLine.height();
	};

	assignTextSize(testString, m_textNormal);
	assignTextSize(QString("<h1>%1</h1>").arg(testString), m_textH1);
	assignTextSize(QString("<h2>%1</h2>").arg(testString), m_textH2);
	assignTextSize(QString("<h3>%1</h3>").arg(testString), m_textH3);
	assignTextSize(QString("<h4>%1</h4>").arg(testString), m_textH4);
	assignTextSize(QString("<small>%1</small>").arg(testString), m_textSmall);
}

} // namespace QtExt {
