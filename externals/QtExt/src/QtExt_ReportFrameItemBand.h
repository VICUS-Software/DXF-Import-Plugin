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

#ifndef QtExt_ReportFrameItemBandH
#define QtExt_ReportFrameItemBandH

#include <QColor>

#include "QtExt_global.h"
#include "QtExt_ReportFrameItemBase.h"

namespace QtExt {

/*! Report item that fills a coloured band, optionally with a rule of a second colour along its top edge.

	Decoration and nothing else: the band carries no content of its own, it is the background a title block is
	printed on. Added to the frame BEFORE the items it stands behind - a frame draws its items in insertion
	order - and with noYStep(), so its height is not counted twice: what reserves the room is the padding of
	the text items on top of it.

	The item may be given a width larger than its frame and a negative x position, which is how the band
	reaches past the text column; nothing in the paint path clips it to the frame.
*/
class QtExt_EXPORT ReportFrameItemBand : public ReportFrameItemBase {
public:
	/*! C'tor.
		\param width Width of the band in device pixels.
		\param height Height of the band in device pixels, rule included.
		\param color Fill colour of the band.
		\param ruleColor Colour of the rule along the top edge; an invalid colour leaves the edge plain.
		\param ruleHeight Height of that rule in device pixels.
	*/
	ReportFrameItemBand(QPaintDevice * paintDevice, double width, double height, const QColor & color,
						const QColor & ruleColor = QColor(), double ruleHeight = 0);

	/*! Rect of the band; it is given, a band has no natural height. */
	void setCurrentRect() override;

	/*! Fills the band and its rule at \a pos. */
	void drawItem(QPainter * painter, QPointF & pos) override;

	/*! Appends nothing.

		The semantic model has no block type for a decorative area, and the base implementation would report
		the item as unsupported on every export. The exported document simply carries the title block without
		its background.
	*/
	void appendSemanticBlocks(std::vector<SemanticBlock> & blocks) const override;

private:
	/*! Height in device pixels. */
	double			m_height;
	QColor			m_color;
	QColor			m_ruleColor;
	/*! Height of the top rule in device pixels. */
	double			m_ruleHeight;
};

} // namespace QtExt

#endif // QtExt_ReportFrameItemBandH
