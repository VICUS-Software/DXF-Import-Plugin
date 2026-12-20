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

#include "QtExt_ReportGraphics.h"

#include <algorithm>
#include <cmath>

#include <QFile>
#include <QFontMetricsF>
#include <QLinearGradient>
#include <QLocale>
#include <QPainterPath>
#include <QSvgRenderer>

#include "QtExt_ReportStyle.h"

namespace QtExt {

QColor ReportGraphicsColors::primary() const {
	return m_primary.isValid() ? m_primary : ReportStyle::palette().m_primary;
}


ReportCanvas::ReportCanvas(int pixelWidth, double unitHeight, double unitWidth) :
	m_pixmap(std::max(1, pixelWidth), std::max(1, (int)std::ceil(unitHeight * pixelWidth / unitWidth)))
{
	const double scale = pixelWidth / unitWidth;
	m_pixmap.fill(Qt::white);
	m_painter.begin(&m_pixmap);
	m_painter.setRenderHint(QPainter::Antialiasing);
	m_painter.setRenderHint(QPainter::TextAntialiasing);
	m_painter.scale(scale, scale);
}


QFont ReportCanvas::font(const QFont & base, double sizeInUnits, bool bold) const {
	QFont f(base);
	f.setPointSizeF(sizeInUnits * 72.0 / m_pixmap.logicalDpiY());
	f.setBold(bold);
	return f;
}


double ReportCanvas::textWidth(const QFont & font, const QString & s) {
	return QFontMetricsF(font, &m_pixmap).horizontalAdvance(s);
}


void ReportCanvas::text(const QFont & font, const QColor & color, double x, double y, const QString & s,
						Qt::Alignment align)
{
	m_painter.setFont(font);
	m_painter.setPen(color);
	const double w = textWidth(font, s);
	if (align & Qt::AlignRight)
		x -= w;
	else if (align & Qt::AlignHCenter)
		x -= w / 2;
	ReportStyle::drawText(m_painter, QPointF(x, y), s);
}


QPixmap ReportCanvas::finish() {
	if (m_painter.isActive())
		m_painter.end();
	return m_pixmap;
}


QString reportNumber(double value, int decimals) {
	return QLocale().toString(value, 'f', decimals);
}


double reportNiceStep(double range, int count) {
	if (range <= 0)
		range = 1;
	const double raw = range / std::max(1, count);
	const double magnitude = std::pow(10.0, std::floor(std::log10(raw)));
	for (double f : {1.0, 2.0, 2.5, 5.0, 10.0})
		if (f * magnitude >= raw)
			return f * magnitude;
	return 10 * magnitude;
}


double reportNiceTicks(double maxValue, std::vector<double> & ticks, int count) {
	ticks.clear();
	if (maxValue <= 0)
		maxValue = 1;
	const double step = reportNiceStep(maxValue, count);
	const double top = std::ceil(maxValue / step) * step;
	for (double t = 0; t <= top + 1e-9; t += step)
		ticks.push_back(t);
	return top;
}


int reportStepDecimals(double step) {
	step = std::fabs(step);
	for (int d = 0; d < 3; ++d) {
		const double scaled = step * std::pow(10.0, d);
		if (std::fabs(scaled - std::round(scaled)) < 1e-6 * std::max(1.0, scaled))
			return d;
	}
	return 3;
}


QColor reportPastel(const QColor & color, double washToWhite) {
	return QColor((int)(color.red()   + washToWhite*(255 - color.red())),
				  (int)(color.green() + washToWhite*(255 - color.green())),
				  (int)(color.blue()  + washToWhite*(255 - color.blue())));
}


void reportIcon(QPainter & p, const QString & icon, const QRectF & rect, const QColor & color) {
	if (icon == "energy") {
		// lightning in a 24 x 24 grid
		const double s = rect.width() / 24;
		QPainterPath bolt;
		bolt.moveTo(13, 3);
		bolt.lineTo(5, 14);
		bolt.lineTo(11, 14);
		bolt.lineTo(10, 21);
		bolt.lineTo(18, 10);
		bolt.lineTo(12, 10);
		bolt.closeSubpath();
		p.save();
		p.translate(rect.topLeft());
		p.scale(s, s);
		p.setBrush(Qt::NoBrush);
		p.setPen(QPen(color, 1.9, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
		p.drawPath(bolt);
		p.restore();
		return;
	}
	const bool path = icon.startsWith(':') || icon.contains('/');
	QFile f(path ? icon : QString(":/icons/modern-light/svg/%1.svg").arg(icon));
	if (!f.open(QIODevice::ReadOnly))
		return;
	QSvgRenderer renderer(f.readAll());
	renderer.render(&p, rect);
}


QPixmap reportKeyFigures(const std::vector<ReportKeyFigure> & figures, const QFont & font, int pixelWidth,
						 const ReportGraphicsColors & colors)
{
	const double rowHeight = 19;
	const QColor primary = colors.primary();
	ReportCanvas c(pixelWidth, figures.size() * rowHeight + 2);
	QPainter & p = c.painter();
	const QFont label = c.font(font, 8.5);
	const QFont value = c.font(font, 10, true);
	const QFont small = c.font(font, 8, true);
	const QFont unit = c.font(font, 7.5);
	p.setPen(QPen(primary, 1.2));
	p.drawLine(QPointF(0, 0.6), QPointF(REPORT_GRAPHICS_UNITS, 0.6));
	for (unsigned int i = 0; i < figures.size(); ++i) {
		const ReportKeyFigure & f = figures[i];
		const double y = 1.2 + i * rowHeight;
		const double x = f.m_indent ? 18 : 0;
		if (!f.m_icon.isEmpty())
			reportIcon(p, f.m_icon, QRectF(x + 1, y + 3.5, 12, 12), primary);
		c.text(label, f.m_indent ? colors.m_muted : colors.m_ink, x + 18, y + 12.5, f.m_label);
		c.text(f.m_indent ? small : value, primary, 400, y + 13, f.m_value, Qt::AlignRight);
		c.text(unit, colors.m_muted, 408, y + 12.5, f.m_unit);
		p.setPen(QPen(colors.m_rule, 0.6));
		p.drawLine(QPointF(0, y + rowHeight), QPointF(REPORT_GRAPHICS_UNITS, y + rowHeight));
	}
	return c.finish();
}


QPixmap reportScales(const std::vector<ReportScale> & scales, const QFont & font, int pixelWidth,
					 const ReportGraphicsColors & colors)
{
	const double ROW = 46;
	ReportCanvas c(pixelWidth, scales.size() * ROW + 4);
	QPainter & p = c.painter();
	const QFont label = c.font(font, 8, true);
	const QFont small = c.font(font, 7);
	const double x0 = 52, x1 = REPORT_GRAPHICS_UNITS - 78;

	for (unsigned int r = 0; r < scales.size(); ++r) {
		const ReportScale & s = scales[r];
		const double top = r * ROW + 8;		// top of the band, the marker sits above it
		const double band = 9;

		double lo = 0, hi = 1, step = 1;
		if (s.m_fixedRange) {
			lo = s.m_min;
			hi = s.m_max > s.m_min ? s.m_max : s.m_min + 1;
			step = reportNiceStep(hi - lo, 4);
		}
		else {
			// the band reaches a quarter beyond the largest of value and targets, up to a round tick
			double maxValue = s.m_value;
			for (const ReportScaleTarget & t : s.m_targets)
				maxValue = std::max(maxValue, t.m_value);
			maxValue = maxValue > 0 ? 1.25 * maxValue : 1;
			step = reportNiceStep(maxValue, 4);
			hi = std::ceil(maxValue / step) * step;
		}
		auto X = [&](double v) { return x0 + std::max(0.0, std::min(1.0, (v - lo) / (hi - lo))) * (x1 - x0); };

		c.text(label, colors.m_ink, 0, top + band - 1, s.m_name);
		// the unit wraps at its spaces where it is wider than the room right of the band
		const double unitWidth = REPORT_GRAPHICS_UNITS - x1 - 6;
		QStringList unitLines;
		for (const QString & word : s.m_unit.split(' ', Qt::SkipEmptyParts)) {
			if (!unitLines.isEmpty() && c.textWidth(small, unitLines.back() + ' ' + word) <= unitWidth)
				unitLines.back() += ' ' + word;
			else
				unitLines << word;
		}
		for (int i = 0; i < unitLines.size(); ++i)
			c.text(small, colors.m_muted, x1 + 6, top + band - 1 + (i - 0.5 * (unitLines.size() - 1)) * 8,
				   unitLines[i]);

		QLinearGradient g(x0, 0, x1, 0);
		g.setColorAt(0, s.m_higherIsBetter ? colors.m_bad : colors.m_good);
		g.setColorAt(s.m_higherIsBetter ? 0.55 : 0.45, colors.m_medium);
		g.setColorAt(1, s.m_higherIsBetter ? colors.m_good : colors.m_bad);
		p.setPen(Qt::NoPen);
		p.setBrush(g);
		p.drawRoundedRect(QRectF(x0, top, x1 - x0, band), 1.5, 1.5);

		const int tickDecimals = reportStepDecimals(step);
		const double first = std::ceil(lo / step - 1e-9);
		for (int k = 0; (first + k) * step <= hi + 1e-9 * std::max(1.0, std::fabs(hi)); ++k) {
			const double t = (first + k) * step;
			c.text(small, colors.m_muted, X(t), top + band + 9, reportNumber(t, tickDecimals), Qt::AlignHCenter);
		}

		// target values: dashed line through the band, label below the ticks, labels side by side
		std::vector<ReportScaleTarget> targets = s.m_targets;
		std::sort(targets.begin(), targets.end(),
				  [](const ReportScaleTarget & a, const ReportScaleTarget & b) { return a.m_value < b.m_value; });
		double labelEnd = -1e10;
		for (const ReportScaleTarget & t : targets) {
			if (t.m_value < lo || t.m_value > hi || (!s.m_fixedRange && t.m_value <= 0))
				continue;
			const double xt = X(t.m_value);
			p.setPen(QPen(colors.m_ink, 1.2, Qt::DashLine));
			p.drawLine(QPointF(xt, top - 2), QPointF(xt, top + band + 2));
			const int decimals = s.m_decimals >= 0 ? s.m_decimals : (t.m_value < 10 ? 1 : 0);
			const QString text = QString("%1 %2").arg(t.m_label, reportNumber(t.m_value, decimals));
			const double w = c.textWidth(small, text);
			double xs = std::max(labelEnd + 6, xt - w / 2);
			xs = std::max(0.0, std::min(REPORT_GRAPHICS_UNITS - w, xs));
			labelEnd = xs + w;
			c.text(small, colors.m_ink, xs, top + band + 19, text);
		}

		// marked value
		const double xv = X(s.m_value);
		QPainterPath tri;
		tri.moveTo(xv - 3.5, top - 7);
		tri.lineTo(xv + 3.5, top - 7);
		tri.lineTo(xv, top - 1);
		tri.closeSubpath();
		p.setPen(Qt::NoPen);
		p.setBrush(colors.m_ink);
		p.drawPath(tri);
	}
	return c.finish();
}


QPixmap reportBarChart(const ReportBarChart & chart, const QFont & font, int pixelWidth, double share,
					   const ReportGraphicsColors & colors)
{
	const double unitWidth = REPORT_GRAPHICS_UNITS * share;
	ReportCanvas c(pixelWidth, chart.m_height, unitWidth);
	QPainter & p = c.painter();
	const QFont small = c.font(font, 7);
	const unsigned int n = (unsigned int)chart.m_values.size();
	if (n == 0)
		return c.finish();

	// round ticks over the values and zero
	double lo = 0, hi = 0;
	for (double v : chart.m_values) {
		lo = std::min(lo, v);
		hi = std::max(hi, v);
	}
	const double step = reportNiceStep(hi - lo > 0 ? hi - lo : 1, 5);
	lo = std::floor(lo / step + 1e-9) * step;
	hi = std::ceil(hi / step - 1e-9) * step;
	if (hi - lo < step / 2)
		hi = lo + step;
	const int tickDecimals = reportStepDecimals(step);
	const int ticks = (int)std::lround((hi - lo) / step);
	double tickWidth = 0;
	for (int k = 0; k <= ticks; ++k)
		tickWidth = std::max(tickWidth, c.textWidth(small, reportNumber(lo + k * step, tickDecimals)));

	// the unit above the tick labels, the categories below the bars
	const double x0 = std::max(20.0, tickWidth + 6), yTop = 20, y0 = chart.m_height - 16;
	const double w = unitWidth - x0 - 2;
	auto Y = [&](double v) { return y0 - (v - lo) / (hi - lo) * (y0 - yTop); };
	if (!chart.m_unit.isEmpty())
		c.text(small, colors.m_muted, 0, 8, chart.m_unit);
	for (int k = 0; k <= ticks; ++k) {
		const double t = lo + k * step;
		p.setPen(QPen(colors.m_rule, 0.6));
		p.drawLine(QPointF(x0, Y(t)), QPointF(x0 + w, Y(t)));
		c.text(small, colors.m_muted, x0 - 4, Y(t) + 2.5, reportNumber(t, tickDecimals), Qt::AlignRight);
	}

	double largest = 0;
	for (double v : chart.m_values)
		largest = std::max(largest, std::fabs(v));
	const int decimals = chart.m_decimals >= 0 ? chart.m_decimals : (largest >= 100 ? 0 : (largest >= 10 ? 1 : 2));
	const double barStep = w / n;
	for (unsigned int i = 0; i < n; ++i) {
		const double v = chart.m_values[i];
		const bool own = i < chart.m_colors.size() && chart.m_colors[i].isValid();
		const QColor fill = own ? chart.m_colors[i] : colors.m_tint;
		const double bx = x0 + i * barStep + barStep * 0.18;
		p.setPen(Qt::NoPen);
		p.setBrush(fill);
		p.drawRect(QRectF(QPointF(bx, Y(std::max(v, 0.0))), QPointF(bx + barStep * 0.64, Y(std::min(v, 0.0)))));
		if (chart.m_valueLabels) {
			const QString s = reportNumber(v, decimals);
			if (c.textWidth(small, s) < barStep - 1)
				c.text(small, colors.m_ink, x0 + (i + 0.5) * barStep, v >= 0 ? Y(v) - 2.5 : Y(v) + 8, s,
					   Qt::AlignHCenter);
		}
	}

	// every second category where the labels do not fit side by side
	double labelWidth = 0;
	for (const QString & s : chart.m_categories)
		labelWidth = std::max(labelWidth, c.textWidth(small, s));
	const unsigned int every = labelWidth < barStep - 2 ? 1 : (unsigned int)std::ceil((labelWidth + 2) / barStep);
	for (unsigned int i = 0; i < n && i < (unsigned int)chart.m_categories.size(); i += every)
		c.text(small, colors.m_muted, x0 + (i + 0.5) * barStep, y0 + 10, chart.m_categories[(int)i], Qt::AlignHCenter);

	p.setPen(QPen(colors.primary(), 1));
	p.drawLine(QPointF(x0, Y(0)), QPointF(x0 + w, Y(0)));
	return c.finish();
}


QPixmap reportColorLegend(const ReportColorLegend & legend, const QFont & font, int pixelWidth, double share,
						  const ReportGraphicsColors & colors)
{
	const double unitWidth = REPORT_GRAPHICS_UNITS * share;
	ReportCanvas c(pixelWidth, 30, unitWidth);
	QPainter & p = c.painter();
	const QFont label = c.font(font, 8, true);
	const QFont small = c.font(font, 7);
	const double top = 4, band = 9;
	const double x0 = legend.m_title.isEmpty() ? 0 : c.textWidth(label, legend.m_title) + 8;
	const double x1 = unitWidth - (legend.m_unit.isEmpty() ? 0 : c.textWidth(small, legend.m_unit) + 6);
	if (x1 - x0 < 10)
		return c.finish();
	if (!legend.m_title.isEmpty())
		c.text(label, colors.m_ink, 0, top + band - 1, legend.m_title);
	if (!legend.m_unit.isEmpty())
		c.text(small, colors.m_muted, x1 + 6, top + band - 1, legend.m_unit);

	// tick label centred below x, kept within the legend
	auto tickLabel = [&](double x, const QString & s) {
		p.setPen(QPen(colors.m_muted, 0.6));
		p.drawLine(QPointF(x, top + band), QPointF(x, top + band + 2.5));
		const double w = c.textWidth(small, s);
		c.text(small, colors.m_muted, std::max(0.0, std::min(unitWidth - w, x - w / 2)), top + band + 11, s);
	};
	auto decimalsOf = [&legend](double v) {
		return legend.m_decimals >= 0 ? legend.m_decimals : reportStepDecimals(v);
	};

	const unsigned int classes = (unsigned int)legend.m_classColors.size();
	if (classes > 0) {
		const double boxWidth = (x1 - x0) / classes;
		for (unsigned int i = 0; i < classes; ++i) {
			const QRectF box(x0 + i * boxWidth, top, boxWidth, band);
			p.setPen(QPen(Qt::white, 1));
			p.setBrush(legend.m_classColors[i]);
			p.drawRect(box);
			if (i < (unsigned int)legend.m_classLabels.size()) {
				const QString & s = legend.m_classLabels[(int)i];
				const bool dark = ReportStyle::luminance(legend.m_classColors[i]) < 0.35;
				const QColor ink = dark ? QColor(Qt::white) : colors.m_ink;
				if (c.textWidth(small, s) < boxWidth - 4)
					c.text(small, ink, box.center().x(), top + band - 2, s, Qt::AlignHCenter);
			}
		}
		for (unsigned int i = 0; i + 1 < classes && i < legend.m_breaks.size(); ++i)
			tickLabel(x0 + (i + 1) * boxWidth, reportNumber(legend.m_breaks[i], decimalsOf(legend.m_breaks[i])));
		return c.finish();
	}

	if (legend.m_stops.empty())
		return c.finish();
	const double lo = legend.m_stops.front().m_value;
	const double hi = legend.m_stops.back().m_value > lo ? legend.m_stops.back().m_value : lo + 1;
	auto X = [&](double v) { return x0 + std::max(0.0, std::min(1.0, (v - lo) / (hi - lo))) * (x1 - x0); };
	QLinearGradient g(x0, 0, x1, 0);
	for (const ReportColorStop & s : legend.m_stops)
		g.setColorAt(std::max(0.0, std::min(1.0, (s.m_value - lo) / (hi - lo))), s.m_color);
	p.setPen(Qt::NoPen);
	p.setBrush(g);
	p.drawRoundedRect(QRectF(x0, top, x1 - x0, band), 1.5, 1.5);

	std::vector<double> ticks = legend.m_ticks;
	int tickDecimals = -1;
	if (ticks.empty()) {
		const double step = reportNiceStep(hi - lo, 5);
		tickDecimals = reportStepDecimals(step);
		const double first = std::ceil(lo / step - 1e-9);
		for (int k = 0; (first + k) * step <= hi + 1e-9 * std::max(1.0, std::fabs(hi)); ++k)
			ticks.push_back((first + k) * step);
	}
	for (unsigned int i = 0; i < ticks.size(); ++i) {
		const int d = legend.m_decimals < 0 && tickDecimals >= 0 ? tickDecimals : decimalsOf(ticks[i]);
		QString s = reportNumber(ticks[i], d);
		if (legend.m_openUpperEnd && i + 1 == ticks.size())
			s = QString("≥ %1").arg(s);
		tickLabel(X(ticks[i]), s);
	}
	return c.finish();
}

} // namespace QtExt
