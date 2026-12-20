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

#ifndef QtExt_ReportGraphicsH
#define QtExt_ReportGraphicsH

#include <vector>

#include <QColor>
#include <QFont>
#include <QPainter>
#include <QPixmap>
#include <QStringList>

#include "QtExt_global.h"

namespace QtExt {

/*! Width of the drawing coordinate system of the report figures: the full text width of a page has 540 units, so a
	text drawn with a size of 7 units has the same size in every figure, whatever its pixel width.
*/
constexpr double REPORT_GRAPHICS_UNITS = 540;

/*! Colours of the report figures. The defaults are the blue-grey tones of the VICUS reports. */
struct QtExt_EXPORT ReportGraphicsColors {
	/*! m_primary, or the primary colour of ReportStyle::palette() where it is not set. */
	QColor primary() const;

	QColor		m_ink		= QColor(0x1D,0x2B,0x33);	///< Text, markers.
	QColor		m_muted		= QColor(0x4E,0x5F,0x69);	///< Secondary text: units, tick labels.
	QColor		m_rule		= QColor(0xD5,0xDE,0xE2);	///< Hairlines, grid lines.
	QColor		m_primary;								///< Values, axes, top rule; invalid: palette primary.
	QColor		m_tint		= QColor(0x9F,0xD9,0xC4);	///< Default fill of bars.
	QColor		m_good		= QColor(0x3C,0xAA,0x78);	///< Good end of a scale band.
	QColor		m_medium	= QColor(0xE8,0xB4,0x3A);	///< Middle of a scale band.
	QColor		m_bad		= QColor(0xD0,0x55,0x45);	///< Poor end of a scale band.
};

/*! A white pixmap \a pixelWidth wide with a painter scaled to drawing units: \a unitWidth units span the pixmap,
	the text width of a page has REPORT_GRAPHICS_UNITS. A figure printed over a share of the text width passes
	that share of REPORT_GRAPHICS_UNITS, so its text keeps the size of the other figures.
*/
class QtExt_EXPORT ReportCanvas {
public:
	/*! \a unitHeight is the height in drawing units. */
	ReportCanvas(int pixelWidth, double unitHeight, double unitWidth = REPORT_GRAPHICS_UNITS);
	ReportCanvas(const ReportCanvas &) = delete;
	ReportCanvas & operator=(const ReportCanvas &) = delete;

