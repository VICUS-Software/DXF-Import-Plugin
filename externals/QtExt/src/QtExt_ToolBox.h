#ifndef QtExt_ToolBoxH
#define QtExt_ToolBoxH

#include <QWidget>
#include <QIcon>
#include <QColor>

#include "QtExt_global.h"

class QVBoxLayout;
class QFrame;
class QSpacerItem;
class QCheckBox;

namespace QtExt {

/*! The ToolBox class implements a widget similar to QToolBox with some more flexibility and custom style.
	Basically, this class holds multiple pages that can be expanded/collapsed. The idea of this class is that only ONE page is expanded at a time.
	Each page contains a header with collapsed/expanded arrow icon. An additional icon can be added to the header as well.
	Header label and icons are all QtExt::ClickableLabels, so they have no click animation but still emit a clicked(id) signal
	that also tells their given id.
*/
class QtExt_EXPORT ToolBox : public QWidget {
	Q_OBJECT

public:
	explicit ToolBox(QWidget *parent = nullptr);
	~ToolBox() override;

	/*! Adds a page with given header name, widget and custom icon. */
	void addPage(const QString & headerName, QWidget * widget, QIcon * icon = nullptr);

	/*! Returns widget according to given index. */
	QWidget * widget(unsigned int index) const;

	/*! Set index from outside */
	void setCurrentIndex(unsigned int index);

	/*! Returns index of currently expanded page */
	unsigned int currentIndex();

	/*! Updates the background color and page icons from style. */
	void updatePageBackgroundColorFromStyle();

	/*! Sets the page visibilty defined by idx. */
	void setPageVisibility(int idx, bool isVisible);

	/*! Sets the tooltip for the page header at given index. */
	void setPageToolTip(unsigned int index, const QString &toolTip);

	/*! Sets a small vertical color stripe between the arrow icon and the page
		title, used to visually group related pages. Pass an invalid QColor to
		hide the stripe for this page. */
	void setPageColor(unsigned int index, const QColor & color);

	/*! Shows an icon between the color stripe and the page title. Pass a null QIcon to hide it.
		Theme icons are re-rendered in updatePageBackgroundColorFromStyle(), so they follow a theme switch. */
	void setPageIcon(unsigned int index, const QIcon & icon);

	/*! Shows a check box in the header of the given page, in front of its title.
		The check box switches the page content on and off: an unchecked page is disabled as a whole, while
		its header stays live and the page can still be expanded. Every state change emits
		pageCheckedChanged().
		\param toolTip Tooltip of the check box, it carries no text of its own.
	*/
	void setPageCheckable(unsigned int index, bool checkable, const QString & toolTip = QString());

	/*! Checks or unchecks the header check box of the given page and enables/disables its content
		accordingly; does nothing for a page without a check box. */
	void setPageChecked(unsigned int index, bool checked);

	/*! Enables or disables the header check box of the given page, e.g. for a page that cannot be switched on
		in the current state; the check state itself is left alone. */
	void setPageCheckEnabled(unsigned int index, bool enabled);

	/*! Returns the state of the header check box, false for a page without one. */
	bool isPageChecked(unsigned int index) const;

	/*! Expands or collapses the given page, regardless of the state it is in.
		setCurrentIndex() toggles a page in multi page mode, which cannot establish a defined state; this sets
		one. A tool box whose pages are all collapsed shows its spacer, as it does after the last page has been
		collapsed by hand.
	*/
	void setPageExpanded(unsigned int index, bool expanded);

private slots:
	/*! Changes arrow icons and visibility of given page, connected to ClickableLabels */
	void onLabelClicked();

signals:
	void indexChanged(unsigned int currentIndex);

	/*! Emitted whenever a header check box changes its state, also when it is changed by setPageChecked(). */
	void pageCheckedChanged(unsigned int index, bool checked);

public:
	/*! Mode. If true, allows multiple pages to be open */
	bool									m_enableOpenMultiplePages = false;

private:
	class Page;

	/*! The index of the currently active (visible) page. We dont use the isVisible() function for that,
		since the widget might not actually be visible but still be the active page.
	*/
	unsigned int							m_currentIndex = (unsigned int)-1;
	/*! Stores pointer to all pages. */
	std::vector<Page*>						m_pages;
	/*! Stores pointer to layouts. */
	QVBoxLayout								*m_layout = nullptr;
	/*! Collapsed arrow icon */
	QIcon									m_arrowRight;
	/*! Expanded arrow icon */
	QIcon									m_arrowDown;
	/*! Spacer Item. */
	QWidget									*m_spacerWidget = nullptr;

	/*! Index of the page whose header is under the mouse, -1 if none. */
	int										m_hoveredPage = -1;

	/*! Updates stretch factors so that visible pages get stretch=1 and collapsed pages get stretch=0. */
	void updateStretchFactors();

protected:
	/*! Tracks the mouse over the page headers for the hover highlight. */
	bool eventFilter(QObject * watched, QEvent * event) override;
};

} // namespace QtExt

#endif // QtExt_ToolBoxH
