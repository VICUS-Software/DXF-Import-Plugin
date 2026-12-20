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

#include "QtExt_ReportTitlePage.h"

#include <QCoreApplication>
#include <QDate>
#include <QLocale>
#include <QTextDocument>

#include "QtExt_Report.h"
#include "QtExt_ReportFrameBase.h"
#include "QtExt_ReportFrameItemCover.h"

namespace QtExt {

void buildTitlePage(ReportFrameBase & frame, Report & report, QPaintDevice * paintDevice, double width,
					const TitlePageContent & content, TextFrame & /*title*/, TextFrame & /*subtitle*/)
{
	// The footer is reserved on every page but not drawn on the first one
	// (ReportSettingsBase::m_skipFooterOnFirstPage), so the cover owns its strip as well - without it the
	// cover would stop a footer height above the page.
	const double coverHeight = report.mainFrameHeight() + report.footerHeight();

	// the date of issue closes every cover
	TitlePageContent cover(content);
	// the short format of the locale, but with the full year - a two-digit year looks like a typo on a cover
	QString dateFormat = QLocale().dateFormat(QLocale::ShortFormat);
	if (!dateFormat.contains("yyyy"))
		dateFormat.replace("yy", "yyyy");
	cover.addFact(QCoreApplication::translate("QtExt::ReportTitlePage", "Date"),
				  QLocale().toString(QDate::currentDate(), dateFormat));

	// One item for the printed and the exported report: it paints the cover and describes the same cover for
	// an export, see ReportFrameItemCover::appendSemanticBlocks().
	QFont font = report.textDocument() != nullptr ? report.textDocument()->defaultFont() : QFont();
	frame.addItem(new ReportFrameItemCover(paintDevice, cover, width, coverHeight, report.m_scale,
										   report.m_pageMargins, font));
}

} // namespace QtExt
