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

#include "QtExt_ReportFrameItemTable.h"

namespace QtExt {

ReportFrameItemTable::ReportFrameItemTable(Table* table, QPaintDevice* paintDevice, double width, double spaceAfter, double spaceBefore, bool canPageBreakAfter) :
	ReportFrameItemBase(paintDevice, width, spaceAfter, spaceBefore, canPageBreakAfter),
	m_table(table)
{
}

void ReportFrameItemTable::setCurrentRect() {
	m_currentRect = m_table->tableRect(m_paintDevice, m_width);
}

void ReportFrameItemTable::drawItem(QPainter* painter, QPointF& pos) {
	if (m_centered) {
		QSizeF tableSize = m_table->tableSize();
		double offset = (m_width - tableSize.width()) / 2.0;
		if (offset > 0) {
			QPointF centeredPos(pos.x() + offset, pos.y());
			m_table->drawTable(painter, centeredPos);
			return;
		}
	}
	m_table->drawTable(painter, pos);
}

void ReportFrameItemTable::appendSemanticBlocks(std::vector<SemanticBlock> & blocks) const {
	SemanticBlock block;
	block.m_type = SemanticBlockType::Table;
	block.m_subType = QStringLiteral("ReportFrameItemTable");
	if(m_table != nullptr) {
		// Ensure table geometry is up-to-date so export includes actual row/column sizes.
		auto * table = const_cast<Table*>(m_table);
		table->tableRect(m_paintDevice, m_width);
		block.m_table = m_table->exportModel();
	}
	blocks.push_back(block);
}

//ReportFrameItemBase* ReportFrameItemTable::clone() const {
//	ReportFrameItemTable* res = new ReportFrameItemTable(*this);
//	return res;
//} 

} // namespace QtExt
