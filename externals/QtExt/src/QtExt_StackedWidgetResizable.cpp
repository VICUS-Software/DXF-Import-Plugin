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

#include "QtExt_StackedWidgetResizable.h"

#include <QResizeEvent>

namespace QtExt {

StackedWidgetResizable::StackedWidgetResizable(QWidget* parent) :
	QStackedWidget(parent)
{
	// height always from the current page, see class documentation
	setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
	connect(this, SIGNAL(currentChanged(int)), this, SLOT(onCurrentChanged(int)));
}

void StackedWidgetResizable::addWidget(QWidget* pWidget) {
	pWidget->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
	QStackedWidget::addWidget(pWidget);
}

void StackedWidgetResizable::onCurrentChanged(int index) {
	QWidget* pWidget = widget(index);
	Q_ASSERT(pWidget != nullptr);
	updateGeometry();

	if (parentWidget() != nullptr)
		parentWidget()->updateGeometry();
}

QSize StackedWidgetResizable::sizeHint() const {
	const QWidget * current = currentWidget();
	if (current == nullptr)
		return QStackedWidget::sizeHint();

	QSize hint = current->sizeHint();
	// word-wrapped content: the height needed at the current width
	const int w = contentsRect().width();
	if (current->hasHeightForWidth() && w > 0)
		hint.setHeight(current->heightForWidth(w));
	return hint;
}

QSize StackedWidgetResizable::minimumSizeHint() const {
	const QWidget * current = currentWidget();
	if (current == nullptr)
		return QStackedWidget::minimumSizeHint();

	return current->minimumSizeHint();
}

bool StackedWidgetResizable::hasHeightForWidth() const {
	return false;
}


void StackedWidgetResizable::resizeEvent(QResizeEvent * event) {
	QStackedWidget::resizeEvent(event);
	const QWidget * current = currentWidget();
	if (event->size().width() != event->oldSize().width() && current != nullptr && current->hasHeightForWidth())
		updateGeometry();
}


} // end namespace
