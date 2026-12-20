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

#include "QtExt_ConstructionGraphicsSceneVertical.h"

#include <memory>

#include <QAbstractTextDocumentLayout>
#include <QTextBlock>
#include <QTextLayout>
#include <QGraphicsTextItem>
#include <QGraphicsSceneMouseEvent>
#include <QDebug>
#include <QTextDocument>
#include <QApplication>
#include <QStyle>
#include <QWidget>
#include <QPainter>

#include "QtExt_TextFrame.h"
#include "QtExt_GraphicsTextItemInRect.h"

namespace QtExt {

ConstructionGraphicsSceneVertical::ConstructionGraphicsSceneVertical(bool onScreen, QPaintDevice *device, QObject* parent) :
	ConstructionGraphicsSceneBase(onScreen, device, parent)
{
}

void ConstructionGraphicsSceneVertical::calculatePositions() {
	if(m_inputData.empty())
		return;

	const int BoundarySizePixel = 5;

	// get dimensions from sketch area and add boundaries in order to create inner frame
	int top = m_frame.top() + BoundarySizePixel;
	int bottom = m_frame.height() - BoundarySizePixel;
	m_constructionLeftPixel = m_frame.left() + BoundarySizePixel;
	m_constructionRightPixel = m_frame.width() - BoundarySizePixel;

	if (!m_onScreen) {
		top = static_cast<int>(m_frame.top() + BoundarySizePixel * m_resolution);
		bottom = static_cast<int>(m_frame.bottom() - BoundarySizePixel * m_resolution);
		m_constructionLeftPixel = static_cast<int>(m_frame.left() + BoundarySizePixel * m_resolution);
		m_constructionRightPixel = static_cast<int>(m_frame.width() - BoundarySizePixel * m_resolution);
	}

//	m_innerFrame.setRect(left, top, right - left, bottom - top);

	// set paint device and font
	std::unique_ptr<QTextDocument> textDocument(new QTextDocument);
	textDocument->documentLayout()->setPaintDevice(m_device);
	textDocument->setDefaultFont(m_axisTitleFont);

	// height in pixel for axes, description and boundary layer
	int axis_bottom;
	int axis_top;

	if (m_onScreen) {
		axis_bottom = 50;
		axis_top = 50;
		m_airLayerThicknessPixel = 2 * m_textHeight10;
	}
	else {
		axis_bottom = static_cast<int>(5 * m_resolution);
		axis_top = static_cast<int>(5 * m_resolution);
		m_airLayerThicknessPixel = static_cast<int>(10.0 * m_resolution);
	}
	if(!m_visibleBoundaryLabels) {
		m_airLayerThicknessPixel = 0;
	}

	// calculate height for construction in pixel
	int constructionBottomPixel = bottom - axis_bottom;
	int constructionTopPixel = top + axis_top;
	int constructionHeightPixel = constructionBottomPixel - constructionTopPixel - 2 * m_airLayerThicknessPixel;

	// resize vector for boundary positions
	m_layerBoundaryPositionsPixel.resize(m_inputData.size() + 1);
	m_layerBoundaryPositionsPixel[0] = constructionTopPixel + m_airLayerThicknessPixel; // top wall boundary

	// calculate scaling factor for wall coordinates in pixel/m
	m_ratioPixelPerMeter = constructionHeightPixel / m_constructionSizeMeter;

	// calculate boundary positions in pixel
	// the first layer must be at top - therefore order must be reversed
	std::reverse(m_inputData.begin(), m_inputData.end());
	std::swap(m_leftTopSideLabel, m_rightBottomSideLabel);
	int layerCount = m_inputData.size();
	for (int i=0; i<layerCount; ++i) {
		m_layerBoundaryPositionsPixel[i+1] = m_layerBoundaryPositionsPixel[i] + static_cast<int>(m_inputData[i].m_width * m_ratioPixelPerMeter);
	}
}

/*! Contains the properties of diagram lables.*/
struct LabelProperties {
	QString				m_text;		///< Label text.
	QRectF				m_brect;	///< Bounding rect.
	bool				m_fit;		///< Indicates if the label fits in the available space.
	QGraphicsTextItem*	m_textItem;	///< Text item for label.
	int					m_index;	///< Label index.
	/*! Standard constructor.*/
	LabelProperties() :
		m_fit(true),
		m_textItem(0),
		m_index(-1)
	{}
};

void ConstructionGraphicsSceneVertical::drawDimensions() {
	if(m_inputData.empty())
		return;

#ifdef Q_OS_MAC
		const double MACYShift = 10.0;
#endif

	setFont(m_tickFont);

	// store number of x positions
	const int countBoundaryPositions = (int)m_layerBoundaryPositionsPixel.size();

	// check if all dimensions fit between the helping lines,
	// and while at it, calculate text widths

	std::vector<LabelProperties> labelVectLeft;
	std::vector<LabelProperties> labelVectRight;
	double maxTextHeight(0);
	for (int i=0; i<countBoundaryPositions-1; ++i) {
		LabelProperties tempLabel;
		tempLabel.m_text = dimLabel(m_inputData[i].m_width);
		tempLabel.m_textItem = addText(tempLabel.m_text, m_dimensionFont);
		tempLabel.m_brect = tempLabel.m_textItem->boundingRect();
		tempLabel.m_index = i;
		maxTextHeight = std::max(maxTextHeight, tempLabel.m_brect.height());
		int width_available = m_layerBoundaryPositionsPixel[i+1] - m_layerBoundaryPositionsPixel[i] - 2 * m_distanceLineLabel;
		// check for fit between lines
		if (tempLabel.m_brect.width() > width_available) {
			tempLabel.m_fit = false;
			labelVectRight.push_back(tempLabel);
		}
		else {
			labelVectLeft.push_back(tempLabel);
		}
	}
	double linespacing = maxTextHeight;

	// calculate dim lines and labels
	double mainLineXPos = m_constructionRightPixel - linespacing;
	double secondLineXPos = m_constructionRightPixel - 2.1 * linespacing;

	// did we have a label too big for the available space?
	if (!labelVectRight.empty() && countBoundaryPositions > 1) {
		secondLineXPos = m_constructionRightPixel - 3.1 * linespacing;
	}

	// now update the inner frame i.e. the wall frame
	m_constructionRightPixel = secondLineXPos - linespacing;

	// some helping constants

	double yTop = m_layerBoundaryPositionsPixel.front();
	double yBottom = m_layerBoundaryPositionsPixel.back();

	// set appropriate pen for the dimensioning lines.

	// create text for labels
	for( size_t i=0, count=labelVectLeft.size(); i<count; ++i) {
		int index = labelVectLeft[i].m_index;
		double layer_pixwidth = m_layerBoundaryPositionsPixel[index+1] - m_layerBoundaryPositionsPixel[index];
		double ymiddle = m_layerBoundaryPositionsPixel[index] + layer_pixwidth / 2.0;
		double y_text = ymiddle + labelVectLeft[i].m_brect.width() / 2;

		QGraphicsTextItem* textItem = labelVectLeft[i].m_textItem;
		textItem->setFont(m_dimensionFont);
		textItem->setDefaultTextColor(contrastColor(m_backgroundColor, Qt::black));
		setAlignment(textItem->document(), Qt::AlignVCenter);
		double xpos = secondLineXPos - labelVectLeft[i].m_brect.height();

		textItem->setRotation(-90);

#ifdef Q_OS_MAC
		xpos += labelVectLeft[i].m_brect.height() / MACYShift;
#endif

		textItem->setPos(xpos, y_text);
	}

	for( size_t i=0, count=labelVectRight.size(); i<count; ++i) {
		int index = labelVectRight[i].m_index;
		double layer_pixwidth = m_layerBoundaryPositionsPixel[index+1] - m_layerBoundaryPositionsPixel[index];
		double ymiddle = m_layerBoundaryPositionsPixel[index] + layer_pixwidth / 2.0;
		double y_text = ymiddle + labelVectRight[i].m_brect.width() / 2;
		QGraphicsTextItem* textItem = labelVectRight[i].m_textItem;
		setAlignment(textItem->document(), Qt::AlignVCenter);
		textItem->setFont(m_dimensionFont);
		textItem->setDefaultTextColor(contrastColor(m_backgroundColor, Qt::black));
		if( i>0) {
			double yEndBefore = labelVectRight[i-1].m_textItem->pos().y() + labelVectRight[i-1].m_brect.width();
			if( y_text <= yEndBefore) {
				y_text = yEndBefore;
			}
		}
#ifdef Q_OS_MAC
		y_text += labelVectRight[i].m_brect.height() / MACYShift;
#endif
		textItem->setRotation(-90);

		textItem->setPos(secondLineXPos, y_text);

		//addLine(xmiddle, yo, x_text + labelVectRight[i].m_brect.width() / 2.0, ypos + 2 * dist, m_internalPens->m_dimlinePen);
		// add line which connects label with dimension line
		double textRectWidth = labelVectRight[i].m_brect.width();
		addLine(secondLineXPos, ymiddle, secondLineXPos + 2 * m_distanceLineLabel, y_text - textRectWidth / 2.0, m_internalPens->m_dimlinePen);
	}

	// put label on main dim line
	QString wallWidthText = dimLabel(m_constructionSizeMeter);
	QGraphicsTextItem* textItem = addText(wallWidthText, m_dimensionFont);
	int yMiddlePos = static_cast<int>((yTop + yBottom) / 2 + textItem->boundingRect().width() / 2);
	double xPosMainLabel = mainLineXPos - textItem->boundingRect().height();
#ifdef Q_OS_MAC
		xPosMainLabel += textItem->boundingRect().height() / MACYShift;
#endif
		textItem->setRotation(-90);
		m_internalStringItems->m_dimensionDescTextItem->setRotation(-90);
	textItem->setDefaultTextColor(contrastColor(m_backgroundColor, Qt::black));
	textItem->setPos(xPosMainLabel, yMiddlePos);

	m_internalStringItems->m_dimensionDescTextItem->setVisible(true);
	yMiddlePos = static_cast<int>((yTop + yBottom)/2 + m_internalStringItems->m_dimensionDescTextItem->boundingRect().width() / 2);

	m_internalStringItems->m_dimensionDescTextItem->setPos(mainLineXPos + m_distanceLineLabel, yMiddlePos);

	// draw dim helping lines

	// main dim line
	addLine(mainLineXPos, yTop - m_distanceLineLabel, mainLineXPos, yBottom + m_distanceLineLabel, m_internalPens-> m_dimlinePen);
	// second dim line
	addLine(secondLineXPos, yTop - m_distanceLineLabel, secondLineXPos, yBottom + m_distanceLineLabel, m_internalPens->m_dimlinePen);

	// half length of the oblique ticks, grows with the dimension font so the ticks stay recognizable
	int dist_diag = static_cast<int>(std::floor( std::max(m_distanceLineLabel * 0.7, linespacing * 0.25) ));
	for (int i=0; i<countBoundaryPositions; ++i) {
		int xstart = m_layerBoundaryPositionsPixel[i];
		int ystart = secondLineXPos + m_distanceLineLabel - linespacing;
		if (i==0 || i==countBoundaryPositions-1) {
			// draw outer lines
			addLine(ystart, xstart, mainLineXPos+m_distanceLineLabel, xstart, m_internalPens->m_dimlinePen);
			// also draw diagonals at outer lines
			addLine(mainLineXPos + dist_diag, xstart - dist_diag, mainLineXPos - dist_diag, xstart + dist_diag, m_internalPens->m_dimlinePen);
		}
		else {
			// draw inner lines
			addLine(ystart, xstart, secondLineXPos + m_distanceLineLabel, xstart, m_internalPens->m_dimlinePen);
		}

		// draw upper diagonals
		addLine(secondLineXPos + dist_diag, xstart - dist_diag, secondLineXPos - dist_diag, xstart + dist_diag, m_internalPens->m_dimlinePen);
	}
}

void ConstructionGraphicsSceneVertical::drawWall() {
	if(m_inputData.empty())
		return;

	int rectWidth = m_constructionRightPixel - m_constructionLeftPixel;

	// Draw material colors
	int hatchDist = 0;

	int markedLayer = m_markedLayer >= m_inputData.size() ? -1 : m_markedLayer;

	for (unsigned int i=1; i<m_layerBoundaryPositionsPixel.size(); ++i) {
		int top = m_layerBoundaryPositionsPixel[i-1];
		int height = m_layerBoundaryPositionsPixel[i] - top;

		QtExt::HatchingType hatching = m_inputData[i-1].m_hatch;
		if (int(i-1) == markedLayer) {
			//hatchDist = std::max(width / 20, (int)(m_internalPens->m_hatchingPen.widthF() * 3));
			hatchDist = 10;
			hatching = QtExt::HT_LinesObliqueLeftToRight;
			m_internalPens->m_hatchingPen.setColor(QtExt::contrastColor(m_inputData[i-1].m_color, Qt::black));
		}

		QGraphicsRectItem* rectItem = addHatchedRect(m_constructionLeftPixel, top, rectWidth, height, hatching, hatchDist, m_internalPens->m_hatchingPen,
						   QPen(m_inputData[i-1].m_color), QBrush(m_inputData[i-1].m_color));
		rectItem->setFlag(QGraphicsItem::ItemIsSelectable, true);
		rectItem->setData(0, i-1);

		if(m_visibleMaterialNames) {
			QGraphicsTextItem* materialName = addText(m_inputData[i-1].m_name, m_tickFont);
			materialName->setZValue(2);
			setAlignment(materialName->document(), Qt::AlignVCenter);
			materialName->document()->setTextWidth(rectWidth);
			materialName->setDefaultTextColor(QtExt::contrastColor(m_inputData[i-1].m_color, Qt::black));
			double textWidth = materialName->document()->idealWidth();

/*
			materialName->setRotation(-90);
*/

			//int xpos = left + (width - materialName->boundingRect().height()) / 2.0;
			//int ypos = yb - (rectHeight - textWidth) / 2.0;
			int xpos = m_constructionRightPixel - (rectWidth + textWidth) / 2.0;
			int ypos = top + (height - materialName->boundingRect().height()) / 2.0;
			materialName->setPos(xpos, ypos);

			materialName->setVisible(materialName->boundingRect().height() < height - 2);


		}
	}

	// draw outside wall lines twice as thick

	addLine(m_constructionLeftPixel, m_layerBoundaryPositionsPixel.front(), m_constructionRightPixel, m_layerBoundaryPositionsPixel.front(), m_internalPens->m_vborderPen);
	addLine(m_constructionLeftPixel, m_layerBoundaryPositionsPixel.back(), m_constructionRightPixel, m_layerBoundaryPositionsPixel.back(), m_internalPens->m_vborderPen);

	addLine(m_constructionLeftPixel + m_internalPens->m_hborderPen.width(), m_layerBoundaryPositionsPixel.front(), m_constructionLeftPixel + m_internalPens->m_hborderPen.width(), m_layerBoundaryPositionsPixel.back(),
			m_internalPens->m_hborderPen);
	addLine(m_constructionRightPixel, m_layerBoundaryPositionsPixel.front(), m_constructionRightPixel, m_layerBoundaryPositionsPixel.back(), m_internalPens->m_hborderPen);


	// draw inside/outside text

	if(m_visibleBoundaryLabels) {
		QGraphicsTextItem* outsideLeft = addText(m_leftTopSideLabel, m_tickFont);
		setAlignment(outsideLeft->document(), Qt::AlignVCenter);
		//outsideLeft->document()->setTextWidth(m_xpos.front());
		double textHeight = outsideLeft->boundingRect().height();
		outsideLeft->setPos((m_constructionRightPixel + m_constructionLeftPixel - outsideLeft->boundingRect().width()) / 2, m_layerBoundaryPositionsPixel.front() - textHeight - textHeight * 0.1);
		outsideLeft->setDefaultTextColor(contrastColor(m_backgroundColor, Qt::black));


		QGraphicsTextItem* insideRight = addText(m_rightBottomSideLabel, m_tickFont);
		setAlignment(insideRight->document(), Qt::AlignVCenter);
		//int outerBond = m_frame.width() - m_xpos.back();
		//insideRight->document()->setTextWidth(outerBond);
		textHeight = insideRight->boundingRect().height();
		insideRight->setPos((m_constructionRightPixel + m_constructionLeftPixel - insideRight->boundingRect().width()) / 2, m_layerBoundaryPositionsPixel.back() + textHeight * 0.1);
		insideRight->setDefaultTextColor(contrastColor(m_backgroundColor, Qt::black));

	}

}

void ConstructionGraphicsSceneVertical::drawMarkerLines() {
	if(m_lineMarker.empty())
		return;

	const int yTop = m_layerBoundaryPositionsPixel.front();

	int number = 1;
	qreal lastWidth = 0;
	for(const auto& line : m_lineMarker) {
		QPen pen = line.m_pen;
		pen.setWidthF(pen.widthF() * m_resolution);
		int pos = (number-1) % 2;
		double reversePos = m_constructionSizeMeter - line.m_pos;
		int ypos = yTop + static_cast<int>(reversePos * m_ratioPixelPerMeter);
		addLine(m_constructionLeftPixel, ypos, m_constructionRightPixel, ypos, pen);

		// numbering
		if(!line.m_name.isEmpty()) {
			QGraphicsTextItem* numberText = addTextInRect(line.m_name, m_axisTitleFont);
			setAlignment(numberText->document(), Qt::AlignVCenter);
			//		int textWidth = numberText->document()->idealWidth();
			int textHeight = numberText->boundingRect().height();
			numberText->setPos( (m_constructionRightPixel - m_constructionLeftPixel) / 4 + pos * (lastWidth + 2), ypos - (textHeight / 2));
			numberText->setDefaultTextColor(contrastColor(m_backgroundColor, Qt::black));
			lastWidth = numberText->boundingRect().width();
		}
		++number;
	}
}

void ConstructionGraphicsSceneVertical::drawMarkerArea() {
	if(!m_areaMarker.valid())
		return;

	const int yTop = m_layerBoundaryPositionsPixel.front();

	QPen pen = m_areaMarker.m_framePen;
	pen.setWidthF(pen.widthF() * m_resolution);
	double reversePosEnd = m_constructionSizeMeter - m_areaMarker.m_start;
	double reversePosStart = m_constructionSizeMeter - m_areaMarker.m_end;
	int yposStart = yTop + static_cast<int>(reversePosStart * m_ratioPixelPerMeter);
	int yposEnd = yTop + static_cast<int>(reversePosEnd * m_ratioPixelPerMeter);

	int hatchDist = std::max((yposEnd - yposStart) / 20, (int)(m_internalPens->m_hatchingPen.widthF() * 3));
	m_internalPens->m_hatchingPen.setColor( Qt::gray);

	QGraphicsRectItem* rectItem = addHatchedRect(m_constructionLeftPixel, yposStart,
												 m_constructionRightPixel - m_constructionLeftPixel, yposEnd - yposStart, QtExt::HT_CrossHatchOblique, hatchDist, m_internalPens->m_hatchingPen,
												 pen, m_areaMarker.m_areaBrush);
	rectItem->setFlag(QGraphicsItem::ItemIsSelectable, false);

}


} // namespace QtExt
