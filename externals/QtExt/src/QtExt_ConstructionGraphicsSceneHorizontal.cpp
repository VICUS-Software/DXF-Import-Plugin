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

#include "QtExt_ConstructionGraphicsSceneHorizontal.h"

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


ConstructionGraphicsSceneHorizontal::ConstructionGraphicsSceneHorizontal(bool onScreen, QPaintDevice *device, QObject* parent) :
	ConstructionGraphicsSceneBase(onScreen, device, parent)
{
}


void ConstructionGraphicsSceneHorizontal::calculatePositions() {
	if(m_inputData.empty())
		return;

	// get axis text geometry
	int leftAxisMargins = m_textHeight10;
	int rightAxisMargins = m_textHeight10;
	m_constructionTopPixel = m_frame.top() + 5;
	m_constructionBottomPixel = m_frame.height() - 15;

	if (!m_onScreen) {
		m_constructionTopPixel = static_cast<int>(m_frame.top() + 5 * m_resolution);
		m_constructionBottomPixel = static_cast<int>(m_frame.bottom() - 5 * m_resolution);
	}

	std::unique_ptr<QTextDocument> textDocument(new QTextDocument);
	textDocument->documentLayout()->setPaintDevice(m_device);
	textDocument->setDefaultFont(m_axisTitleFont);

	// on screen, we always keep space at the top and bottom
	leftAxisMargins = 0;
	rightAxisMargins = 0;

	int left = m_frame.left() + leftAxisMargins;
	int right = m_frame.width() - rightAxisMargins;
	int width = right - left;
//	m_innerFrame.setRect(left, top, right - left, bottom - top);

	// width in pixel for axes, description and boundary layer
	int axis_left;
	int axis_right; // for axes and description

	if (m_onScreen) {
		axis_left = 40;
		axis_right = 50;
		m_airLayerThicknessPixel = static_cast<int>(std::max(width * 0.03, 10.0));
	} else {
		axis_left = static_cast<int>(5 * m_resolution);
		axis_right = static_cast<int>(5 * m_resolution);
		m_airLayerThicknessPixel = static_cast<int>(std::max(width * 0.03, 10.0 * m_resolution));
	}
	if(!m_visibleBoundaryLabels) {
		m_airLayerThicknessPixel = 0;
	}

	int constructionLeftPixel = left + axis_left;
	int constructionRightPixel = right - axis_right;

	// calculate width of wall itself in pixdel
	int constructionWidthPixel = constructionRightPixel - constructionLeftPixel - 2 * m_airLayerThicknessPixel;

	// resize vector for x positions
	m_layerBoundaryPositionsPixel.resize(m_inputData.size() + 1);
	m_layerBoundaryPositionsPixel[0] = constructionLeftPixel + m_airLayerThicknessPixel; // left wall boundary

	// calculate scaling factor for wall coordinates in pixel/m
	m_ratioPixelPerMeter = constructionWidthPixel / m_constructionSizeMeter;
	// calculate layer thicknesses in pixel and store x positions
	for (int i=0; i<m_inputData.size(); ++i) {
		m_layerBoundaryPositionsPixel[i+1] = m_layerBoundaryPositionsPixel[i] + static_cast<int>(m_inputData[i].m_width * m_ratioPixelPerMeter);
	}
}

