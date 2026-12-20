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

#include "QtExt_SmartLabel.h"

#include <cmath>

#include <QFontMetrics>
#include <QHash>
#include <QImage>
#include <QPaintEvent>
#include <QPainter>
#include <QPixmap>
#include <QSizePolicy>
#include <QTextLayout>
#include <QTextOption>
#include <QtSvg/QSvgRenderer>

namespace QtExt {

// Layout constants (in device-independent pixels).
static constexpr int PADDING_H		= 8;	// left/right padding
static constexpr int PADDING_V		= 6;	// top/bottom padding
static constexpr int ICON_SIZE		= 14;	// icon edge length
static constexpr int ICON_GAP		= 8;	// gap between icon and text
static constexpr int CORNER_RADIUS	= 4;	// same as push buttons (PhantomStyle)


/*! Per-mode icon, background and border color and SVG icon path. The text itself is drawn
	in the palette's text color, except in Hint mode, which uses the icon color for the text. */
struct ModeStyle {
	const char	*m_iconColor;
	const char	*m_bgColor;
	const char	*m_borderColor;
	const char	*m_iconPath;
};

static const ModeStyle MODE_STYLES_LIGHT[SmartLabel::NUM_SM] = {
	// SM_Info     - blue
	{ "#1f6fb2",  "#e9f0f7",  "#bcd2e8",  ":/gfx/smartlabel_info.svg" },
	// SM_Warning  - amber
	{ "#b07600",  "#f8f0dc",  "#e6cf98",  ":/gfx/smartlabel_warning.svg" },
	// SM_Critical - red
	{ "#c03a3a",  "#f8e7e6",  "#e4b6b4",  ":/gfx/smartlabel_critical.svg" },
	// SM_Success  - green
	{ "#128a6a",  "#e3f2ec",  "#a9d9c8",  ":/gfx/smartlabel_success.svg" },
	// SM_Hint     - muted text only, no box and icon
	{ "#5f676c",  "#ffffff",  "#ffffff",  ":/gfx/smartlabel_info.svg" },
};

static const ModeStyle MODE_STYLES_DARK[SmartLabel::NUM_SM] = {
	// SM_Info     - light blue on dark blue-gray
	{ "#7fb2e0",  "#28343d",  "#3d5466",  ":/gfx/smartlabel_info.svg" },
	// SM_Warning  - amber on dark brown
	{ "#e0b13a",  "#363224",  "#5a4d28",  ":/gfx/smartlabel_warning.svg" },
	// SM_Critical - light red on dark red
	{ "#e5726b",  "#382a2b",  "#64403f",  ":/gfx/smartlabel_critical.svg" },
	// SM_Success  - mint on dark green
	{ "#5ad8a4",  "#243833",  "#35604f",  ":/gfx/smartlabel_success.svg" },
	// SM_Hint     - muted text only, no box and icon
	{ "#a4a6a8",  "#000000",  "#000000",  ":/gfx/smartlabel_info.svg" },
};

static bool s_darkMode				= false;

static const ModeStyle & styleFor(SmartLabel::Mode mode) {
	return s_darkMode ? MODE_STYLES_DARK[mode] : MODE_STYLES_LIGHT[mode];
}


/*! Renders an SVG icon to a pixmap at the requested device-pixel ratio, with the
	silhouette re-tinted in the mode's icon color of the current scheme.
	The result is cached per (mode, dark-flag, dpr) tuple. */
static QPixmap iconPixmap(SmartLabel::Mode mode, qreal dpr) {
	static QHash<quint64, QPixmap> cache;
	const quint64 dprKey = static_cast<quint64>(qRound(dpr * 100.0));
	const quint64 key = (static_cast<quint64>(mode) << 16)
						| (static_cast<quint64>(s_darkMode ? 1 : 0) << 8)
						| dprKey;
	auto it = cache.constFind(key);
	if (it != cache.constEnd())
		return *it;

	const ModeStyle & ms = styleFor(mode);
	QSvgRenderer renderer(QString::fromLatin1(ms.m_iconPath));
	QImage img(QSize(ICON_SIZE, ICON_SIZE) * dpr, QImage::Format_ARGB32_Premultiplied);
	img.fill(Qt::transparent);
	{
		QPainter p(&img);
		p.setRenderHint(QPainter::Antialiasing);
		renderer.render(&p, QRectF(0, 0, img.width(), img.height()));
	}
	{
		QPainter p(&img);
		p.setCompositionMode(QPainter::CompositionMode_SourceIn);
		p.fillRect(img.rect(), QColor(ms.m_iconColor));
	}
	QPixmap pm = QPixmap::fromImage(img);
	pm.setDevicePixelRatio(dpr);
	cache.insert(key, pm);
	return pm;
}


SmartLabel::SmartLabel(QWidget * parent) :
	QLabel(parent)
{
	init();
}


SmartLabel::SmartLabel(const QString & text, QWidget * parent) :
	QLabel(text, parent)
{
	init();
}


void SmartLabel::setMode(Mode mode) {
	if (m_mode == mode)
		return;
	m_mode = mode;
	updateGeometry();
	update();
}


void SmartLabel::setDarkMode(bool dark) {
	s_darkMode = dark;
}


int SmartLabel::heightForWidth(int w) const {
	if (text().isEmpty())
		return 0;
	const int textH = textHeightForWidth(w);
	const int contentH = m_mode == SM_Hint ? textH : std::max(textH, ICON_SIZE);
	return contentH + 2 * verticalPadding();
}


QSize SmartLabel::minimumSizeHint() const {
	// Minimum width: padding + icon + gap + ~10 chars of text.
	const QFontMetrics fm(textFont());
	const int textMin = fm.averageCharWidth() * 10;
	const int w = textLeft() + horizontalPadding() + textMin;
	// Minimum height: one line; layout uses heightForWidth() for the actual height.
	const int h = 2 * verticalPadding() + (m_mode == SM_Hint ? fm.height() : std::max(fm.height(), ICON_SIZE));
	return QSize(w, h);
}


QSize SmartLabel::sizeHint() const {
	// Preferred width: wide enough that typical info text wraps to 1-2 lines.
	const int textPref = QFontMetrics(textFont()).averageCharWidth() * 40;
	const int w = textLeft() + horizontalPadding() + textPref;
	return QSize(w, heightForWidth(w));
}


int SmartLabel::singleLineWidth() const {
	// widest line - '\n' starts a new one
	const QFontMetricsF metrics(textFont());
	qreal widest = 0;
	for (const QString & line : text().split(QLatin1Char('\n')))
		widest = std::max(widest, metrics.horizontalAdvance(line));
	const int textW = static_cast<int>(std::ceil(widest));
	return textLeft() + horizontalPadding() + textW + 1;	// +1: avoid wrap from rounding
}


void SmartLabel::paintEvent(QPaintEvent * /*event*/) {
	if (text().isEmpty())
		return;

	const ModeStyle & ms = styleFor(m_mode);
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing);
	p.setRenderHint(QPainter::TextAntialiasing);

