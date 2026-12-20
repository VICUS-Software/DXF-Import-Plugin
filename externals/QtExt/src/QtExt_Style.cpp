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

#include "QtExt_Style.h"

#include <QVBoxLayout>
#include <QFontMetrics>
#include <QApplication>
#include <QMargins>
#include <QPainter>
#include <QScreen>
#include <QStyle>

#include "QtExt_FeatureWidget.h"

namespace QtExt {

/*! Estimated frame and title bar of a window: the real ones are only known once the window is shown. */
static QMargins windowFrameMargins(const QWidget * window) {
	const int frameWidth = window->style()->pixelMetric(QStyle::PM_MdiSubWindowFrameWidth, nullptr, window);
	const int titleBarHeight = window->style()->pixelMetric(QStyle::PM_TitleBarHeight, nullptr, window);
	return QMargins(frameWidth, titleBarHeight + frameWidth, frameWidth, frameWidth);
}


QString Style::EditFieldBackground						= "#f9f6c8";
QString Style::AlternativeEditFieldBackground			= "#f9ffd8";
QString Style::ErrorEditFieldBackground					= "#ff7777";
QString Style::ErrorEditFieldBorder						= "#c94040";
QString Style::HighlightedEditFieldBackground			= "#dff3ea";
QString Style::HighlightedEditFieldText					= "#0b5e45";

QString Style::AlternativeBackgroundBright				= "#fff4b8";
QString Style::AlternativeBackgroundDark				= "#ffe49d";
QString Style::AlternativeBackgroundText				= "#760000";

QString Style::ToolBoxPageBackground					= "#212124";
QString Style::ToolBoxPageEdge							= "#3a3b3f";

unsigned int Style::PANEL_BUTTON_SIZE = 14;
unsigned int Style::SOUTH_PANEL_HEIGHT = 50;
unsigned int Style::EAST_PANEL_WIDTH = 350;
unsigned int Style::WEST_PANEL_WIDTH = 400;

unsigned int Style::TABLE_VIEW_FONT_SIZE = 8;


void Style::adjustContentWidget(QWidget * widget) {
	QLayout * lay = dynamic_cast<QLayout *>(widget->layout());
	if (lay != NULL) {
		lay->setSpacing(4);
		lay->setContentsMargins(6,6,6,6);
	}
}

void Style::adjustContentPropertyWidget(QWidget * widget) {
	QLayout * lay = dynamic_cast<QLayout *>(widget->layout());
	if (lay != NULL) {
		lay->setSpacing(4);
		lay->setContentsMargins(0,0,0,0);
	}
}


void Style::setup() {
	if (qApp->primaryScreen() != nullptr && qApp->primaryScreen()->size().width() > 1920)
		PANEL_BUTTON_SIZE = 26;
	else
		PANEL_BUTTON_SIZE = 18;
}

void Style::adjustFeatureWidget(FeatureWidget * widget) {
	// A feature widget holds a single layout and a content widget
	QVBoxLayout * vlay = dynamic_cast<QVBoxLayout *>(widget->layout());
	Q_ASSERT(vlay != NULL);
	vlay->setSpacing(0);
	vlay->setContentsMargins(0,0,0,0);
	if (vlay->count() > 1) {
		QWidgetItem * witem = dynamic_cast<QWidgetItem *>(vlay->itemAt(1));
		if (witem != NULL && witem->widget() != NULL)
			adjustContentWidget(witem->widget());
	}
}

void Style::adjustFeaturePropertyWidget(FeatureWidget * widget) {
	// A feature widget holds a single layout and a content widget
	QVBoxLayout * vlay = dynamic_cast<QVBoxLayout *>(widget->layout());
	Q_ASSERT(vlay != NULL);
	vlay->setSpacing(0);
	vlay->setContentsMargins(0,0,0,0);
	if (vlay->count() > 1) {
		QWidgetItem * witem = dynamic_cast<QWidgetItem *>(vlay->itemAt(1));
		if (witem != NULL && witem->widget() != NULL)
			adjustContentPropertyWidget(witem->widget());
	}
}



void Style::adjustScrollAreaWithFeatureWidgets(QWidget * widget) {
	QVBoxLayout * vlay = dynamic_cast<QVBoxLayout *>(widget->layout());
	Q_ASSERT(vlay != NULL);
	vlay->setSpacing(1);
	vlay->setContentsMargins(0,0,0,0);
	// loop through all layout items in the layout and if they
	// are convertible to feature widgets, also call the feature widget
	// layout function
	for (int i=0; i<vlay->count(); ++i) {
		QLayoutItem * item = vlay->itemAt(i);
		QWidgetItem * witem = dynamic_cast<QWidgetItem *>(item);
		if (witem == NULL) continue;
		QtExt::FeatureWidget * fw = dynamic_cast<QtExt::FeatureWidget *>(witem->widget());
		if (fw != NULL)
			adjustFeatureWidget(fw);
	}

}

void Style::adjustScrollAreaWithFeaturePropertyWidgets(QWidget * widget) {

	QVBoxLayout * vlay = dynamic_cast<QVBoxLayout *>(widget->layout());
	Q_ASSERT(vlay != NULL);
	vlay->setSpacing(1);
	vlay->setContentsMargins(0,0,0,0);
	// loop through all layout items in the layout and if they
	// are convertible to feature widgets, also call the feature widget
	// layout function
	for (int i=0; i<vlay->count(); ++i) {
		QLayoutItem * item = vlay->itemAt(i);
		QWidgetItem * witem = dynamic_cast<QWidgetItem *>(item);
		if (witem == NULL) continue;
		QtExt::FeatureWidget * fw = dynamic_cast<QtExt::FeatureWidget *>(witem->widget());
		if (fw != NULL)
			adjustFeaturePropertyWidget(fw);
	}

}


QColor Style::mixColors(const QColor & a, const QColor & b, double t) {
	return QColor::fromRgbF(float(a.redF() + (b.redF() - a.redF())*t),
							float(a.greenF() + (b.greenF() - a.greenF())*t),
							float(a.blueF() + (b.blueF() - a.blueF())*t), a.alphaF());
}


QIcon Style::solidIcon(const QIcon & icon, const QSize & size, const QColor & color, qreal devicePixelRatio) {
	QPixmap pm = icon.pixmap(size, devicePixelRatio);
	QPainter p(&pm);
	p.setCompositionMode(QPainter::CompositionMode_SourceIn);
	p.fillRect(QRect(QPoint(0, 0), pm.size()), color);
	p.end();
	return QIcon(pm);
}


QRect Style::availableDialogArea(const QWidget * dialog) {
	const QWidget * parent = dialog->parentWidget();
	const QScreen * screen = (parent != nullptr) ? parent->window()->screen() : dialog->screen();
	if (screen == nullptr)
		screen = QGuiApplication::primaryScreen();
	if (screen == nullptr)
		return QRect();
	return screen->availableGeometry().marginsRemoved(windowFrameMargins(dialog));
}


void Style::setMinimumSizeOnScreen(QWidget * dialog, double widthShare, double heightShare, const QSize & minimumSize) {
	const QRect area = availableDialogArea(dialog);
	if (area.isEmpty()) {
		dialog->setMinimumSize(minimumSize);
		return;
	}
	dialog->setMinimumSize(QSize(int(widthShare*area.width()), int(heightShare*area.height()))
						   .expandedTo(minimumSize)
						   .boundedTo(area.size()));
}


void Style::resizeToScreen(QWidget * dialog, double widthShare, double heightShare, const QSize & requiredSize) {
	const QRect area = availableDialogArea(dialog);
	if (area.isEmpty())
		return; // keep the current size

	// before the dialog is shown, its layout is not active yet and has not set the minimum size; it would only set it
	// when the dialog is shown and then enlarge the dialog beyond the screen
	if (dialog->layout() != nullptr)
		dialog->layout()->activate();

	// a minimum size that exceeds the screen would push the buttons out of sight
	if (dialog->minimumWidth() > area.width() || dialog->minimumHeight() > area.height())
		dialog->setMinimumSize(dialog->minimumSize().boundedTo(area.size()));

	const QSize size = QSize(int(widthShare*area.width()), int(heightShare*area.height()))
			.expandedTo(requiredSize)
			.expandedTo(dialog->minimumSize())
			.expandedTo(dialog->minimumSizeHint())
			.boundedTo(area.size());
	dialog->resize(size);

	// the position of a window includes its frame
	const QMargins frame = windowFrameMargins(dialog);
	dialog->move(area.x() - frame.left() + (area.width() - size.width())/2,
				 area.y() - frame.top() + (area.height() - size.height())/2);
}

} // namespace QtExt