void ConstructionGraphicsSceneHorizontal::drawDimensions() {
	if(m_inputData.empty())
		return;

#ifdef Q_OS_MAC
		const double MACYShift = 10.0;
#endif

	setFont(m_tickFont);

	// store number of x positions
	const int n = (int)m_layerBoundaryPositionsPixel.size();
	// with a single layer only the total width is shown, the layer dimension line would repeat it
	const bool layerDimensions = (n > 2);

	// check if all dimensions fit between the helping lines,
	// and while at it, calculate text widths

	std::vector<LabelProperties> labelVectTop;
	std::vector<LabelProperties> labelVectBottom;
	double maxTextHeight(0);
	for (int i=0; layerDimensions && i<n-1; ++i) {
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
			labelVectBottom.push_back(tempLabel);
		} else {
			labelVectTop.push_back(tempLabel);
		}
	}
	if (!layerDimensions) {
		QGraphicsTextItem * testItem = addText(dimLabel(m_constructionSizeMeter), m_dimensionFont);
		maxTextHeight = testItem->boundingRect().height();
		removeItem(testItem);
		delete testItem;
	}
	double linespacing = maxTextHeight;

	// calculate dim lines and labels
	std::vector<double> ylines;
	double linePos = m_constructionBottomPixel - linespacing;
	ylines.push_back(linePos);		// main dim line
	double yo = m_constructionBottomPixel - 2.1 * linespacing;
	if (layerDimensions)
		ylines.push_back(yo);		// secondary dim line


	// did we have a label too big for the available space?
	if (!labelVectBottom.empty() && n > 1) {
		yo = m_constructionBottomPixel - 3.1 * linespacing;
		ylines.back() = yo;	// secondary dim line
	}

	// now update the inner frame i.e. the wall frame
	m_constructionBottomPixel = ylines.back() - linespacing;

	// some helping constants
	double yu = ylines.front();

	double xl = m_layerBoundaryPositionsPixel.front();
	double xr = m_layerBoundaryPositionsPixel.back();

	// set appropriate pen for the dimensioning lines.

	for( size_t i=0, count=labelVectTop.size(); i<count; ++i) {
		int index = labelVectTop[i].m_index;
		double layer_pixwidth = m_layerBoundaryPositionsPixel[index+1] - m_layerBoundaryPositionsPixel[index];
		double xmiddle = m_layerBoundaryPositionsPixel[index] + layer_pixwidth / 2.0;
		double x_text = xmiddle - labelVectTop[i].m_brect.width() / 2;

		QGraphicsTextItem* textItem = labelVectTop[i].m_textItem;
		textItem->setFont(m_dimensionFont);
		textItem->setDefaultTextColor(contrastColor(m_backgroundColor, Qt::black));
		setAlignment(textItem->document(), Qt::AlignVCenter);
		double ypos = yo - labelVectTop[i].m_brect.height();
#ifdef Q_OS_MAC
		ypos += labelVectTop[i].m_brect.height() / MACYShift;
#endif
		textItem->setPos(x_text, ypos);

	}
	for( size_t i=0, count=labelVectBottom.size(); i<count; ++i) {
		int index = labelVectBottom[i].m_index;
		double layer_pixwidth = m_layerBoundaryPositionsPixel[index+1] - m_layerBoundaryPositionsPixel[index];
		double xmiddle = m_layerBoundaryPositionsPixel[index] + layer_pixwidth / 2.0;
		double x_text = xmiddle - labelVectBottom[i].m_brect.width() / 2;
		QGraphicsTextItem* textItem = labelVectBottom[i].m_textItem;
		setAlignment(textItem->document(), Qt::AlignVCenter);
		textItem->setFont(m_dimensionFont);
		textItem->setDefaultTextColor(contrastColor(m_backgroundColor, Qt::black));
		double ypos = yo;
		if( i>0) {
			double xEndBefore = labelVectBottom[i-1].m_textItem->pos().x() + labelVectBottom[i-1].m_brect.width();
			if( x_text <= xEndBefore) {
				x_text = xEndBefore;
			}
		}
#ifdef Q_OS_MAC
		ypos += labelVectBottom[i].m_brect.height() / MACYShift;
#endif
		textItem->setPos(x_text, ypos);

		addLine(xmiddle, yo, x_text + labelVectBottom[i].m_brect.width() / 2.0, ypos + 2 * m_distanceLineLabel, m_internalPens->m_dimlinePen);
	}

	// put label on main dim line
	QString wallWidthText = dimLabel(m_constructionSizeMeter);
	QGraphicsTextItem* textItem = addText(wallWidthText, m_dimensionFont);
	int xw = static_cast<int>((xl + xr) / 2 - textItem->boundingRect().width() / 2);
	double ypos = yu - textItem->boundingRect().height();
#ifdef Q_OS_MAC
		ypos += textItem->boundingRect().height() / MACYShift;
