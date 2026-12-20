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

#include "QtExt_ReportFrameItemBand.h"

#include <QPainter>

namespace QtExt {

ReportFrameItemBand::ReportFrameItemBand(QPaintDevice *paintDevice, double width, double height,
										 const QColor &color, const QColor &ruleColor, double ruleHeight) :
	ReportFrameItemBase(paintDevice, width),
	m_height(height),
	m_color(color),
	m_ruleColor(ruleColor),
	m_ruleHeight(ruleHeight)
{
}


void ReportFrameItemBand::setCurrentRect() {
	m_currentRect = QRectF(0, 0, m_width, m_height);
}


void ReportFrameItemBand::drawItem(QPainter *painter, QPointF &pos) {
	if (m_height <= 0 || m_width <= 0 || !m_color.isValid())
		return;

	painter->fillRect(QRectF(pos.x(), pos.y(), m_width, m_height), m_color);

	if (m_ruleColor.isValid() && m_ruleHeight > 0)
		painter->fillRect(QRectF(pos.x(), pos.y(), m_width, m_ruleHeight), m_ruleColor);
}


void ReportFrameItemBand::appendSemanticBlocks(std::vector<SemanticBlock> & /*blocks*/) const {
}

} // namespace QtExt
