#include "QtExt_ReportFrameItemFigure.h"

#include <QPainter>

namespace QtExt {

const double ReportFrameItemFigure::UNITS = 540;


ReportFrameItemFigure::ReportFrameItemFigure(QPaintDevice * paintDevice, double width, double unitHeight,
											 const PaintFunction & paint, double spaceAfter, double spaceBefore,
											 bool canPageBreakAfter, double unitWidth) :
	ReportFrameItemBase(paintDevice, width, spaceAfter, spaceBefore, canPageBreakAfter),
	m_unitHeight(unitHeight),
	m_unitWidth(unitWidth > 0 ? unitWidth : UNITS),
	m_paint(paint)
{
}


void ReportFrameItemFigure::setCurrentRect() {
	m_currentRect = QRectF(0, 0, m_width, m_unitHeight * m_width / m_unitWidth);
}


void ReportFrameItemFigure::drawItem(QPainter * painter, QPointF & pos) {
	if (!m_paint || m_width <= 0)
		return;
	painter->save();
	painter->translate(pos);
	painter->scale(m_width / m_unitWidth, m_width / m_unitWidth);
	painter->setRenderHint(QPainter::Antialiasing, true);
	painter->setRenderHint(QPainter::TextAntialiasing, true);
	m_paint(*painter);
	painter->restore();
}


void ReportFrameItemFigure::appendSemanticBlocks(std::vector<SemanticBlock> & blocks) const {
	SemanticBlock block;
	block.m_type = SemanticBlockType::Figure;
	block.m_subType = QStringLiteral("QtExt::ReportFrameItemFigure");
	renderItemToPng(block.m_imagePng);
	blocks.push_back(block);
}

} // namespace QtExt