	// In a box higher than its content (e.g. as high as the buttons beside it) the content is centered vertically.
	int top = verticalPadding();
	if (m_mode != SM_Hint)
		top += std::max(0, (height() - heightForWidth(width())) / 2);

	if (m_mode != SM_Hint) {
		// Background with a thin border in the mode's tint.
		p.setPen(QPen(QColor(ms.m_borderColor), 1.0));
		p.setBrush(QColor(ms.m_bgColor));
		p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), CORNER_RADIUS, CORNER_RADIUS);

		// Icon (centered on the first text line).
		const QPixmap pm = iconPixmap(m_mode, devicePixelRatioF());
		const int lineH = QFontMetrics(textFont()).height();
		const QRect iconRect(PADDING_H, top + (lineH - ICON_SIZE) / 2, ICON_SIZE, ICON_SIZE);
		p.drawPixmap(iconRect, pm);
	}

	// Text area to the right of the icon.
	const int textX = textLeft();
	const int textWidth = std::max(0, width() - textX - horizontalPadding());
	if (textWidth <= 0)
		return;

	QTextLayout layout(layoutText(text()), textFont());
	QTextOption opt;
	opt.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
	opt.setAlignment(Qt::AlignLeft | Qt::AlignTop);
	layout.setTextOption(opt);

	qreal y = 0;
	layout.beginLayout();
	while (true) {
		QTextLine line = layout.createLine();
		if (!line.isValid())
			break;
		line.setLineWidth(textWidth);
		line.setPosition(QPointF(textX, top + y));
		y += line.height();
	}
	layout.endLayout();

	if (m_mode == SM_Hint)
		p.setPen(QColor(ms.m_iconColor));
	else
		p.setPen(palette().color(QPalette::WindowText));
	layout.draw(&p, QPointF(0, 0));
}


void SmartLabel::init() {
	setTextFormat(Qt::PlainText);
	setMargin(0);
	setWordWrap(false);				// we do our own wrapping
	setAttribute(Qt::WA_TranslucentBackground, false);
	QSizePolicy sp(QSizePolicy::Preferred, QSizePolicy::Preferred);
	sp.setHeightForWidth(true);
	setSizePolicy(sp);
}


QString SmartLabel::layoutText(const QString & text) {
	// QTextLayout only breaks at QChar::LineSeparator, not at '\n'
	QString res = text;
	res.replace(QLatin1Char('\n'), QChar(QChar::LineSeparator));
	return res;
}


int SmartLabel::horizontalPadding() const {
	return m_mode == SM_Hint ? 0 : PADDING_H;
}


int SmartLabel::verticalPadding() const {
	return m_mode == SM_Hint ? 0 : PADDING_V;
}


int SmartLabel::textLeft() const {
	return m_mode == SM_Hint ? 0 : PADDING_H + ICON_SIZE + ICON_GAP;
}


QFont SmartLabel::textFont() const {
	QFont f = font();
	// hints are drawn in italics
	if (m_mode == SM_Hint)
		f.setItalic(true);
	return f;
}


int SmartLabel::textHeightForWidth(int totalWidth) const {
	const int textWidth = totalWidth - textLeft() - horizontalPadding();
	if (textWidth <= 0 || text().isEmpty())
		return 0;

	QTextLayout layout(layoutText(text()), textFont());
	QTextOption opt;
	opt.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
	opt.setAlignment(Qt::AlignLeft | Qt::AlignTop);
	layout.setTextOption(opt);

	qreal y = 0;
	layout.beginLayout();
	while (true) {
		QTextLine line = layout.createLine();
		if (!line.isValid())
			break;
		line.setLineWidth(textWidth);
		line.setPosition(QPointF(0, y));
		y += line.height();
	}
	layout.endLayout();
	return static_cast<int>(std::ceil(y));
}

} // namespace QtExt
