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

#include "QtExt_ReportFrameItemImage.h"

#include <QBuffer>
#include <QPixmap>
#include <QPainter>

namespace QtExt {

ReportFrameItemImage::ReportFrameItemImage(const QPixmap* pixmap, QPaintDevice* paintDevice, double width, double spaceAfter, double spaceBefore, bool canPageBreakAfter, double maxHeight) :
	ReportFrameItemBase(paintDevice, width, spaceAfter, spaceBefore, canPageBreakAfter),
	m_image(pixmap),
	m_maxHeight(maxHeight)
{
}

void ReportFrameItemImage::setCurrentRect() {
	QPixmap pixmap = m_image->scaledToWidth(m_width);

	// Height should not be bigger then width of image, unless the caller named a limit of its own - a figure
	// that fills a page is taller than wide.
	double heightLimit = (m_maxHeight > 0) ? m_maxHeight : m_width;
	if (pixmap.height() > heightLimit)
		pixmap = m_image->scaledToHeight(heightLimit);

	m_currentRect = pixmap.rect();
}

void ReportFrameItemImage::drawItem(QPainter* painter, QPointF& pos) {
	QRect painterRect(pos.x(), pos.y(), m_currentRect.width(), m_currentRect.height());
	painter->drawPixmap(painterRect, *m_image);
}

void ReportFrameItemImage::appendSemanticBlocks(std::vector<SemanticBlock> & blocks) const {
	SemanticBlock block;
	block.m_type = SemanticBlockType::Figure;
	block.m_subType = QStringLiteral("ReportFrameItemImage");
	// The pixmap is passed on unscaled: setCurrentRect() shrinks it to the page, and an export that is not
	// printed on that page has no reason to inherit the limit.
	if(m_image != nullptr && !m_image->isNull()) {
		QBuffer buffer(&block.m_imagePng);
		if(buffer.open(QIODevice::WriteOnly))
			m_image->save(&buffer, "PNG");
	}
	blocks.push_back(block);
}

} // namespace QtExt