#endif
	textItem->setDefaultTextColor(contrastColor(m_backgroundColor, Qt::black));
	textItem->setPos(xw, ypos);

	m_internalStringItems->m_dimensionDescTextItem->setVisible(true);
	xw = static_cast<int>((xl + xr)/2 - m_internalStringItems->m_dimensionDescTextItem->boundingRect().width() / 2);

	m_internalStringItems->m_dimensionDescTextItem->setPos(xw, yu + m_distanceLineLabel);

	// draw dim helping lines

	// lower dim line
	addLine(xl - m_distanceLineLabel, yu, xr + m_distanceLineLabel, yu, m_internalPens-> m_dimlinePen);
	// upper dim line
	if (layerDimensions)
		addLine(xl - m_distanceLineLabel, yo, xr + m_distanceLineLabel, yo, m_internalPens->m_dimlinePen);

	// half length of the oblique ticks, grows with the dimension font so the ticks stay recognizable
	int dist_diag = static_cast<int>(std::floor( std::max(m_distanceLineLabel * 0.7, linespacing * 0.25) ));
	for (int i=0; i<n; ++i) {
		int xstart = m_layerBoundaryPositionsPixel[i];
		int ystart = m_constructionBottomPixel + m_distanceLineLabel;
		if (i==0 || i==n-1) {
			// draw outer lines
			addLine(xstart, ystart, xstart, yu+m_distanceLineLabel, m_internalPens->m_dimlinePen);
			// also draw diagonals at outer lines
			addLine(xstart - dist_diag, yu + dist_diag, xstart + dist_diag, yu - dist_diag, m_internalPens->m_dimlinePen);
		}
		else {
			// draw inner lines
			addLine(xstart, ystart, xstart, yo + m_distanceLineLabel, m_internalPens->m_dimlinePen);
		}

		// draw upper diagonals
		if (layerDimensions)
			addLine(xstart - dist_diag, yo + dist_diag, xstart + dist_diag, yo - dist_diag, m_internalPens->m_dimlinePen);
	}
}

/*! Line colour on a layer of the given colour: blended towards white on dark layers, towards black on light ones.
	\param share Share of white/black [0..1], higher values give more contrast.
*/
static QColor screenLineColor(const QColor & layerColor, double share) {
	const QColor target = layerColor.lightnessF() < 0.5 ? QColor(Qt::white) : QColor(Qt::black);
	return QColor::fromRgbF(layerColor.redF() + (target.redF() - layerColor.redF()) * share,
							layerColor.greenF() + (target.greenF() - layerColor.greenF()) * share,
							layerColor.blueF() + (target.blueF() - layerColor.blueF()) * share);
}


