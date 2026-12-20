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

#include "QtExt_ColorButton.h"

#include <QPainter>
#include <QStyleOptionButton>
#include <QColorDialog>

#include <qdrawutil.h>

namespace QtExt {

ColorButton::ColorButton(QWidget *parent) :
	QPushButton(parent),
	m_color(Qt::red),
	m_readOnly(false),
	m_dontUseNativeDialog(true)
{
	connect(this, SIGNAL(clicked()), this, SLOT(onClicked()));
}


void ColorButton::setColor(const QColor & c) {
	m_color = c;
	update();
}


void ColorButton::setReadOnly(bool readOnly) {
	setEnabled(!readOnly);
	m_readOnly = readOnly;
}


void ColorButton::setEnabled(bool enabled) {
	m_readOnly = false;
	QPushButton::setEnabled(enabled);
}


void ColorButton::setDontUseNativeDialog(bool dontUseNativeDialog) {
	m_dontUseNativeDialog = dontUseNativeDialog;
}


void ColorButton::paintEvent( QPaintEvent* ) {
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing, true);

	// Fill color
	QColor fillCol = m_color;
	if (!m_readOnly && !isEnabled())
		fillCol = palette().color(backgroundRole());

	// Border color
	bool isDark = palette().color(QPalette::Window).lightnessF() < 0.5;
	QColor borderCol = isDark ? QColor(140, 140, 140) : QColor(160, 160, 160);

	// Circle centered in widget, diameter = min(width, height)
	qreal diameter = qMin(width(), height()) - 2.0;
	if (isDown())
		diameter -= 2.0;
	QPointF center(width() / 2.0, height() / 2.0);

	painter.setPen(QPen(borderCol, 1.5));
	if (fillCol.isValid())
		painter.setBrush(fillCol);
	else
		painter.setBrush(Qt::NoBrush);
	painter.drawEllipse(center, diameter / 2.0, diameter / 2.0);
}


void ColorButton::onClicked() {
	QColorDialog dlg(this);

	if (m_dontUseNativeDialog)
		dlg.setOption(QColorDialog::DontUseNativeDialog, true);

	dlg.setCurrentColor(m_color);
	if (dlg.exec() == QDialog::Accepted) {
		QColor newColor = dlg.currentColor();
		if (newColor != m_color) {
			setColor(dlg.currentColor());
			emit colorChanged();
		}
	}
}

} // namespace QtExt
