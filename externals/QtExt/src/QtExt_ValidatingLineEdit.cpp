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

#include "QtExt_ValidatingLineEdit.h"

#include <limits>

#include <QFont>
#include <QPalette>
#include <QEvent>
#include <QPainter>
#include <QPainterPath>

#include "QtExt_Style.h"
#include "QtExt_Locale.h"

namespace QtExt {

namespace {

/*! Error message that pops up below an invalid ValidatingLineEdit: a callout in the error tint with a small
	tip pointing at the field. It is a child of the top-level window, so it floats above the layout without
	moving other widgets. If there is no room below the field, it is placed above.
*/
class ErrorPopup : public QWidget {
public:
	explicit ErrorPopup(QWidget * field) :
		QWidget(field->window()),
		m_field(field)
	{
		setAttribute(Qt::WA_TransparentForMouseEvents);
		hide();
	}

	/*! Sets the message, places the popup at the field and shows it. */
	void showMessage(const QString & text) {
		m_text = text;
		reposition();
		show();
		raise();
		update();
	}

	void reposition() {
		const QFontMetrics metrics(font());
		const int maxWidth = qMax(m_field->width(), MIN_WIDTH);
		const QRect textRect = metrics.boundingRect(QRect(0, 0, maxWidth - 2*H_PADDING, 1000), Qt::TextWordWrap, m_text);
		const int w = qMin(maxWidth, textRect.width() + 2*H_PADDING + 2);
		const int h = textRect.height() + 2*V_PADDING + TIP_SIZE;
		QPoint pos = m_field->mapTo(parentWidget(), QPoint(0, m_field->height() + GAP));
		m_above = pos.y() + h > parentWidget()->height();
		if (m_above)
			pos = m_field->mapTo(parentWidget(), QPoint(0, -GAP - h));
		setGeometry(pos.x(), pos.y(), w, h);
	}

protected:
	void paintEvent(QPaintEvent *) override {
		QPainter painter(this);
		painter.setRenderHint(QPainter::Antialiasing);
		const QRectF body = m_above ? QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5 - TIP_SIZE)
									: QRectF(rect()).adjusted(0.5, 0.5 + TIP_SIZE, -0.5, -0.5);
		QPainterPath path;
		path.addRoundedRect(body, RADIUS, RADIUS);
		// tip pointing at the field
		QPainterPath tip;
		const qreal tipBase = m_above ? body.bottom() - 1 : body.top() + 1;
		const qreal tipPoint = m_above ? rect().bottom() + 0.5 : 0.5;
		tip.moveTo(TIP_X - TIP_SIZE, tipBase);
		tip.lineTo(TIP_X, tipPoint);
		tip.lineTo(TIP_X + TIP_SIZE, tipBase);
		tip.closeSubpath();
		painter.setPen(QPen(QColor(Style::ErrorEditFieldBorder), 1));
		painter.setBrush(QColor(Style::ErrorEditFieldBackground));
		painter.drawPath(path.united(tip));
		painter.setPen(palette().color(QPalette::WindowText));
		painter.drawText(body.adjusted(H_PADDING, V_PADDING, -H_PADDING, -V_PADDING),
						 Qt::TextWordWrap | Qt::AlignLeft | Qt::AlignVCenter, m_text);
	}

private:
	static constexpr int MIN_WIDTH = 220;
	static constexpr int H_PADDING = 8;
	static constexpr int V_PADDING = 5;
	static constexpr int TIP_SIZE = 6;
	static constexpr int TIP_X = 16;
	static constexpr int GAP = 2;
	static constexpr qreal RADIUS = 5.0;

	QWidget		*m_field;
	QString		m_text;
	/*! True if the popup is placed above the field (no room below). */
	bool		m_above = false;
};

} // namespace


ValidatingLineEdit::ValidatingLineEdit(QWidget * parent) :
	QLineEdit(parent),
	m_delayedUpdateTimer(new QTimer(this)),
	m_delayedUpdateEnabled(false),
	m_delayedUpdateInterval(250)
{
	// customize appearance
	QPalette palEdit;
	palEdit.setColor(QPalette::Base, Style::EditFieldBackground);
	setPalette(palEdit);
	setAlignment(Qt::AlignRight | Qt::AlignVCenter);
	m_delayedUpdateTimer->setSingleShot(true);
	connect(this, SIGNAL(textChanged(const QString&)), this, SLOT(onTextChanged(const QString&)));
	connect(this, SIGNAL(textEdited(const QString&)), this, SLOT(onTextEdited(const QString&)));
	connect(this, SIGNAL(editingFinished()), this, SLOT(onEditingFinished()));
	connect(m_delayedUpdateTimer, SIGNAL(timeout()), this, SLOT(onDelayedUpdateTimeout()));
}


ValidatingLineEdit::~ValidatingLineEdit() {
	delete m_errorPopup;
}


bool ValidatingLineEdit::isValid() const {
	if (m_allowEmpty && text().trimmed().isEmpty())
		return true;
	double val;
	if (!isValidNumber(val))
		return false;

	return isValidImpl(val);
}