void ConstructionGraphicsSceneHorizontal::drawWall() {
	if(m_inputData.empty())
		return;

	const int yt = m_constructionTopPixel;
	const int yb = m_constructionBottomPixel;
	const int xl = m_layerBoundaryPositionsPixel.front();
	const int xr = m_layerBoundaryPositionsPixel.back();

	int rectHeight = yb - yt;

	// Draw material colors
	// one line distance for all layers, a fraction of the drawing height (about 1.5 mm in the construction report,
	// whose isometry and legend use the same)
	int hatchDist = std::max(2, rectHeight / 18);

	int markedLayer = m_markedLayer >= m_inputData.size() ? -1 : m_markedLayer;

	for (unsigned int i=1; i<m_layerBoundaryPositionsPixel.size(); ++i) {
		int left = m_layerBoundaryPositionsPixel[i-1];
		int width = m_layerBoundaryPositionsPixel[i] - left;

		QtExt::HatchingType hatching = m_inputData[i-1].m_hatch;
		// the insulation symbol scales with the layer thickness instead
		int layerHatchDist = hatching == QtExt::HT_InsulationHatch ? 0 : hatchDist;
		// on screen the hatching is a faint line in the layer colour, lighter on dark layers
		QPen hatchPen(m_internalPens->m_hatchingPen);
		if (m_onScreen)
			hatchPen.setColor(screenLineColor(m_inputData[i-1].m_color, 0.3));
		if (int(i-1) == markedLayer) {
			layerHatchDist = std::max(width / 20, (int)(hatchPen.widthF() * 3));
			hatching = QtExt::HT_LinesObliqueLeftToRight;
			hatchPen.setColor(QtExt::contrastColor(m_inputData[i-1].m_color, Qt::black));
		}

		QGraphicsRectItem* rectItem = addHatchedRect(left, yt, width, rectHeight, hatching, layerHatchDist, hatchPen,
						   QPen(m_inputData[i-1].m_color), QBrush(m_inputData[i-1].m_color));
		rectItem->setFlag(QGraphicsItem::ItemIsSelectable, true);
		rectItem->setData(0, i-1);

		if(m_visibleMaterialNames) {
			QGraphicsTextItem* materialName = addText(m_inputData[i-1].m_name, m_tickFont);
			materialName->setZValue(2);
			setAlignment(materialName->document(), Qt::AlignVCenter);
			materialName->document()->setTextWidth(rectHeight);
			materialName->setDefaultTextColor(QtExt::contrastColor(m_inputData[i-1].m_color, Qt::black));
			double textWidth = materialName->document()->idealWidth();

			materialName->setRotation(-90);

			int xpos = left + (width - materialName->boundingRect().height()) / 2.0;
			int ypos = yb - (rectHeight - textWidth) / 2.0;
			materialName->setPos(xpos, ypos);

			const bool fits = materialName->boundingRect().height() < width - 2;
			materialName->setVisible(fits);
			// on screen the name gets a patch of the layer colour, so the hatching does not run through the text
			if (m_onScreen && fits && hatching != QtExt::HT_NoHatch) {
				const qreal pad = materialName->boundingRect().height() * 0.25;
				QGraphicsRectItem * patch = addRect(QRectF(xpos, ypos - textWidth - pad,
														   materialName->boundingRect().height(), textWidth + 2 * pad),
													Qt::NoPen, QBrush(m_inputData[i-1].m_color));
				patch->setZValue(1);
			}
		}
	}

	// thin lines between the layers, the light tints alone do not separate them
	QPen layerBoundary(m_internalPens->m_vborderPen);
	layerBoundary.setWidthF(m_internalPens->m_vborderPen.widthF() * 0.5);
	for (unsigned int i=1; i+1<m_layerBoundaryPositionsPixel.size(); ++i) {
		if (m_onScreen)
			layerBoundary.setColor(screenLineColor(m_inputData[i].m_color, 0.55));
		addLine(m_layerBoundaryPositionsPixel[i], yt, m_layerBoundaryPositionsPixel[i], yb, layerBoundary);
	}

	// draw outside wall lines twice as thick
	addLine(xl, yt, xl, yb, m_internalPens->m_vborderPen);
	addLine(xr, yt, xr, yb, m_internalPens->m_vborderPen);

	addLine(xl, yt + m_internalPens->m_hborderPen.width(), xr, yt + m_internalPens->m_hborderPen.width(), m_internalPens->m_hborderPen);
	addLine(xl, yb, xr, yb, m_internalPens->m_hborderPen);

	// draw inside/outside text
	if(m_visibleBoundaryLabels && m_verticalBoundaryLabels) {
		// vertical (rotated -90°) labels, centered in the margin areas
		// After -90° rotation: unrotated width becomes vertical extent (upward from pos.y),
		// unrotated height becomes horizontal extent (rightward from pos.x).
		int rectHeight = yb - yt;

		QGraphicsTextItem* outsideLeft = addText(m_leftTopSideLabel, m_axisTitleFont);
		outsideLeft->setDefaultTextColor(contrastColor(m_backgroundColor, Qt::black));
		outsideLeft->document()->setTextWidth(rectHeight);
		setAlignment(outsideLeft->document(), Qt::AlignCenter);
		outsideLeft->setRotation(-90);
		double th = outsideLeft->document()->size().height();
		outsideLeft->setPos((m_layerBoundaryPositionsPixel.front() - th) / 2, yb);

		QGraphicsTextItem* insideRight = addText(m_rightBottomSideLabel, m_axisTitleFont);
		insideRight->setDefaultTextColor(contrastColor(m_backgroundColor, Qt::black));
		insideRight->document()->setTextWidth(rectHeight);
		setAlignment(insideRight->document(), Qt::AlignCenter);
		insideRight->setRotation(-90);
		th = insideRight->document()->size().height();
		int outerBond = m_frame.width() - m_layerBoundaryPositionsPixel.back();
		insideRight->setPos(m_layerBoundaryPositionsPixel.back() + (outerBond - th) / 2, yb);
	}
	else if(m_visibleBoundaryLabels) {
		QGraphicsTextItem* outsideLeft = addText(m_leftTopSideLabel, m_tickFont);
		setAlignment(outsideLeft->document(), Qt::AlignVCenter);
		outsideLeft->document()->setTextWidth(m_layerBoundaryPositionsPixel.front());
		double textWidth = outsideLeft->document()->idealWidth();
		outsideLeft->setPos((m_layerBoundaryPositionsPixel.front() - textWidth) / 2, yt - 2);
		outsideLeft->setDefaultTextColor(contrastColor(m_backgroundColor, Qt::black));

		QGraphicsTextItem* insideRight = addText(m_rightBottomSideLabel, m_tickFont);
		setAlignment(insideRight->document(), Qt::AlignVCenter);
		int outerBond = m_frame.width() - m_layerBoundaryPositionsPixel.back();
		insideRight->document()->setTextWidth(outerBond);
		textWidth = insideRight->document()->idealWidth();
		insideRight->setPos(m_layerBoundaryPositionsPixel.back() + (outerBond - textWidth) / 2, yt - 2);
		insideRight->setDefaultTextColor(contrastColor(m_backgroundColor, Qt::black));
	}
}

