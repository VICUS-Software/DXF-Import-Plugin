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

#include "QtExt_ConstructionView.h"

#include <QSvgGenerator>
#include <QDebug>

#include "QtExt_ConstructionGraphicsSceneHorizontal.h"
#include "QtExt_ConstructionGraphicsSceneVertical.h"
namespace QtExt {

const QColor ConstructionView::ColorList[12] = {
	QColor(0, 255, 255),
	QColor(222, 184, 135),
	QColor(127, 255, 0),
	QColor(255, 127, 80),
	QColor(100, 149, 237),
	QColor(220, 20, 60),
	QColor(189, 183, 107),
	QColor(255, 140, 0),
	QColor(143, 188, 143),
	QColor(255, 20, 147),
	QColor(30, 144, 255),
	QColor(255, 215, 0),
};

ConstructionView::ConstructionView(QWidget *parent) :
	QGraphicsView(parent),
	m_diagramScene(nullptr),
	m_margins(5),
	m_device(nullptr),
	m_resolution(1.0),
	m_selectedLayer(-1),
	m_visibleItems(ConstructionGraphicsSceneBase::VI_All),
	m_horizontal(true)
{
	QSizePolicy p(QSizePolicy::MinimumExpanding, QSizePolicy::MinimumExpanding);
	p.setHorizontalStretch(1);
	p.setVerticalStretch(1);
	setSizePolicy(p);
	setInteractive(false);

	setVerticalScrollBarPolicy( Qt::ScrollBarAlwaysOff );
	setHorizontalScrollBarPolicy( Qt::ScrollBarAlwaysOff );
	setCacheMode(QGraphicsView::CacheBackground);
	setViewportUpdateMode(QGraphicsView::BoundingRectViewportUpdate);
	setOptimizationFlags(QGraphicsView::DontSavePainterState
						 | QGraphicsView::DontAdjustForAntialiasing);
	setAlignment(Qt::AlignLeft | Qt::AlignBottom);


}

ConstructionView::~ConstructionView() {
	delete m_diagramScene;
}

void ConstructionView::setData(QPaintDevice* paintDevice, const QVector<ConstructionLayer>& layers, double resolution,
							   int visibleItems, bool horizontal) {
	setScene(nullptr);
	delete m_diagramScene;
	m_horizontal = horizontal;
	if(m_horizontal)
		m_diagramScene = new ConstructionGraphicsSceneHorizontal(true, this);
	else
		m_diagramScene = new ConstructionGraphicsSceneVertical(true, this);
	setScene(m_diagramScene);

	connect(m_diagramScene, &ConstructionGraphicsSceneBase::selectionChanged,
			this, &QtExt::ConstructionView::sceneSelectionChanged);

	m_inputData = layers;
	m_resolution = resolution;
	m_device = paintDevice;
	m_visibleItems = visibleItems;
	Q_ASSERT(m_device);
//	setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
	updateView();
}

void ConstructionView::clearLineMarkers() {
	m_diagramScene->clearLineMarkers();
	updateView();
}

void ConstructionView::addLinemarker(double pos, const QPen& pen, const QString& name) {
	if(m_diagramScene == nullptr)
		return;

	m_diagramScene->addLinemarker(pos, pen, name);
	updateView();
}

void ConstructionView::setAreaMarker(const ConstructionGraphicsSceneBase::AreaMarker& am) {
	if(m_diagramScene == nullptr)
		return;

	m_diagramScene->setAreaMarker(am);
}

void ConstructionView::removeAreaMarker() {
	if(m_diagramScene == nullptr)
		return;

	m_diagramScene->removeAreaMarker();
}

void ConstructionView::updateView() {
	if(m_diagramScene == nullptr)
		return;

	int w = width();
	int h = height();
	QRect frame(m_margins, m_margins, w - m_margins * 2, h - m_margins * 2);
	m_diagramScene->m_verticalBoundaryLabels = m_verticalBoundaryLabels;
	m_diagramScene->setup(frame, m_device, m_resolution, m_inputData, m_leftTopSideLabel, m_rightBottomSideLabel, m_visibleItems);
	show();
//	m_diagramScene->update();
}

void ConstructionView::setBackground(const QColor& bkgColor) {
	if(m_diagramScene == nullptr)
		return;

	m_diagramScene->setBackground(bkgColor);
}

void ConstructionView::markLayer(int layerIndex) {
	if(m_diagramScene == nullptr)
		return;
	m_diagramScene->markLayer(layerIndex);
}

void ConstructionView::changeLayerColor(int layerIndex, const QColor &color) {
	if(m_diagramScene == nullptr)
		return;

	if(layerIndex < 0 || layerIndex >= m_inputData.size())
		return;

	m_inputData[layerIndex].m_color = color;
	updateView();
}

void ConstructionView::clear() {
	m_inputData.clear();
	if(m_diagramScene == nullptr)
		return;

	m_diagramScene->clear();
}

void ConstructionView::resizeEvent( QResizeEvent * event) {
	QSize diffSize = event->size() - event->oldSize();
	if( !m_device)
		return;

	if( std::abs(diffSize.width()) > m_margins - 1 ||  std::abs(diffSize.height()) > m_margins - 1) {
		QRect frame(QPoint(0,0), event->size());
		frame = frame.adjusted(m_margins, m_margins, m_margins * -1, m_margins * -1);
		if(m_diagramScene == nullptr)
			return;

		m_diagramScene->m_verticalBoundaryLabels = m_verticalBoundaryLabels;
	m_diagramScene->setup(frame, m_device, m_resolution, m_inputData, m_leftTopSideLabel, m_rightBottomSideLabel, m_visibleItems);
		emit resized(frame);
	}
}

void ConstructionView::paintEvent ( QPaintEvent * event ) {
	QGraphicsView::paintEvent(event);
}

void ConstructionView::print(QPrinter* printer) {

	printer->setPageSize(QPageSize(QPageSize::PageSizeId::A4));
	double widgetWidth = width();
	double widgetHeight = height();
	int paperWidth = printer->pageLayout().paintRectPixels(printer->resolution()).width();
	double scale = paperWidth / widgetWidth;
	int w = widgetWidth * scale;
	int h = widgetHeight * scale;
	QRect frame(0, 0, w, h);

	QPainter painter;
	painter.begin(printer);
	std::unique_ptr<ConstructionGraphicsSceneBase> sketch;
	if(m_horizontal)
		sketch.reset(new ConstructionGraphicsSceneHorizontal(true, printer));
	else
		sketch.reset(new ConstructionGraphicsSceneVertical(true, printer));

	sketch->setup(frame, printer, 1.0, m_inputData, m_leftTopSideLabel, m_rightBottomSideLabel, m_visibleItems);
	sketch->render(&painter);
	painter.end();
}

QPixmap ConstructionView::createPixmap() {
	QPrinter printer;
	printer.setPageSize(QPageSize(QPageSize::PageSizeId::A4));
	int paperWidth = printer.pageLayout().paintRectPixels(printer.resolution()).width();
	double scale = paperWidth / double(width());
	int w = width() * scale;
	int h = height() * scale;
	QPixmap pixmap(w, h);
	pixmap.fill(Qt::white);
	QRect frame(0, 0, w, h);
	QPainter painter;
	painter.begin(&pixmap);

	std::unique_ptr<ConstructionGraphicsSceneBase> sketch;
	if(m_horizontal)
		sketch.reset(new ConstructionGraphicsSceneHorizontal(true, &pixmap));
	else
		sketch.reset(new ConstructionGraphicsSceneVertical(true, &pixmap));

	sketch->setup(frame, &pixmap, 1.0, m_inputData, m_leftTopSideLabel, m_rightBottomSideLabel, m_visibleItems);

	sketch->render(&painter);

	painter.end();
	return pixmap;
}

void ConstructionView::createSvg(QIODevice * outputDevice) {
	QSvgGenerator generator;
	generator.setOutputDevice(outputDevice);
	QPrinter printer;
	printer.setPageSize(QPageSize(QPageSize::PageSizeId::A4));
	int paperWidth = printer.pageLayout().paintRectPixels(printer.resolution()).width();
	double scale = paperWidth / double(width());
	int w = width() * scale;
	int h = height() * scale;
	QRect frame(0, 0, w, h);
	generator.setSize(frame.size());
	generator.setViewBox(frame);
	generator.setTitle(tr("Construction Sketch"));

	generator.setTitle(tr("Construction Sketch"));
	generator.setDescription("");
	QPainter painter;
	painter.begin(&generator);

	std::unique_ptr<ConstructionGraphicsSceneBase> sketch;
	if(m_horizontal)
		sketch.reset(new ConstructionGraphicsSceneHorizontal(true, &generator));
	else
		sketch.reset(new ConstructionGraphicsSceneVertical(true, &generator));

	sketch->setup(frame, &generator, 1.0, m_inputData, m_leftTopSideLabel, m_rightBottomSideLabel, m_visibleItems);

	sketch->render(&painter);
	painter.end();
}

void ConstructionView::mousePressEvent(QMouseEvent *event) {
	if(event->button() == Qt::LeftButton) {
		// Find a selectable rect item at the click position
		// (text labels are on top and not children of rects, so check all items at this point)
		QGraphicsRectItem* rectItem = nullptr;
		QList<QGraphicsItem*> allItems = items(event->position().toPoint());
		for (QGraphicsItem * gi : allItems) {
			QGraphicsRectItem* r = dynamic_cast<QGraphicsRectItem*>(gi);
			if (r != nullptr && (r->flags() & QGraphicsItem::ItemIsSelectable)) {
				rectItem = r;
				break;
			}
		}
		if(rectItem != nullptr) {
			bool selected = rectItem->isSelected();
			if(!selected) {
				// Block scene signals to prevent re-entrant updates during deselect+select
				m_diagramScene->blockSignals(true);
				deselectItems();
				rectItem->setZValue(1);
				rectItem->setSelected(true);
				m_diagramScene->blockSignals(false);
				// Manually trigger selection update
				sceneSelectionChanged();
			}
		}
	}

	QGraphicsView::mousePressEvent(event);

}

void ConstructionView::mouseDoubleClickEvent(QMouseEvent *event) {
	// Find a selectable rect item at the click position
	QGraphicsRectItem* rectItem = nullptr;
	QList<QGraphicsItem*> allItems = items(event->position().toPoint());
	for (QGraphicsItem * gi : allItems) {
		QGraphicsRectItem* r = dynamic_cast<QGraphicsRectItem*>(gi);
		if (r != nullptr && (r->flags() & QGraphicsItem::ItemIsSelectable)) {
			rectItem = r;
			break;
		}
	}
	if(rectItem != nullptr) {
		bool selected = rectItem->isSelected();
		if(!selected) {
			// Block scene signals to prevent re-entrant updates during deselect+select
			m_diagramScene->blockSignals(true);
			deselectItems();
			rectItem->setZValue(1);
			rectItem->setSelected(true);
			m_diagramScene->blockSignals(false);
			// Manually trigger selection update
			sceneSelectionChanged();
		}
		emit layerDoubleClicked(m_selectedLayer);
	}
	QGraphicsView::mouseDoubleClickEvent(event);
}

void ConstructionView::deselectItems() {
	if(m_diagramScene == nullptr)
		return;

	QList<QGraphicsItem *> selected = m_diagramScene->selectedItems();
	if(!selected.empty()) {
		for(int i=0; i<selected.size(); ++i) {
			QGraphicsRectItem* rect = dynamic_cast<QGraphicsRectItem*>(selected[i]);
			if(rect != nullptr) {
				rect->setZValue(0);
				rect->setSelected(false);
			}
		}
	}
}

void ConstructionView::selectLayer(int index) {
	if(m_diagramScene == nullptr)
		return;

	// Block scene signals to prevent re-entrant updates during deselect+select
	m_diagramScene->blockSignals(true);
	deselectItems();

	QList<QGraphicsItem *> items = m_diagramScene->items();
	for(int i=0; i<items.size(); ++i) {
		QGraphicsItem * item = items[i];
		if (item->type() == QGraphicsRectItem::Type
				&& item->flags() & QGraphicsItem::ItemIsSelectable) {
			int rectIndex = item->data(0).toInt();
			if (index == rectIndex) {
				item->setZValue(1);
				item->setSelected(true);
				break;
			}
		}
	}

	m_diagramScene->blockSignals(false);
	sceneSelectionChanged();
}

void ConstructionView::sceneSelectionChanged() {
	if(m_diagramScene == nullptr)
		return;

	QList<QGraphicsItem *> items = m_diagramScene->selectedItems();
	int index = -1;
	if(items.size() == 1)
		index = items.front()->data(0).toInt();
	m_selectedLayer = index;
	// only emit selection change, if index is != -1
	if (m_selectedLayer != -1)
		emit layerSelected(m_selectedLayer);
}

void ConstructionView::sceneDoubleClicked() {
	if(m_diagramScene == nullptr)
		return;

	QList<QGraphicsItem *> items = m_diagramScene->selectedItems();
	int index = -1;
	if(items.size() == 1)
		index = items.front()->data(0).toInt();
	m_selectedLayer = index;
	emit layerDoubleClicked(m_selectedLayer);
}


} // namespace QtExt