void ValidatingLineEdit::setValidator(ValidatorBase* validator) {
	ValidatingInputBase::setValidator(validator);
}

bool ValidatingLineEdit::isValidNumber(double & val) const {
	bool ok;
	QString textTemp = text();
	if (m_acceptOnlyInteger) {
		val = QLocale().toInt(textTemp, &ok);
	}
	else {
		// first try current locale
		val = QtExt::Locale().toDoubleWithFallback(textTemp, &ok);
	}
	return ok;
}

void ValidatingLineEdit::setEnabled(bool enabled) {
	QLineEdit::setEnabled(enabled);
	onTextChanged(text());
	update();
}


void ValidatingLineEdit::setReadOnly(bool readOnly) {
	QLineEdit::setReadOnly(readOnly);
	onTextChanged(text());
}


void ValidatingLineEdit::setHighlighted(bool highlighted) {
	m_highlighted = highlighted;
	onTextChanged(text());
}


void ValidatingLineEdit::setEmptyAllowed(bool allowEmpty, const QString & placeholderText) {
	m_allowEmpty = allowEmpty;
	setPlaceholderText(placeholderText);
	onTextChanged(text()); // this will update the value and state of the line edit
}


void ValidatingLineEdit::setDelayedUpdateEnabled(bool enabled) {
	m_delayedUpdateEnabled = enabled;
	if (!m_delayedUpdateEnabled)
		m_delayedUpdateTimer->stop();
}


void ValidatingLineEdit::setDelayedUpdateInterval(int ms) {
	m_delayedUpdateInterval = ms;
	if (m_delayedUpdateInterval < 0)
		m_delayedUpdateInterval = 0;
}


void ValidatingLineEdit::setFromParameter(const IBK::Parameter & p, const IBK::Unit & u) {
	if (p.empty())
		setText("");
	else {
		if (p.IO_unit.base_id() != u.base_id())
			throw IBK::Exception(
					IBK::FormatString("Mismatching units, cannot relate unit if parameter '%1' to requested target unit '%2'.")
					.arg(p.IO_unit.name()).arg(u.name()), "[ValidatingLineEdit::setFromParameter]");
		double val = p.get_value(u);
		setValue( val );
	}
}


void ValidatingLineEdit::setFromParameterOrClear(const IBK::Parameter & p, const IBK::Unit & u) {
	if (p.empty() || (p.IO_unit.base_id() != u.base_id()))
		setText("");
	else {
		double val = p.get_value(u);
		setValue( val );
	}
}


void ValidatingLineEdit::setFromParameterOrDefault(const IBK::Parameter & p, const IBK::Parameter & defaultPara) {
	// default parameter also defines the target unit
	IBK::Unit targetUnit = defaultPara.IO_unit;
	if (p.empty()) {
		setValue( defaultPara.get_value() );
	}
	else {
		Q_ASSERT(p.IO_unit.base_id() == targetUnit.base_id()); // if p is given, we expect a matching unit
		double val = p.get_value(targetUnit);
		setValue( val );
	}
}

void ValidatingLineEdit::setValue(double value) {
	QString textTemp;
	if (m_formatter.get() != nullptr) {
		textTemp = m_formatter->formatted(value);
	}
	else if(m_format != 'a' ) {
		textTemp = QtExt::Locale().toString(value, m_format, m_precision);
	}
	else {
		textTemp = QtExt::Locale().toString(value, 'g', 15);
	}

	// this will update the appearance/state of the line edit, also trigger
	// onTextChanged() which will use the validator to detect correctness
	// of value and color the line appropriately
	setText(textTemp);

	// Note: when line edit is read-only or disabled, validator is not called and value
	// is not set -> do that manually since setting a value in
	// a read-only line edit can only be done by code and thus is expected
	// to be valid
	if (isReadOnly() || !isEnabled())
		m_value = value;
}

void ValidatingLineEdit::setText(const QString& str) {
	blockSignals(true);
	QLineEdit::setText(str.trimmed());
	blockSignals(false);
	onTextChanged(text()); // this will update the value and state of the line edit
}


void ValidatingLineEdit::onEditingFinished() {
	// use a guard flag to prevent emitting editingFinishedSuccessfully multiple times e.g. when pressed enter
	if (m_editingFinishedEmitted)
		return;
	m_editingFinishedEmitted = true;

	// a delayed update still pending is due now, editing is over
	if (m_delayedUpdateEnabled && m_delayedUpdateTimer->isActive()) {
		m_delayedUpdateTimer->stop();
		if (isValid())
			emit delayedEditingFinishedSuccessfully();
	}

	if (isValid())
		emit editingFinishedSuccessfully();

	// Reset guard flag after a short delay, so it's ready for next editing session
	QTimer::singleShot(100, this, [this]() { m_editingFinishedEmitted = false; });
}


