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

#include "QtExt_ReportTableSpec.h"

#include <algorithm>
#include <cmath>

#include <QFontMetricsF>
#include <QPainter>

#include "QtExt_ReportStyle.h"

namespace QtExt {

void fillReportTable(Table & t, const ReportTableSpec & spec, double tableWidth) {
	const unsigned int cols = (unsigned int)spec.m_header.size();
	const unsigned int rows = (unsigned int)spec.m_rows.size() + 1;
	ReportStyle::tableInit(t, rows, cols, 0, 0, Qt::white, 1);
	t.setTableSize(QSize((int)tableWidth, -1));
	auto rightAligned = [&spec](unsigned int c) {
		return std::find(spec.m_rightAligned.begin(), spec.m_rightAligned.end(), (int)c) != spec.m_rightAligned.end();
	};
	auto cellText = [&spec](const QString & s) { return spec.m_small ? QString("<small>%1</small>").arg(s) : s; };
	// shares above 100 % in total (optional columns appended) would run past the margin, they are scaled down
	double shareSum = 0;
	for (double s : spec.m_shares)
		shareSum += s;
	const double shareScale = shareSum > 1.0 ? 1.0/shareSum : 1.0;
	for (unsigned int c = 0; c < cols; ++c) {
		t.setCellText(c, 0, cellText(ReportStyle::header(spec.m_header[(int)c])));
		t.cell(c, 0).setAlignment((rightAligned(c) ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignBottom);
		if (c < spec.m_shares.size())
			t.setColumnSizeFormat(c, CellSizeFormater::Fixed, spec.m_shares[c] * shareScale * tableWidth);
	}
	unsigned int shaded = 0;
	for (unsigned int r = 0; r < spec.m_rows.size(); ++r) {
		const bool group = std::find(spec.m_groupRows.begin(), spec.m_groupRows.end(), (int)r) != spec.m_groupRows.end();
		for (unsigned int c = 0; c < cols; ++c) {
			const QString s = c < (unsigned int)spec.m_rows[r].size() ? spec.m_rows[r][(int)c] : QString();
			t.setCellText(c, r + 1, cellText(group ? QString("<b>%1</b>").arg(s) : s));
			t.cell(c, r + 1).setAlignment((rightAligned(c) ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignTop);
			if (!group && shaded % 2 == 1)
				t.cell(c, r + 1).setBackgroundColor(ReportStyle::palette().m_tableRow);
		}
		// the shading starts anew below a group row
		shaded = group ? 0 : shaded + 1;
	}
	ReportStyle::applyRules(t, 1);
	for (int g : spec.m_groupRows)
		ReportStyle::styleGroupRow(t, (unsigned int)g + 1);
	if (spec.m_totalRow)
		ReportStyle::styleTotalRow(t);
}


QPixmap reportShareBar(const std::vector<double> & values, const std::vector<QString> & labels, const QFont & font,
					   int pixelWidth, const QColor & tintA, const QColor & tintB, const QColor & ink)
{
	// drawn in units of a 540 wide text column, 26 high
	const double UNITS = 540;
	const double scale = pixelWidth / UNITS;
	QPixmap pixmap(pixelWidth, std::max(1, (int)std::ceil(26 * scale)));
	pixmap.fill(Qt::white);
	QPainter p(&pixmap);
	p.setRenderHint(QPainter::Antialiasing);
	p.setRenderHint(QPainter::TextAntialiasing);
	p.scale(scale, scale);
	QFont label(font);
	label.setPointSizeF(7.5 * 72.0 / pixmap.logicalDpiY());
	p.setFont(label);
	const QFontMetricsF fm(label, &pixmap);

	double total = 0;
	for (double v : values)
		total += std::max(0.0, v);
	double x = 0;
	for (unsigned int i = 0; total > 0 && i < values.size(); ++i) {
		const double w = std::max(0.0, values[i]) / total * UNITS;
		if (w <= 0)
			continue;
		p.setPen(QPen(Qt::white, 1));
		p.setBrush(i % 2 == 0 ? tintA : tintB);
		p.drawRect(QRectF(x, 4, w, 18));
		const QString s = QString("%1 %2 %").arg(i < labels.size() ? labels[i] : QString())
				.arg(std::lround(100 * values[i] / total));
		const double tw = fm.horizontalAdvance(s);
		if (tw < w - 4) {
			p.setPen(ink);
			ReportStyle::drawText(p, QPointF(x + (w - tw) / 2, 16.5), s);
		}
		x += w;
	}
	p.end();
	return pixmap;
}

} // namespace QtExt
