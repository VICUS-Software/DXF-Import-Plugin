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

#ifndef QtExt_TooltipRadioButtonH
#define QtExt_TooltipRadioButtonH

#include <QRadioButton>
#include <QPixmap>
#include <QString>

#include "QtExt_global.h"
#include "QtExt_TooltipPopupController.h"

namespace QtExt {

/*! A QRadioButton that displays a small info icon after the text.
	When the user hovers over the radio button, a styled rich-text tooltip popup
	is shown below it.  Useful for providing contextual help next
	to mutually exclusive options.

	Call setIconResource() once at startup (and on theme change) to select
	the light or dark icon variant.

	Usage:
	\code
	// On startup / theme change:
	QtExt::TooltipRadioButton::setIconResource("qrc:/gfx/tooltiplabel_info_light.png");

	// Per radio button:
	auto *rb = new QtExt::TooltipRadioButton(this);
	rb->setText(tr("Use always T-Pieces"));
	rb->setTooltipText(tr("<b>Use always T-Pieces</b><br>Inserts a T-piece at ..."));
	\endcode
*/
class QtExt_EXPORT TooltipRadioButton : public QRadioButton {
	Q_OBJECT
	Q_PROPERTY(QString tooltipText READ tooltipText WRITE setTooltipText)
public:
	explicit TooltipRadioButton(QWidget * parent = nullptr);
	explicit TooltipRadioButton(const QString & text, QWidget * parent = nullptr);

	/*! Sets the icon resource path used by all TooltipRadioButton instances.
		Call this on startup and whenever the theme changes.
		Example: "qrc:/gfx/tooltiplabel_info_light.png"
	*/
	static void setIconResource(const QString & resourcePath);
	/*! Sets the icon resource path shown while the mouse is over the widget (empty: normal icon). */
	static void setHoverIconResource(const QString & resourcePath);

	/*! Sets the displayed radio button text. */
	void setText(const QString & text);

	/*! Returns the tooltip (rich) text. */
	const QString & tooltipText() const { return m_tooltipCtrl.content(); }
	/*! Sets the rich-text tooltip shown on hover over the info icon.
		Supports rich text (HTML). The icon is only visible when tooltip text is set.
	*/
	void setTooltipText(const QString & text);

	QSize sizeHint() const override;
	QSize minimumSizeHint() const override;

protected:
	/*! Deferred initialization on first show. */
	void showEvent(QShowEvent * event) override;
	/*! Draws radio button normally, then paints info icon after text. */
	void paintEvent(QPaintEvent * event) override;
	/*! Intercepts tooltip events to show custom popup. */
	bool event(QEvent * event) override;

private:
	/*! Returns the extra width needed for the icon area (spacing + icon), or 0. */
	int iconAreaWidth() const;

	/*! (Re)loads the cached icon pixmap at current DPR for crisp painting. */
	void refreshIconPixmap();

	/*! Stores the plain text for re-use. */
	QString						m_plainText;
	/*! True once the widget has been shown and fully initialized. */
	bool						m_initialized = false;
	/*! Cached scaled pixmap of the info icon (with DPR applied). */
	QPixmap						m_iconPixmap;
	/*! Cached pixmap of the icon shown while hovered (with DPR applied). */
	QPixmap						m_hoverIconPixmap;

	/*! Owns the hover tooltip popup and its show timer. */
	TooltipPopupController		m_tooltipCtrl;

	/*! Global icon resource path shared by all instances. */
	static QString				m_iconResource;
	/*! Global hover icon resource path shared by all instances. */
	static QString				m_hoverIconResource;
};

} // namespace QtExt

#endif // QtExt_TooltipRadioButtonH
