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

#include "QtExt_ReportCheckIcon.h"

#include <algorithm>

#include <QFile>
#include <QHash>
#include <QImage>
#include <QPainter>
#include <QSvgRenderer>
#include <QTextDocument>
#include <QUrl>
#include <QVariant>

namespace QtExt {

/*! The icon is rendered at this multiple of the size it is printed with. */
static const int CHECK_ICON_RENDER_SCALE = 4;


QColor reportCheckColor(ReportCheck check) {
	switch (check) {
		case RC_Passed:			return QColor(0x12,0x9E,0x78);
		case RC_Failed:			return QColor(0xD1,0x43,0x43);
		case RC_Warning:		return QColor(0xD9,0x91,0x00);
		case RC_NotEvaluated:
		default:				return QColor(0x8A,0x97,0x9E);
	}
}


/*! SVG of the mark of \a check in a 24 x 24 view box: a badge at the lower right corner of a motif, or alone. */
static QByteArray checkMarkSvg(ReportCheck check, bool badge) {
	const QString color = reportCheckColor(check).name();
	// dot of an exclamation mark at (x, y)
	auto dot = [&color](const char * x, const char * y) {
		return QString("<circle cx=\"%1\" cy=\"%2\" r=\"1.05\" fill=\"%3\" stroke=\"none\"/>").arg(x, y, color);
	};
	const QString ring("<circle cx=\"12\" cy=\"12\" r=\"8.5\"/>");
	QString shapes;
	if (badge) {
		switch (check) {
			case RC_Passed:			shapes = "<path d=\"M15 18l2 2 4-4\"/>"; break;
			case RC_Failed:			shapes = "<path d=\"M16 16l4 4M20 16l-4 4\"/>"; break;
			case RC_Warning:		shapes = "<path d=\"M18 14.5v3.25\"/>" + dot("18", "20.6"); break;
			case RC_NotEvaluated:
			default:				shapes = "<path d=\"M15.5 18h5\"/>"; break;
		}
	}
	else {
		switch (check) {
			case RC_Passed:			shapes = ring + "<path d=\"M8 12.25l2.75 2.75 5.25-5.5\"/>"; break;
			case RC_Failed:			shapes = ring + "<path d=\"M9.25 9.25l5.5 5.5M14.75 9.25l-5.5 5.5\"/>"; break;
			case RC_Warning:		shapes = "<path d=\"M12 3.75L21 19.5H3z\"/><path d=\"M12 9.5v4.5\"/>"
											 + dot("12", "16.9"); break;
			case RC_NotEvaluated:
			default:				shapes = ring + "<path d=\"M8.5 12h7\"/>"; break;
		}
	}
	return QString("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"24\" height=\"24\" viewBox=\"0 0 24 24\">"
				   "<g fill=\"none\" stroke=\"%1\" stroke-width=\"1.75\" stroke-linecap=\"round\" "
				   "stroke-linejoin=\"round\">%2</g></svg>").arg(color, shapes).toUtf8();
}


/*! The icon of reportCheckIcon() as image. */
static QImage checkImage(ReportCheck check, int pixelSize, const QString & motif) {
	QImage img(std::max(1, pixelSize), std::max(1, pixelSize), QImage::Format_ARGB32_Premultiplied);
	img.fill(Qt::transparent);
	QPainter p(&img);
	bool badge = false;
	if (!motif.isEmpty()) {
		QFile f(motif);
		if (f.open(QIODevice::ReadOnly)) {
			QSvgRenderer motifRenderer(f.readAll());
			motifRenderer.render(&p);
			badge = true;
		}
	}
	QSvgRenderer markRenderer(checkMarkSvg(check, badge));
	markRenderer.render(&p);
	p.end();
	return img;
}


QPixmap reportCheckIcon(ReportCheck check, int pixelSize, const QString & motif) {
	return QPixmap::fromImage(checkImage(check, pixelSize, motif));
}


QString reportCheckIconHtml(QTextDocument * textDocument, ReportCheck check, int size, const QString & motif) {
	const QString name = QString("report-check-%1-%2-%3").arg((int)check).arg(qHash(motif)).arg(size);
	textDocument->addResource(QTextDocument::ImageResource, QUrl(name),
							  QVariant(checkImage(check, CHECK_ICON_RENDER_SCALE * size, motif)));
	return QString("<img src=\"%1\" width=\"%2\" height=\"%2\">").arg(name).arg(size);
}

} // namespace QtExt
