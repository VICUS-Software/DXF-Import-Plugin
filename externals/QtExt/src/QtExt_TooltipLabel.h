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

#ifndef QtExt_TooltipLabelH
#define QtExt_TooltipLabelH

#include <QIcon>
#include <QLabel>
#include <QString>

#include "QtExt_global.h"
#include "QtExt_TooltipPopupController.h"

namespace QtExt {

/*! A QLabel that displays text followed by a small question-mark icon.
	When the user hovers over the label, a styled rich-text tooltip popup
	is shown below the label.  Useful for providing contextual help next
	to form labels.

	Call setIconResource() once at startup (and on theme change) to select
	the light or dark icon variant.

	Usage:
	\code
	// On startup / theme change:
	QtExt::TooltipLabel::setIconResource("qrc:/gfx/tooltiplabel_question_light.png");

	// Per label:
	auto *label = new QtExt::TooltipLabel(this);
	label->setText(tr("Relative tolerance:"));
	label->setTooltipText(tr("<b>Relative tolerance</b><br>Controls the accuracy ..."));
	\endcode
*/
class QtExt_EXPORT TooltipLabel : public QLabel {
	Q_OBJECT
	Q_PROPERTY(QString tooltipText READ tooltipText WRITE setTooltipText)
public:
	explicit TooltipLabel(QWidget * parent = nullptr);
	explicit TooltipLabel(const QString & text, QWidget * parent = nullptr);

	/*! Sets the icon resource path used by all TooltipLabel instances.
		Call this on startup and whenever the theme changes.
		Example: "qrc:/gfx/tooltiplabel_question_light.png"
	*/
	static void setIconResource(const QString & resourcePath);
	/*! Sets the icon resource path shown while the mouse is over the label (empty: normal icon). */
	static void setHoverIconResource(const QString & resourcePath);

	/*! Sets the displayed label text (decorates with icon if tooltip is set). */
	void setText(const QString & text);

	/*! Returns the tooltip (rich) text. */
	const QString & tooltipText() const { return m_tooltipCtrl.content(); }
	/*! Sets the rich-text tooltip shown on hover over the question icon.
		Supports rich text (HTML). The icon is only visible when tooltip text is set.
	*/
	void setTooltipText(const QString & text);

	/*! Sets an optional icon shown in front of the text, sized by the font height (null icon: none). A theme icon
		follows the light/dark theme.
	*/
	void setIcon(const QIcon & icon);

	/*! Size hint including the help icon from the first call on, although the icon is only added to the text
		when the label is first shown. */
	QSize sizeHint() const override;

protected:
	/*! Deferred initialization on first show. */
	void showEvent(QShowEvent * event) override;
	/*! Intercepts tooltip events to show custom popup. */
	bool event(QEvent * event) override;
	/*! Paints the optional icon in front of the text. */
	void paintEvent(QPaintEvent * event) override;
	/*! Adjusts the space of the optional icon to the font. */
	void changeEvent(QEvent * event) override;

private:
	/*! Rebuilds the rich-text content from plain text and tooltip state. */
	void updateDecoration();

	/*! Edge length of the optional icon in front of the text. */
	int leadingIconExtent() const;

	/*! Reserves the space of the optional icon with the left contents margin. */
	void updateLeadingIconSpace();

	/*! Returns the icon resource path for the current hover state. */
	const QString & currentIconResource() const;

	/*! Adds the icon in the device pixel size of the widget as image resource to the document of the label.
		Returns false if the label has no document (then the rich text engine loads the icon itself).
	*/
	bool provideIcon();

	/*! Returns the decorated rich text with the image \a icon (resource path or document image name) appended. */
	QString decoratedText(const QString & text, const QString & icon) const;

	/*! Re-define setToolTip() as private function, so that we trip all uses of ToolTipLabel with a plain
		old tool-tip.
	*/
	using QWidget::setToolTip;

	/*! Optional icon in front of the text. */
	QIcon						m_icon;
	/*! Stores the plain text for re-decoration. */
	QString						m_plainText;
	/*! True once the widget has been shown and fully initialized. */
	bool						m_initialized = false;
	/*! True while the mouse is over the label. */
	bool						m_hovered = false;

	/*! Owns the hover tooltip popup and its show timer. */
	TooltipPopupController		m_tooltipCtrl;

	/*! Global icon resource path shared by all instances. */
	static QString				m_iconResource;
	/*! Global hover icon resource path shared by all instances. */
	static QString				m_hoverIconResource;
};

} // namespace QtExt

#endif // QtExt_TooltipLabelH
