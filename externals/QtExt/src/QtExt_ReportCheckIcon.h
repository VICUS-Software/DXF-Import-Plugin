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

#ifndef QtExt_ReportCheckIconH
#define QtExt_ReportCheckIconH

#include <QColor>
#include <QPixmap>
#include <QString>

#include "QtExt_global.h"

class QTextDocument;

namespace QtExt {

/*! Result of a check shown as an icon. */
enum ReportCheck {
	RC_Passed,			///< Green tick.
	RC_Failed,			///< Red cross.
	RC_NotEvaluated,	///< Grey dash: not checked, e.g. without a requirement.
	RC_Warning,			///< Amber exclamation mark: met with a reservation, or close to the limit.
	NUM_RC
};

/*! Colour of the mark of \a check. */
QColor QtExt_EXPORT reportCheckColor(ReportCheck check);

/*! Icon of \a check, \a pixelSize square on a transparent background.

	Without \a motif the mark stands alone in a ring (a triangle for RC_Warning). With \a motif - the path of an
	SVG file or resource with a 24 x 24 view box, e.g. a thermometer for the minimum thermal protection - the motif
	is drawn and the mark sits as a badge at its lower right corner, which the motif keeps free.
*/
QPixmap QtExt_EXPORT reportCheckIcon(ReportCheck check, int pixelSize, const QString & motif = QString());

/*! HTML <img> of the icon of reportCheckIcon(), \a size pixels square in the text, for a QtExt::Table cell or a
	text frame rendered through \a textDocument. The icon is registered as image resource of \a textDocument at four
	times \a size, because the document would print an image of the printed size blurred; register it in update()
	of the frame, the same document has to render the cell.
*/
QString QtExt_EXPORT reportCheckIconHtml(QTextDocument * textDocument, ReportCheck check, int size,
										 const QString & motif = QString());

} // namespace QtExt

#endif // QtExt_ReportCheckIconH
