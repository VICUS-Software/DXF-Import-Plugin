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

#ifndef QtExt_TooltipPopupH
#define QtExt_TooltipPopupH

#include <algorithm>
#include <cmath>

#include <QApplication>
#include <QFrame>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QRegularExpression>
#include <QTextDocument>
#include <QVBoxLayout>
#include <QWidget>

#include "QtExt_global.h"

namespace QtExt {

/*! Custom tooltip popup: opaque raised card with a soft drop shadow and palette-aware colors.
	Rich text of the form "<b>Title</b><br><br>Body<br><br><i>Note</i>" is split into a bold title,
	the body and a muted note below a hairline; any other text is shown as body only.
*/
class QtExt_EXPORT TooltipPopup : public QWidget {
public:
	explicit TooltipPopup(QWidget * parent = nullptr) :
		QWidget(parent, Qt::ToolTip | Qt::FramelessWindowHint)
	{
		setAttribute(Qt::WA_TranslucentBackground);
		setAttribute(Qt::WA_ShowWithoutActivating);

		m_title = createLabel();
		QFont f = m_title->font();
		f.setBold(true);
		m_title->setFont(f);
		m_body = createLabel();
		m_separator = new QFrame(this);
		m_separator->setFixedHeight(1);
		m_note = createLabel();

		QVBoxLayout *lay = new QVBoxLayout(this);
		// Content margins = padding inside card + shadow margin outside
		lay->setContentsMargins(SHADOW_MARGIN + 12, SHADOW_MARGIN + 10,
								SHADOW_MARGIN + 12, SHADOW_MARGIN + 10);
		lay->setSpacing(6);
		lay->addWidget(m_title);
		lay->addWidget(m_body);
		lay->addWidget(m_separator);
		lay->addWidget(m_note);
	}

	void setContent(const QString & html) {
		QString body = html.trimmed();
		QString title;
		QString note;
		static const QRegularExpression TITLE_RX("^<b>(.*?)</b>(?:\\s*<br\\s*/?>)+",
			QRegularExpression::DotMatchesEverythingOption | QRegularExpression::CaseInsensitiveOption);
		static const QRegularExpression NOTE_RX("(?:<br\\s*/?>\\s*)+<i>((?:(?!<i>).)*)</i>$",
			QRegularExpression::DotMatchesEverythingOption | QRegularExpression::CaseInsensitiveOption);
		QRegularExpressionMatch m = TITLE_RX.match(body);
		if (m.hasMatch()) {
			title = m.captured(1);
			body = body.mid(m.capturedLength());
		}
		m = NOTE_RX.match(body);
		if (m.hasMatch()) {
			note = m.captured(1);
			body = body.left(m.capturedStart());
		}
		m_title->setText(title);
		m_title->setVisible(!title.isEmpty());
		m_body->setText(body);
		m_body->setVisible(!body.isEmpty());
		m_note->setText(note);
		m_note->setVisible(!note.isEmpty());
		m_separator->setVisible(!note.isEmpty() && (!body.isEmpty() || !title.isEmpty()));

		// QLabel's word-wrap heuristic wraps far below the maximum width, so fix the text column
		// width to the widest unwrapped text, limited to MAX_TEXT_WIDTH.
		int w = 0;
		for (QLabel * l : {m_title, m_body, m_note}) {
			if (l->text().isEmpty())
				continue;
			QTextDocument doc;
			doc.setDocumentMargin(0);
			doc.setDefaultFont(l->font());
			doc.setHtml(l->text());
			w = std::max(w, int(std::ceil(doc.idealWidth())));
		}
		w = std::min(w, MAX_TEXT_WIDTH);
		for (QLabel * l : {m_title, m_body, m_note})
			l->setFixedWidth(w);
	}

	/*! Width of the transparent shadow margin around the card in pixels. */
	static int shadowMargin() { return SHADOW_MARGIN; }

	/*! Card background color for the given palette (also used for the QToolTip palette). */
	static QColor backgroundColor(const QPalette & pal) {
		const QColor window = pal.color(QPalette::Window);
		if (window.lightness() < 128)
			return window.lighter(118);
		return pal.color(QPalette::Base);
	}

	void updateStyle() {
		QPalette pal = QApplication::palette();
		const QColor window = pal.color(QPalette::Window);
		const QColor fg = pal.color(QPalette::WindowText);
		m_dark = window.lightness() < 128;
		m_bgColor = backgroundColor(pal);
		if (m_dark)
			m_borderColor = window.lighter(170);
		else
			m_borderColor = window.darker(115);
		const QColor sepColor = m_dark ? window.lighter(150) : window.darker(106);
		// note text: 35 % of the way from text to background color
		const QColor noteColor = QColor::fromRgbF(
			fg.redF() + 0.35*(m_bgColor.redF() - fg.redF()),
			fg.greenF() + 0.35*(m_bgColor.greenF() - fg.greenF()),
			fg.blueF() + 0.35*(m_bgColor.blueF() - fg.blueF()));

		const QString labelStyle("QLabel { color: %1; background: transparent; }");
		m_title->setStyleSheet(labelStyle.arg(fg.name()));
		m_body->setStyleSheet(labelStyle.arg(fg.name()));
		m_note->setStyleSheet(labelStyle.arg(noteColor.name()));
		m_separator->setStyleSheet(QString("QFrame { background: %1; border: none; }").arg(sepColor.name()));
		update();
	}

protected:
	void paintEvent(QPaintEvent *) override {
		QPainter p(this);
		p.setRenderHint(QPainter::Antialiasing);

		// Card rect (inset by shadow margin)
		QRectF card = rect().adjusted(SHADOW_MARGIN, SHADOW_MARGIN,
									  -SHADOW_MARGIN, -SHADOW_MARGIN);

		// Soft shadow, shifted slightly downward: translucent rounded rects fading outward
		p.setPen(Qt::NoPen);
		const int maxAlpha = m_dark ? 22 : 10;
		for (int i = SHADOW_MARGIN; i > 0; --i) {
			const double f = 1.0 - double(i - 1)/SHADOW_MARGIN;
			p.setBrush(QColor(0, 0, 0, int(maxAlpha*f*f)));
			QRectF shadowRect = card.adjusted(-i, -i + 2, i, i + 2);
			p.drawRoundedRect(shadowRect, CORNER_RADIUS + i, CORNER_RADIUS + i);
		}

		QPainterPath path;
		path.addRoundedRect(card.adjusted(0.5, 0.5, -0.5, -0.5), CORNER_RADIUS, CORNER_RADIUS);
		p.setBrush(m_bgColor);
		p.setPen(QPen(m_borderColor, 1.0));
		p.drawPath(path);
	}

private:
	QLabel * createLabel() {
		QLabel *l = new QLabel(this);
		l->setTextFormat(Qt::RichText);
		l->setWordWrap(true);
		return l;
	}

	/*! Shadow margin around the content area in pixels. */
	static constexpr int	SHADOW_MARGIN = 8;
	/*! Corner radius of the popup background, same as push buttons (PhantomStyle). */
	static constexpr int	CORNER_RADIUS = 4;
	/*! Maximum width of the text column in pixels. */
	static constexpr int	MAX_TEXT_WIDTH = 340;

	QLabel					*m_title = nullptr;
	QLabel					*m_body = nullptr;
	QFrame					*m_separator = nullptr;
	QLabel					*m_note = nullptr;
	QColor					m_bgColor;
	QColor					m_borderColor;
	bool					m_dark = false;
};

} // namespace QtExt

#endif // QtExt_TooltipPopupH