void ValidatingLineEdit::onTextChanged ( const QString& ) {
	QPalette pal = palette();
	QPalette basePal;
	pal.setColor(QPalette::Base, basePal.color(QPalette::Base));
	pal.setColor(QPalette::Text, basePal.color(QPalette::Text));
	setPalette(pal);
	// the highlight of an important result is only shown while read-only
	const bool highlight = m_highlighted && isReadOnly() && isEnabled();
	// only the bold weight set here is taken back, a font set by the caller stays
	if (highlight != m_highlightFontApplied) {
		QFont f = font();
		f.setBold(highlight);
		setFont(f);
		m_highlightFontApplied = highlight;
	}

	if (!isEnabled() || isReadOnly()) {
		m_errorText.clear();
		updateErrorPopup();
	}
	if (!isEnabled()) {
		setToolTip("");
		setPalette(QPalette()); // reset default palette so that text becomes disabled
		return;
	}
	if (isReadOnly()) {
		// the read-only background itself comes from the widget style (same as for any QLineEdit),
		// only the highlight of an important result is set here
		if (highlight) {
			QPalette palEdit = palette();
			palEdit.setColor(QPalette::Base, Style::HighlightedEditFieldBackground);
			palEdit.setColor(QPalette::Text, Style::HighlightedEditFieldText);
			setPalette(palEdit);
		}
		setToolTip("");
		return;
	}

	// Note: isValid() will update m_value when it value in text is ok
	if (!isValid()) {
		QPalette palEdit = palette();
		palEdit.setColor(QPalette::Base, Style::ErrorEditFieldBackground);
		setPalette(palEdit);

		if( m_validator.get() != nullptr && !m_validator->toolTip().isEmpty()) {
			setToolTip(m_validator->toolTip());
		}
		else {
			setToolTip(m_toolTip);
		}
		// the popup states what is wrong first (no number / valid range), then the description
		m_errorText = errorReason();
		if (!toolTip().isEmpty())
			m_errorText += (m_errorText.isEmpty() ? QString() : QString("\n")) + toolTip();
	}
	else {
		setToolTip("");
		m_errorText.clear();
	}
	updateErrorPopup();
}


void ValidatingLineEdit::onTextEdited(const QString &) {
	if (!m_delayedUpdateEnabled)
		return;
	m_delayedUpdateTimer->start(m_delayedUpdateInterval);
}


void ValidatingLineEdit::onDelayedUpdateTimeout() {
	if (m_delayedUpdateEnabled && isValid())
		emit delayedEditingFinishedSuccessfully();
}


bool ValidatingLineEdit::event(QEvent *event) {
	// the base class updates its text layout on font, palette and style changes
	const bool res = QLineEdit::event(event);
	switch (event->type()) {
		case QEvent::EnabledChange:
			onTextChanged(QString());
		break;
		case QEvent::FocusIn:
		case QEvent::FocusOut:
		case QEvent::Enter:
		case QEvent::Leave:
		case QEvent::Hide:
		case QEvent::Resize:
			updateErrorPopup();
		break;
		default: ;
	}
	return res;
}


QString ValidatingLineEdit::errorReason() const {
	double val;
	if (!isValidNumber(val))
		return m_acceptOnlyInteger ? tr("Please enter a whole number.") : tr("Please enter a number.");
	// a custom validator describes its rules in its tool tip
	if (m_validator.get() != nullptr)
		return QString();
	const bool hasMin = m_minVal > -std::numeric_limits<double>::max();
	const bool hasMax = m_maxVal < std::numeric_limits<double>::max();
	if (!hasMin && !hasMax)
		return QString();
	QLocale loc;
	const QString value = tr("value");
	QString range;
	if (hasMin && hasMax)
		range = QString("%1 %2 %3 %4 %5").arg(loc.toString(m_minVal, 'g', 10), m_minValueAllowed ? QString("≤") : QString("<"),
											  value, m_maxValueAllowed ? QString("≤") : QString("<"), loc.toString(m_maxVal, 'g', 10));
	else if (hasMin)
		range = QString("%1 %2 %3").arg(value, m_minValueAllowed ? QString("≥") : QString(">"), loc.toString(m_minVal, 'g', 10));
	else
		range = QString("%1 %2 %3").arg(value, m_maxValueAllowed ? QString("≤") : QString("<"), loc.toString(m_maxVal, 'g', 10));
	return tr("Valid range: %1").arg(range);
}


void ValidatingLineEdit::updateErrorPopup() {
	const bool show = !m_errorText.isEmpty() && isVisible() && isEnabled() && !isReadOnly() &&
					  (hasFocus() || underMouse());
	if (!show) {
		if (m_errorPopup != nullptr)
			m_errorPopup->hide();
		return;
	}
	// the popup belongs to the top-level window, recreate it if the field moved to another window
	if (m_errorPopup != nullptr && m_errorPopup->parentWidget() != window()) {
		delete m_errorPopup;
		m_errorPopup = nullptr;
	}
	if (m_errorPopup == nullptr)
		m_errorPopup = new ErrorPopup(this);
	static_cast<ErrorPopup*>(m_errorPopup.data())->showMessage(m_errorText);
}


} // namespace QtExt
