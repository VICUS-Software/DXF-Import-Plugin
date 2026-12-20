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

#ifndef QtExt_HeadingLabelH
#define QtExt_HeadingLabelH

#include <QLabel>
#include <QSize>

#include "QtExt_global.h"

namespace QtExt {

/*! A heading in dialogs and property widgets, styled in one place (see UI style guide).
	Level 1: bold, half a point larger than the text, a fine line continues right of the text.
	Level 2: bold in text size, without line.
	Font, spacing above/below and the line are set here - the .ui files only choose the level
	(property 'level'), they set no font and need no separate Line widget.

	The text is plain text (QLabel::setText() or the 'text' property), drawn on a single line and
	elided if too long. QLabel's own text rendering is bypassed.
*/
class QtExt_EXPORT HeadingLabel : public QLabel {
	Q_OBJECT
	Q_PROPERTY(int level READ level WRITE setLevel)
public:
	explicit HeadingLabel(QWidget * parent = nullptr);

	/*! Heading level, 1 or 2 (default 1). */
	int level() const { return m_level; }
	/*! Sets the heading level, values other than 2 are treated as 1. */
	void setLevel(int level);

	QSize sizeHint() const override;
	QSize minimumSizeHint() const override;

protected:
	void paintEvent(QPaintEvent * event) override;
	void changeEvent(QEvent * event) override;

private:
	/*! Font of the heading, derived from the widget font. */
	QFont headingFont() const;
	/*! Space above the text, in px; none if the heading is the first element at the top of its page
		(see isAtTop()). */
	int topSpace() const;
	/*! True if nothing is placed above the heading: it is the first element of its layout, and so is each
		parent widget up to the window or a page (splitter part, stacked page, scroll area content).
		Visibility is not considered, the result only depends on the layout structure. */
	bool isAtTop() const;
	/*! Space below the text (incl. line for level 1), in px. */
	int bottomSpace() const;

	/*! Heading level, 1 or 2. */
	int		m_level = 1;
};

} // namespace QtExt

#endif // QtExt_HeadingLabelH
