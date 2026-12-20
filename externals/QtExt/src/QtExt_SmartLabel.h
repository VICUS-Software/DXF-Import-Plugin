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

#ifndef QtExt_SmartLabelH
#define QtExt_SmartLabelH

#include <QLabel>
#include <QSize>

#include "QtExt_global.h"

namespace QtExt {

/*! A label for hints and notices. The default mode Hint draws only plain muted text, for
	permanent descriptions. The modes Info, Warning, Critical and Success style the label as a
	notice box with an icon, a faintly tinted background and a thin rounded border, each with
	its own icon and tint; the text is drawn in the palette's text color.
	Set a mode other than Hint via setMode() or the 'mode' property in the .ui file.

	The widget paints itself entirely in paintEvent: rounded background,
	SVG icon (re-tinted per mode) and word-wrapped text laid out via
	QTextLayout. The text is stored in the QLabel base (set via QLabel::setText(), the
	'text' property or the .ui file) and treated as plain text, where '\n' starts a new line.
	QLabel's own text rendering is bypassed. In a notice box higher than its content, icon and text are
	centered vertically.
*/
class QtExt_EXPORT SmartLabel : public QLabel {
	Q_OBJECT
	Q_PROPERTY(Mode mode READ mode WRITE setMode)
public:
	/*! Display mode that controls icon and color scheme. */
	enum Mode {
		/*! Blue info circle with 'i'. */
		SM_Info,
		/*! Orange/yellow warning triangle with '!'. */
		SM_Warning,
		/*! Red circle with '!'. */
		SM_Critical,
		/*! Green circle with checkmark. */
		SM_Success,
		/*! Plain muted text without box and icon, for permanent descriptions (default). */
		SM_Hint,
		NUM_SM
	};
	Q_ENUM(Mode)

	explicit SmartLabel(QWidget * parent = nullptr);
	explicit SmartLabel(const QString & text, QWidget * parent = nullptr);

	/*! Switches color scheme between light and dark mode.
		Call this on startup and whenever the theme changes.
	*/
	static void setDarkMode(bool dark);

	/*! Returns the current display mode. */
	Mode mode() const { return m_mode; }
	/*! Sets the display mode and re-applies styling. */
	void setMode(Mode mode);

	/*! Width-dependent height of the wrapped text plus icon and padding. */
	bool hasHeightForWidth() const override { return true; }
	int heightForWidth(int w) const override;

	QSize minimumSizeHint() const override;
	QSize sizeHint() const override;

	/*! Width needed to show the text without wrapping, incl. icon and padding. For text with '\n'
		this is the width of the widest line.
	*/
	int singleLineWidth() const;

protected:
	/*! Custom rendering: rounded background, SVG icon and wrapped text. */
	void paintEvent(QPaintEvent * event) override;

private:
	/*! Common initialization code of both constructors. */
	void init();

	/*! Returns text with '\n' converted to line separators, so that QTextLayout breaks the line there. */
	static QString layoutText(const QString & text);

	/*! Left/right padding, zero in Hint mode. */
	int horizontalPadding() const;
	/*! Top/bottom padding, zero in Hint mode. */
	int verticalPadding() const;
	/*! X position of the text area, i.e. left padding plus icon and gap (zero in Hint mode). */
	int textLeft() const;
	/*! Font used for layout and painting. */
	QFont textFont() const;

	/*! Computes the wrapped-text height for the given total widget width. */
	int textHeightForWidth(int totalWidth) const;

	/*! Current display mode, defaults to SM_Hint. */
	Mode						m_mode = SM_Hint;

};

} // namespace QtExt

#endif // QtExt_SmartLabelH