	/*! Painter in drawing units. */
	QPainter & painter() { return m_painter; }
	/*! \a base with a height of \a sizeInUnits drawing units. */
	QFont font(const QFont & base, double sizeInUnits, bool bold = false) const;
	/*! Width of \a s in drawing units. */
	double textWidth(const QFont & font, const QString & s);
	/*! Draws \a s with its baseline at \a y; \a align left, right or centred on \a x. */
	void text(const QFont & font, const QColor & color, double x, double y, const QString & s,
			  Qt::Alignment align = Qt::AlignLeft);
	/*! Ends painting and returns the pixmap. */
	QPixmap finish();

private:
	QPixmap		m_pixmap;
	QPainter	m_painter;
};

/*! \a value with \a decimals decimals in the format of the report language. */
QString QtExt_EXPORT reportNumber(double value, int decimals);

/*! Round step (1, 2, 2.5, 5 times a power of ten) that divides \a range into about \a count steps. */
double QtExt_EXPORT reportNiceStep(double range, int count);

/*! Round upper end of an axis from 0 to at least \a maxValue and its \a ticks, about \a count steps. */
double QtExt_EXPORT reportNiceTicks(double maxValue, std::vector<double> & ticks, int count = 5);

/*! Decimals needed to print the multiples of \a step, at most 3. */
int QtExt_EXPORT reportStepDecimals(double step);

/*! Light tint of \a color. */
QColor QtExt_EXPORT reportPastel(const QColor & color, double washToWhite = 0.72);

/*! Draws the icon \a icon into \a rect: the path of an SVG file or resource (starting with ':' or containing '/'),
	"energy" for a lightning symbol drawn in \a color, otherwise the name of an icon of the modern icon theme of the
	application (":/icons/modern-light/svg/<name>.svg"). Nothing is drawn where the file does not exist.
*/
void QtExt_EXPORT reportIcon(QPainter & p, const QString & icon, const QRectF & rect, const QColor & color);


// *** Key figures ***

/*! One line of a key figure list. */
struct QtExt_EXPORT ReportKeyFigure {
	QString		m_icon;				///< Icon, see reportIcon(); empty for none.
	QString		m_label;
	QString		m_value;			///< Formatted value.
	QString		m_unit;				///< Unit or a short remark behind the value.
	bool		m_indent = false;	///< Indented line in smaller type, e.g. a share of the line above.
};

/*! Ruled list of key figures: icon, label, value in the primary colour, unit; 19 drawing units per line. */
QPixmap QtExt_EXPORT reportKeyFigures(const std::vector<ReportKeyFigure> & figures, const QFont & font, int pixelWidth,
									  const ReportGraphicsColors & colors = ReportGraphicsColors());


// *** Scales with target marks ***

/*! A target value marked on a scale. */
struct QtExt_EXPORT ReportScaleTarget {
	double		m_value = 0;
	QString		m_label;			///< Printed before the value below the band.
};

/*! One scale: a band from good to poor, the value as a marker above it, targets as dashed lines through it. */
struct QtExt_EXPORT ReportScale {
	QString							m_name;					///< Bold name left of the band.
	QString							m_unit;					///< Unit right of the band.
	double							m_value = 0;			///< Marked value, clamped to the band.
	std::vector<ReportScaleTarget>	m_targets;
	/*! Band from m_min to m_max; otherwise from 0 to a round value a quarter beyond the value and the targets. */
	bool							m_fixedRange = false;
	double							m_min = 0;
	double							m_max = 100;
	/*! Band from poor (left) to good (right) instead of from good to poor. */
	bool							m_higherIsBetter = false;
	/*! Decimals of the target values, -1: one below 10, none above. */
	int								m_decimals = -1;
};

/*! Scales below each other, 46 drawing units per scale. Targets that lie outside the band are left out, on an
	automatic range also targets of 0 or less (unset).
*/
QPixmap QtExt_EXPORT reportScales(const std::vector<ReportScale> & scales, const QFont & font, int pixelWidth,
								  const ReportGraphicsColors & colors = ReportGraphicsColors());


// *** Bar chart ***

/*! Bars of one value series over categories, e.g. the twelve months of a year. */
struct QtExt_EXPORT ReportBarChart {
	QStringList				m_categories;			///< Labels below the bars.
	std::vector<double>		m_values;				///< One value per category.
	/*! Fill per bar; a missing entry or an invalid colour takes ReportGraphicsColors::m_tint. */
	std::vector<QColor>		m_colors;
	QString					m_unit;					///< Unit above the y axis.
	bool					m_valueLabels = true;	///< Values above the bars where they fit.
	int						m_decimals = -1;		///< Decimals of the value labels, -1: by the largest value.
	double					m_height = 150;			///< Height in drawing units.
};

/*! Bar chart with a y axis from round ticks; drawn for \a share of the text width. Negative values hang below the
	zero line.
*/
QPixmap QtExt_EXPORT reportBarChart(const ReportBarChart & chart, const QFont & font, int pixelWidth, double share = 1,
									const ReportGraphicsColors & colors = ReportGraphicsColors());


// *** Colour legend ***

/*! Colour at a value of a continuous colour ramp. */
struct QtExt_EXPORT ReportColorStop {
	double		m_value = 0;
	QColor		m_color;
};

/*! Horizontal legend of a false-colour image: either a continuous ramp (m_stops) or discrete classes
	(m_classColors with m_breaks between them). Discrete classes take precedence where both are given.
*/
struct QtExt_EXPORT ReportColorLegend {
	QString							m_title;				///< Bold title left of the ramp, may be empty.
	QString							m_unit;					///< Unit right of the ramp, may be empty.

	/*! Continuous ramp: colours at increasing values, interpolated linearly in between. */
	std::vector<ReportColorStop>	m_stops;
	/*! Tick values of the continuous ramp; empty: round ticks from the first to the last stop. */
	std::vector<double>				m_ticks;
	/*! The last tick of the continuous ramp stands for itself and all values above ("≥ 5"). */
	bool							m_openUpperEnd = false;

	/*! Discrete classes, equally wide boxes from left to right. */
	std::vector<QColor>				m_classColors;
	/*! Boundaries between the classes, one less than classes; printed below the box borders. */
	std::vector<double>				m_breaks;
	/*! Optional names of the classes, printed inside the boxes where they fit. */
	QStringList						m_classLabels;

	/*! Decimals of the tick labels, -1: as many as the values need. */
	int								m_decimals = -1;
};

/*! Legend 30 drawing units high, drawn for \a share of the text width. */
QPixmap QtExt_EXPORT reportColorLegend(const ReportColorLegend & legend, const QFont & font, int pixelWidth,
									   double share = 1, const ReportGraphicsColors & colors = ReportGraphicsColors());

} // namespace QtExt

#endif // QtExt_ReportGraphicsH
