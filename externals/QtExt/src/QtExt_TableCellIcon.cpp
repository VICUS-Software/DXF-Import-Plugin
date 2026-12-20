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

#include "QtExt_TableCellIcon.h"

#include <QCursor>
#include <QEvent>
#include <QIcon>
#include <QItemSelectionModel>
#include <QPainter>
#include <QPixmap>
#include <QTableWidget>

namespace QtExt {

QString TableCellIcon::m_normalIcon;
QString TableCellIcon::m_selectedIcon;


TableCellIcon::TableCellIcon(QWidget * parent) :
	QWidget(parent)
{
}


void TableCellIcon::setNormalIcon(const QString & resourcePath) {
	m_normalIcon = resourcePath;
}


void TableCellIcon::setSelectedIcon(const QString & resourcePath) {
	m_selectedIcon = resourcePath;
}


void TableCellIcon::setTooltipText(const QString & text) {
	m_tooltipCtrl.setContent(text);
}


// *** PROTECTED FUNCTIONS ***


void TableCellIcon::paintEvent(QPaintEvent * /*event*/) {
	QString iconRes = (isRowSelected() && !m_selectedIcon.isEmpty()) ? m_selectedIcon : m_normalIcon;
	if (iconRes.isEmpty())
		return;

	// Strip "qrc:" URL prefix — QIcon expects ":/path" resource format
	if (iconRes.startsWith("qrc:"))
		iconRes = iconRes.mid(3);

	int s = qMin(width(), height()) - 4;
	if (s < 1)
		return;

	// Use QIcon to get HiDPI-aware rendering: it auto-resolves @2x PNG
	// variants and renders SVG at the requested size. Render into a
	// pixmap sized for the device pixel ratio so it stays crisp.
	QIcon icon(iconRes);
	if (icon.isNull())
		return;

	const qreal dpr = devicePixelRatioF();
	QPixmap pix = icon.pixmap(QSize(s, s) * dpr);
	if (pix.isNull())
		return;
	pix.setDevicePixelRatio(dpr);

	QPainter painter(this);
	painter.setRenderHint(QPainter::SmoothPixmapTransform);
	// Center on the actual logical pixmap size: QIcon does not upscale a small
	// source icon, so the returned pixmap may be smaller than the requested s.
	qreal w = pix.width() / dpr;
	qreal h = pix.height() / dpr;
	int x = qRound((width() - w) / 2.0);
	int y = qRound((height() - h) / 2.0);
	painter.drawPixmap(x, y, pix);
}


void TableCellIcon::showEvent(QShowEvent * event) {
	if (m_parentTable == nullptr) {
		// Walk up the parent chain to find the owning QTableWidget.
		// Cell widgets are parented to the table's viewport, so we
		// typically need to go up two levels.
		QWidget *p = parentWidget();
		while (p != nullptr) {
			m_parentTable = qobject_cast<QTableWidget*>(p);
			if (m_parentTable != nullptr)
				break;
			p = p->parentWidget();
		}
		if (m_parentTable != nullptr) {
			// Repaint whenever the selection changes so we can swap the icon.
			connect(m_parentTable->selectionModel(), &QItemSelectionModel::selectionChanged,
					this, QOverload<>::of(&QWidget::update));
		}
	}
	QWidget::showEvent(event);
}


bool TableCellIcon::event(QEvent * event) {
	switch (event->type()) {
		case QEvent::Enter:
			m_tooltipCtrl.scheduleShow(this, QCursor::pos());
		break;
		case QEvent::Leave:
			m_tooltipCtrl.hide();
		break;
		default:
		break;
	}
	return QWidget::event(event);
}


// *** PRIVATE FUNCTIONS ***


bool TableCellIcon::isRowSelected() const {
	if (m_parentTable == nullptr)
		return false;

	QPoint posInViewport = m_parentTable->viewport()->mapFromGlobal(mapToGlobal(QPoint(0, 0)));
	int row = m_parentTable->rowAt(posInViewport.y());
	if (row < 0)
		return false;

	return m_parentTable->selectionModel()->isRowSelected(row, QModelIndex());
}

} // namespace QtExt
