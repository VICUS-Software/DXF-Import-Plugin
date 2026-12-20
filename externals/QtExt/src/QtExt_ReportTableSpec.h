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

#ifndef QtExt_ReportTableSpecH
#define QtExt_ReportTableSpecH

#include <vector>

#include <QColor>
#include <QFont>
#include <QPixmap>
#include <QStringList>

#include "QtExt_global.h"
#include "QtExt_Table.h"

namespace QtExt {

/*! Content of a ruled report table: \a m_rightAligned columns hold numbers, \a m_shares are the column widths as
	shares of the table width, \a m_groupRows (data row indexes) name the block of rows below them.
*/
struct QtExt_EXPORT ReportTableSpec {
	QStringList					m_header;
	std::vector<QStringList>	m_rows;
	std::vector<double>			m_shares;
	std::vector<int>			m_rightAligned;
	std::vector<int>			m_groupRows;
	bool						m_totalRow = false;
	bool						m_small = false;
};

/*! Fills \a t with \a spec in the style of ReportStyle, \a tableWidth wide: header with rule, alternating row tint,
	group rows and total row.
*/
void QtExt_EXPORT fillReportTable(Table & t, const ReportTableSpec & spec, double tableWidth);

/*! Shares of \a values as one bar across \a pixelWidth, in the tints \a tintA and \a tintB alternately; a segment is
	labelled "label share %" in \a ink where the text fits. Used below the section drawing of a construction.
*/
QPixmap QtExt_EXPORT reportShareBar(const std::vector<double> & values, const std::vector<QString> & labels,
									const QFont & font, int pixelWidth, const QColor & tintA, const QColor & tintB,
									const QColor & ink);

} // namespace QtExt

#endif // QtExt_ReportTableSpecH
