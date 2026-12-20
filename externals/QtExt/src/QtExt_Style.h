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

#ifndef QtExt_StyleH
#define QtExt_StyleH

#include <QColor>
#include <QIcon>
#include <QRect>
#include <QSize>
#include <QString>
#include <QWidget>

#include "QtExt_global.h"

namespace QtExt {

class FeatureWidget;

/*! This class encapsulates all style-related properties that affect the appearance of widgets
	in the QtExt library.

	By using the constants in this class, a uniform look-and-feel of all QtExt widgets is ensured.

	If an application wishes to use different colors, the style object's static members must be set prior
	to creating any widgets in the UI since active monitoring of style changes is not implemented in the widgets.
*/
class QtExt_EXPORT Style {
public:

	/*! To be used for any edit fields (line edits etc.) when they are in normal/valid state. */
	static QString EditFieldBackground;
	/*! To be used as alternative edit field backgrounds, e.g. when having tables with editable lines. */
	static QString AlternativeEditFieldBackground;
	/*! Background color when input is in invalid state. */
	static QString ErrorEditFieldBackground;
	/*! Border color of the error message that pops up below an invalid input (ValidatingLineEdit). */
	static QString ErrorEditFieldBorder;
	/*! Background color of a read-only field that shows an important result (ValidatingLineEdit::setHighlighted()). */
	static QString HighlightedEditFieldBackground;
	/*! Text color of highlighted result fields and labels. */
	static QString HighlightedEditFieldText;

	static QString AlternativeBackgroundBright;
	static QString AlternativeBackgroundDark;
	static QString AlternativeBackgroundText;

	static QString ToolBoxPageBackground;
	static QString ToolBoxPageEdge;

	static unsigned int PANEL_BUTTON_SIZE;
	static unsigned int SOUTH_PANEL_HEIGHT;
	static unsigned int EAST_PANEL_WIDTH;
	static unsigned int WEST_PANEL_WIDTH;

	/*! The font size for the tables. */
	static unsigned int TABLE_VIEW_FONT_SIZE;

	/*! This function configures sizes based on screen resolution and scaling factor.
		Call this function once the application object has been created.
	*/
	static void setup();

	/*! This adjusts layout and palette style of a QtExt::FeatureWidget.
		This function expects a content widget as second widget of the
		feature widget's layout and calls adjustContentWidget() on it.
	*/
	static void adjustFeatureWidget(FeatureWidget * widget);

	/*!
		Adjusts a layout that contains just property widgets.
		\sa adjustFeatureWidget
	*/
	static void adjustFeaturePropertyWidget(FeatureWidget * widget);

	/*! Style adjustment function for a widget with a QVBoxLayout which contains feature widgets.
		This will adjust the widget and also its layout containing feature widgets.
		This function calls adjustFeatureWidget() for each feature widget in the widget's layout.
	*/
	static void adjustScrollAreaWithFeatureWidgets(QWidget * widget);


	/*!
		Design for feature widgets that contains a property widgets.
		There must be only one property widget.
		\sa adjustScrollAreaWithFeatureWidgets
	*/
	static void adjustScrollAreaWithFeaturePropertyWidgets(QWidget * widget);

	/*! Linear mix of the RGB channels of \a a and \a b, t = 0 gives \a a, t = 1 gives \a b.
		The alpha channel is taken from \a a.
	*/
	static QColor mixColors(const QColor & a, const QColor & b, double t);

	/*! Returns \a icon in one solid color, for icons on accent filled buttons where the colors of the icon
		theme would vanish.
	*/
	static QIcon solidIcon(const QIcon & icon, const QSize & size, const QColor & color, qreal devicePixelRatio);

	/*! Area a dialog can use on the screen it opens on, without task bar and window frame.
		This is the screen of the parent window, or the dialog's own screen without a parent.
		Null rectangle if there is no screen.
	*/
	static QRect availableDialogArea(const QWidget * dialog);

	/*! Sets the minimum size of \a dialog to a share of the available dialog area, but at least \a minimumSize.
		The minimum size never exceeds the available area.
		\param widthShare Share of the available width [0..1]
		\param heightShare Share of the available height [0..1]
	*/
	static void setMinimumSizeOnScreen(QWidget * dialog, double widthShare, double heightShare,
									   const QSize & minimumSize);

	/*! Resizes \a dialog to a share of the available dialog area and centers it there.
		The dialog is at least as large as its minimum size and \a requiredSize, but never exceeds the available area.
		\param widthShare Share of the available width [0..1]
		\param heightShare Share of the available height [0..1]
	*/
	static void resizeToScreen(QWidget * dialog, double widthShare, double heightShare,
							   const QSize & requiredSize = QSize());

private:
	/*! This will adjust the content widget and also its layout if set.
		This function expects a QBoxLayout (or derived) set as layout in the widget.
	*/
	static void adjustContentWidget(QWidget * widget);

	/*!
		Adjusts a content widget that contains a property widget.
		\sa adjustContentWidget
	*/
	static void adjustContentPropertyWidget(QWidget * widget);
};


} // namespace QtExt


#endif // QtExt_StyleH