void ConstructionGraphicsSceneHorizontal::drawMarkerLines() {
	if(m_lineMarker.empty())
		return;

	const int xLeft = m_layerBoundaryPositionsPixel.front();
	const int xRight = m_layerBoundaryPositionsPixel.back();

	int number = 1;
	qreal lastHeight = 0;
	double numberPos = 0.75;
	for(const auto& line : m_lineMarker) {
		QPen pen = line.m_pen;
		pen.setWidthF(pen.widthF() * m_resolution);
		int pos = (number-1) % 2;
		int xpos = xLeft + static_cast<int>(line.m_pos * m_ratioPixelPerMeter);
		addLine(xpos, m_constructionBottomPixel, xpos, m_constructionTopPixel, pen);

		// numbering
		if(!line.m_name.isEmpty()) {
			QGraphicsTextItem* numberText = addTextInRect(line.m_name, m_axisTitleFont);
			setAlignment(numberText->document(), Qt::AlignVCenter);
			int textWidth = numberText->document()->idealWidth();
			double textPos = xpos - textWidth / 2;
			if( textPos > xRight - m_airLayerThicknessPixel) {
				double diff = textPos - xRight + m_airLayerThicknessPixel;
				textPos = xpos - textWidth - diff;
			}
			numberText->setPos(textPos, (m_constructionBottomPixel - m_constructionTopPixel) * numberPos + m_constructionTopPixel + pos * (lastHeight + 2));
			numberText->setDefaultTextColor(contrastColor(m_backgroundColor, Qt::black));
			lastHeight = numberText->boundingRect().height();
		}
		++number;
	}
}

void ConstructionGraphicsSceneHorizontal::drawMarkerArea() {
	if(!m_areaMarker.valid())
		return;

	const int xLeft = m_layerBoundaryPositionsPixel.front();

	QPen pen = m_areaMarker.m_framePen;
	pen.setWidthF(pen.widthF() * m_resolution);
	int xposStart = xLeft + static_cast<int>(m_areaMarker.m_start * m_ratioPixelPerMeter);
	int xposEnd = xLeft + static_cast<int>(m_areaMarker.m_end * m_ratioPixelPerMeter);

	int hatchDist = std::max((xposEnd - xposStart) / 20, (int)(m_internalPens->m_hatchingPen.widthF() * 3));
	m_internalPens->m_hatchingPen.setColor( Qt::gray);

	QGraphicsRectItem* rectItem = addHatchedRect(xposStart, m_constructionTopPixel, xposEnd - xposStart, m_constructionBottomPixel - m_constructionTopPixel,
												 QtExt::HT_CrossHatchOblique, hatchDist, m_internalPens->m_hatchingPen,
												 pen, m_areaMarker.m_areaBrush);
	rectItem->setFlag(QGraphicsItem::ItemIsSelectable, false);

}


} // namespace QtExt
