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

#include "QtExt_ReportFrameItemBase.h"

#include <algorithm>
#include <cmath>
#include <typeinfo>

#include <QBuffer>
#include <QImage>
#include <QPainter>

namespace QtExt {

namespace {

int dpiToDotsPerMeter(int dpi) {
	return dpi > 0 ? static_cast<int>(std::round(dpi / 0.0254)) : 0;
}

}

ReportFrameItemBase::ReportFrameItemBase(QPaintDevice* paintDevice, double width, double spaceAfter, double spaceBefore, bool canPageBreakAfter) :
	m_paintDevice(paintDevice),
	m_width(width),
	m_visible(true),
	m_spaceBefore(spaceBefore),
	m_spaceAfter(spaceAfter),
	m_xPos(0),
	m_canPageBreakAfter(canPageBreakAfter),
	m_noYStep(false),
	m_oldXPos(0)
{
}

ReportFrameItemBase::~ReportFrameItemBase() {}

QRectF ReportFrameItemBase::rect() {
	setCurrentRect();
	double height = m_currentRect.height() + m_spaceBefore + m_spaceAfter;
	return QRectF(m_currentRect.left(), m_currentRect.top(), m_currentRect.width(), height);
}

void ReportFrameItemBase::draw(QPainter* painter, QPointF& pos) {
	// before the item, because setEndPos() moves pos past it
	if(m_drawItemRect) {
		painter->save();
		QPen pen(Qt::red);
		pen.setWidth(10);
		double height = m_currentRect.height() + m_spaceBefore + m_spaceAfter;
		QRectF rect(m_xPos, pos.y(), m_currentRect.width(), height);
		painter->drawRect(rect);
		painter->restore();
	}

	setStartPos(pos);
	drawItem(painter, pos);
	setEndPos(pos);
}

void ReportFrameItemBase::setVisible(bool visible) {
	m_visible = visible;
}

void ReportFrameItemBase::setNoYStep(bool noYStep) {
	m_noYStep = noYStep;
	if(m_noYStep)
		m_canPageBreakAfter = false;
}

bool ReportFrameItemBase::noYStep() const {
	return m_noYStep;
}

std::string ReportFrameItemBase::posText() const {
	std::string res = typeid(*this).name() + std::string("\n");
	res += "b: " + std::to_string(m_spaceBefore) + "\n";
	res += "h: " + std::to_string(m_currentRect.height()) + "\n";
	res += "a: " + std::to_string(m_spaceAfter) + "\n\n";
	return res;
}

void ReportFrameItemBase::appendSemanticBlocks(std::vector<SemanticBlock> & blocks) const {
	SemanticBlock block;
	block.m_type = SemanticBlockType::Unsupported;
	block.m_subType = typeid(*this).name();
	blocks.push_back(block);
}

bool ReportFrameItemBase::renderItemToPng(QByteArray & pngData) const {
	auto * self = const_cast<ReportFrameItemBase*>(this);
	self->setCurrentRect();

	const int width = std::max(1, static_cast<int>(self->m_currentRect.width()));
	const int height = std::max(1, static_cast<int>(self->m_currentRect.height()));

	QImage image(width, height, QImage::Format_ARGB32_Premultiplied);
	image.fill(Qt::white);
	if(self->m_paintDevice != nullptr) {
		const int dotsPerMeterX = dpiToDotsPerMeter(self->m_paintDevice->logicalDpiX());
		const int dotsPerMeterY = dpiToDotsPerMeter(self->m_paintDevice->logicalDpiY());
		if(dotsPerMeterX > 0)
			image.setDotsPerMeterX(dotsPerMeterX);
		if(dotsPerMeterY > 0)
			image.setDotsPerMeterY(dotsPerMeterY);
	}

	QPainter painter(&image);
	QPointF pos(0, 0);
	self->drawItem(&painter, pos);
	painter.end();

	pngData.clear();
	QBuffer buffer(&pngData);
	if(!buffer.open(QIODevice::WriteOnly))
		return false;
	return image.save(&buffer, "PNG");
}


void ReportFrameItemBase::setInternals(ReportFrameItemBase* item) const {
	Q_ASSERT(item != nullptr);
	item->m_paintDevice = m_paintDevice;
	item->m_currentRect = m_currentRect;
	item->m_width = m_width;
	item->m_visible = m_visible;
	item->m_spaceBefore = m_spaceBefore;
	item->m_spaceAfter = m_spaceAfter;
	item->m_xPos = m_xPos;
	item->m_canPageBreakAfter = m_canPageBreakAfter;
}


void ReportFrameItemBase::setStartPos(QPointF& pos) {
	pos.ry() += m_spaceBefore;
	m_oldXPos = pos.x();
	pos.rx() = m_xPos;
}

void ReportFrameItemBase::setEndPos(QPointF& pos) {
	if(!m_noYStep)
		pos.ry() += m_spaceAfter + m_currentRect.height();
	pos.rx() = m_oldXPos;
}

bool ReportFrameItemBase::drawItemRect() const {
	return m_drawItemRect;
}

void ReportFrameItemBase::setDrawItemRect(bool newDrawItemRect) {
	m_drawItemRect = newDrawItemRect;
}

} // namespace QtExt
