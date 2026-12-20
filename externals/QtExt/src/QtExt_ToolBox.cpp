#include "QtExt_ToolBox.h"

#include <QApplication>

#include "QtExt_ClickableLabel.h"
#include "QtExt_Style.h"
#include "QtExt_TooltipLabel.h"

#include <QVBoxLayout>
#include <QCheckBox>
#include <QIcon>
#include <QDebug>
#include <QPalette>
#include <QPainter>
#include <QEvent>

#include <IBK_Exception.h>


namespace QtExt {

/*! Private container class for a widget with meta data.
	\note The member variables of the tool page are currently not used.
*/
class ToolBox::Page: public QWidget {
public:
	Page(QtExt::ClickableLabel *pageName, QtExt::ClickableLabel *arrowIcon, QtExt::ClickableLabel *icon,
		 QWidget *widget, QFrame *headerframe, QFrame *frame, QWidget *parent):
		m_label(pageName),
		m_arrowIcon(arrowIcon),
		m_icon(icon),
		m_widget(widget),
		m_headerFrame(headerframe),
		m_frame(frame),
		m_parent(parent)
	{
		m_label->setActive(false);
	}

	virtual ~Page() override;

	/*! Stores pointer to label, needed to toggle font weight */
	QtExt::ClickableLabel		*m_label = nullptr;
	/*! Stores pointer to arrow icon, neded to toggle icon. */
	QtExt::ClickableLabel		*m_arrowIcon = nullptr;
	/*! Stores pointer to icon label, hidden until setPageIcon() is called. */
	QtExt::ClickableLabel		*m_icon = nullptr;
	/*! Icon shown in m_icon, kept to re-render the pixmap after a theme change. */
	QIcon						m_iconSource;
	/*! Stores pointer to tooltip label. */
	QtExt::TooltipLabel			*m_tooltipLabel = nullptr;
	/*! Stores pointer to widget, neded to toggle visibility */
	QWidget						*m_widget = nullptr;
	/*! Stores pointer to headerFrame. */
	QFrame						*m_headerFrame = nullptr;
	/*! Stores pointer to vertical frame, needed to update stylesheet. */
	QFrame						*m_frame = nullptr;
	/*! Thin vertical frame between the arrow (or optional icon) and the page
		title, used as a grouping color stripe. Hidden until setPageColor() is
		called with a valid QColor. */
	QFrame						*m_colorStripe = nullptr;
	/*! Check box in front of the page title that switches the page content on
		and off. Hidden until setPageCheckable() is called. */
	QCheckBox					*m_checkBox = nullptr;
	/*! Parent widget. */
	QWidget						*m_parent = nullptr;
};

ToolBox::Page::~Page() {}


namespace {

/*! Small stroked chevron in the muted text color, like the branch indicators of tree views and the
	chevron of the ExpandableWidget. */
QIcon chevronIcon(bool down) {
	const qreal dpr = qApp->devicePixelRatio();
	QPixmap pm(QSize(16, 16)*dpr);
	pm.setDevicePixelRatio(dpr);
	pm.fill(Qt::transparent);
	QPainter p(&pm);
	p.setRenderHint(QPainter::Antialiasing);
	QColor c = qApp->palette().color(QPalette::WindowText);
	c.setAlphaF(0.55f);
	p.setPen(QPen(c, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
	if (down) {
		const QPointF pts[3] = { QPointF(5, 6.5), QPointF(8, 9.5), QPointF(11, 6.5) };
		p.drawPolyline(pts, 3);
	}
	else {
		const QPointF pts[3] = { QPointF(6.5, 5), QPointF(9.5, 8), QPointF(6.5, 11) };
		p.drawPolyline(pts, 3);
	}
	return QIcon(pm);
}

} // namespace

ToolBox::ToolBox(QWidget *parent):
	QWidget(parent), m_layout(new QVBoxLayout(this))
{
	setLayout(m_layout);
	m_layout->setSpacing(2); // 2 pixels between header frames
	m_arrowDown = chevronIcon(true);
	m_arrowRight = chevronIcon(false);
}


ToolBox::~ToolBox() {
	for (Page *page: m_pages)
		delete page;
}


void ToolBox::addPage(const QString & headerName, QWidget * widget, QIcon * icon) {

	// Toolbox page is composed of

	// Vertical layout (m_layout) - uses standard spacings
	// - Frame (vFrame with vertical layout vLay)
	//     - Header Frame (with horizontal layout - hLay)
	//       - three ClickableLabel(arrow, icon (optional), label)
	//     - BodyFrame (with vertical layout - vlay)
	//       - horizontal line
	//       - widget
	//     - SpacerWidget (pushed the actual propertywidgets together and leaves an empty space at the bottom

	// create vertical layout that contains the header frame and body frame (with widget)
	QVBoxLayout *vLay = new QVBoxLayout; // no parent pointer here, as we add layouts manually to parent widgets
	vLay->setContentsMargins(0,0,0,0); // no margins in outermost layout
	vLay->setSpacing(0); // 2 pixels between header and body frame should be enough

	// *** Header ***

	// create header layout and add arrow, icon (if existing) and label to it
	QHBoxLayout *hLay = new QHBoxLayout;
	hLay->setContentsMargins(6,6,2,6); // minimal margins inside the header frame box

	ClickableLabel *labelArrow = new ClickableLabel((int)m_pages.size(), "", this);
	labelArrow->setHoverBold(false);
	labelArrow->setPixmap(m_arrowRight.pixmap(QSize(16, 16), devicePixelRatioF()));
	QSizePolicy pol;
	pol.setHorizontalPolicy(QSizePolicy::Fixed);
	labelArrow->setSizePolicy(pol);
	hLay->addWidget(labelArrow);

	// check box that switches the page content on and off; starts hidden, shown via setPageCheckable().
	// It carries no text - the page title right behind it says what is switched - and stays out of the tab
	// chain, so tabbing through the page content is not interrupted by its header.
	QCheckBox *checkBox = new QCheckBox(this);
	checkBox->setFocusPolicy(Qt::NoFocus);
	checkBox->setSizePolicy(pol);
	checkBox->setVisible(false);
	hLay->addWidget(checkBox, 0, Qt::AlignVCenter);

	// thin vertical color stripe used for grouping; starts hidden, shown via setPageColor().
	// Fixed in both dimensions so it never stretches the header/body frame vertically.
	QFrame *colorStripe = new QFrame(this);
	colorStripe->setObjectName(QString("ColorStripe%1").arg(m_pages.size()));
	colorStripe->setFrameShape(QFrame::NoFrame);
	colorStripe->setFixedSize(4, 16);
	colorStripe->setVisible(false);
	hLay->addWidget(colorStripe, 0, Qt::AlignVCenter);

	// optional page icon; starts hidden, shown via setPageIcon()
	ClickableLabel *labelIcon = new ClickableLabel((int)m_pages.size(), "", this);
	labelIcon->setHoverBold(false);
	labelIcon->setSizePolicy(pol);
	labelIcon->setVisible(false);
	hLay->addWidget(labelIcon, 0, Qt::AlignVCenter);

	ClickableLabel *labelPageName = new ClickableLabel((int)m_pages.size(), headerName, this);
	// hover is shown by the header background (see eventFilter()), the title does not change its width
	labelPageName->setHoverBold(false);
	// label font fixed to 10pt and bold
	QFont f = labelPageName->font();
	f.setPointSize(10);
	f.setBold(true);
	labelPageName->setFont(f);
	labelPageName->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
	hLay->addWidget(labelPageName);

	// add tooltip label directly after the page name (hidden until tooltip text is set via setPageToolTip)
	TooltipLabel *tooltipLabel = new TooltipLabel(this);
	tooltipLabel->setText("");
	tooltipLabel->setContentsMargins(0, 0, 0, 0);
	tooltipLabel->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
	tooltipLabel->setVisible(false);
	hLay->addWidget(tooltipLabel);

	hLay->addStretch();

	QFrame * headerFrame = new QFrame;
	headerFrame->setFrameShape(QFrame::Box);
	headerFrame->setObjectName("Header");
	headerFrame->setLayout(hLay);
	headerFrame->setProperty("pageIndex", (int)m_pages.size());
	headerFrame->setAttribute(Qt::WA_Hover);
	headerFrame->installEventFilter(this);

	vLay->addWidget(headerFrame);


	// *** Body frame ***

	// strip content margins from the embedded widget's own layout, the toolbox frame provides margins
	if (widget->layout() != nullptr)
		widget->layout()->setContentsMargins(9, 9, 9, 9);
	vLay->addWidget(widget);
	// NOTE: leave margin at top so that we have a little space between the content widget and the header

	// add the body frame to our vertical layout to a frame again
	QFrame *vFrame = new QFrame(this);
	vFrame->setObjectName(QString("vFrame%1").arg(m_pages.size()));
	vFrame->setFrameShape(QFrame::Box);
	vFrame->setLayout(vLay);
	m_layout->addWidget(vFrame);

	// *** Spacer ***

	// we need a space item to show, if user collapses currently visible page
	m_spacerWidget = new QWidget(this);
	m_spacerWidget->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
	m_layout->addWidget(m_spacerWidget);
	m_spacerWidget->setVisible(false);

	Page *page = new Page(labelPageName, labelArrow, labelIcon, widget, headerFrame, vFrame, this);
	page->m_tooltipLabel = tooltipLabel;
	page->m_colorStripe = colorStripe;
	page->m_checkBox = checkBox;
	unsigned int pageIndex = (unsigned int)m_pages.size();
	m_pages.push_back(page);

	// add connections
	connect(labelArrow, &ClickableLabel::clicked, this, &ToolBox::onLabelClicked);
	connect(labelPageName, &ClickableLabel::clicked, this, &ToolBox::onLabelClicked);
	connect(labelIcon, &ClickableLabel::clicked, this, &ToolBox::onLabelClicked);
	// the check box has no id of its own, unlike the ClickableLabels, so the page index is captured here
	connect(checkBox, &QCheckBox::toggled, this, [this, pageIndex](bool checked) {
		m_pages[pageIndex]->m_widget->setEnabled(checked);
		emit pageCheckedChanged(pageIndex, checked);
	});

	if (icon != nullptr)
		setPageIcon(pageIndex, *icon);

	// update style sheets
	updatePageBackgroundColorFromStyle();

	if (m_enableOpenMultiplePages) {
		// setCurrentIndex() toggles a page in this mode, so the new page stays open and gets the matching arrow
		labelArrow->setPixmap(m_arrowDown.pixmap(QSize(16, 16), devicePixelRatioF()));
		labelPageName->setActive(true);
		if (m_currentIndex == (unsigned int)-1)
			m_currentIndex = 0;
		updateStretchFactors();
	}
	else {
		// set first page as active
		setCurrentIndex(0);
	}
}


QWidget * ToolBox::widget(unsigned int index) const {
	Q_ASSERT(index < m_pages.size());
	return m_pages[index]->m_widget;
}


void ToolBox::setCurrentIndex(unsigned int index) {
	Q_ASSERT(index < m_pages.size());
	m_currentIndex = index;
	// Note: We first collapse everything and AFTER that expand the target widget.
	// Otherwise we might have two widgets visible for a short moment, which could destroy the layout as there is not enough space.
	if (m_enableOpenMultiplePages) {
		if (m_pages[m_currentIndex]->m_widget->isVisibleTo(this)){
			m_pages[m_currentIndex]->m_widget->setVisible(false);
			m_pages[m_currentIndex]->m_label->setActive(false);
		} else {
			m_pages[m_currentIndex]->m_widget->setVisible(true);
			m_pages[m_currentIndex]->m_label->setActive(true);
		}
	}
	else {
		for (Page *page: m_pages) {
			page->m_widget->setVisible(false);
			page->m_label->setActive(false);
		}

		m_pages[m_currentIndex]->m_widget->setVisible(true);
		m_pages[m_currentIndex]->m_label->setActive(true);
	}

	m_spacerWidget->setVisible(false);
	updatePageBackgroundColorFromStyle(); // also sets the arrows
	updateStretchFactors();
	emit indexChanged(m_currentIndex);
}


void ToolBox::onLabelClicked() {
	unsigned int index = qobject_cast<ClickableLabel*>(sender())->id();
	if (index == m_currentIndex) {
		bool isVisible = m_pages[m_currentIndex]->m_widget->isVisible(); // true if currently visible and being turned off
		m_pages[m_currentIndex]->m_widget->setVisible(!isVisible);

		m_spacerWidget->setVisible(isVisible);
		updatePageBackgroundColorFromStyle(); // arrow, divider below the header only while open
		updateStretchFactors();
		// Re-expanding may reveal a stale page: widgets guard their updateUi() with isVisible()
		// and skip refreshes while collapsed. Emit indexChanged so owners refresh the page.
		if (!isVisible)
			emit indexChanged(m_currentIndex);
	}
	else {
		setCurrentIndex(index);
	}
}


unsigned int ToolBox::currentIndex(){
	return m_currentIndex;
}


void ToolBox::updatePageBackgroundColorFromStyle() {
	const QColor windowColor = qApp->palette().color(QPalette::Window);
	const QColor textColor = qApp->palette().color(QPalette::WindowText);
	const bool dark = windowColor.lightnessF() < 0.5;
	// bright theme: only halfway to white, the cards must not glare; dark theme: clearly lighter than the window
	const int OFFSET = dark ? 14 : 5;
	// clamp: without it a bright window color overflows 255, QColor becomes invalid
	// and color.name() falls back to black
	const QColor frameBackground(qMin(255, windowColor.red()   + OFFSET),
								 qMin(255, windowColor.green() + OFFSET),
								 qMin(255, windowColor.blue()  + OFFSET));
	// bright theme: the white cards get a fine outline to stand out from the window
	const QString border = dark ? QString("0px solid transparent")
								: QString("1px solid %1").arg(Style::mixColors(windowColor, textColor, 0.12).name());
	const QColor hoverColor = Style::mixColors(frameBackground, textColor, dark ? 0.06 : 0.04);
	const QColor dividerColor = Style::mixColors(frameBackground, textColor, 0.12);
	// chevrons follow the theme colors
	m_arrowDown = chevronIcon(true);
	m_arrowRight = chevronIcon(false);
	for (unsigned int i = 0; i < m_pages.size(); ++i) {
		Page * page = m_pages[i];
		const bool open = page->m_widget->isVisibleTo(this);
		page->m_frame->setStyleSheet(QString("QFrame#%1 {border-radius: 4px; background-color: %2; border: %3}")
									 .arg(page->m_frame->objectName(), frameBackground.name(), border));
		// open page: divider below the header, the header keeps its rounded top corners only
		const QColor headerColor = (int)i == m_hoveredPage ? hoverColor : frameBackground;
		const QString divider = open ? QString("1px solid %1").arg(dividerColor.name()) : QString("0px");
		page->m_headerFrame->setStyleSheet(QString("QFrame#Header {background-color: %1; border: 0px; border-bottom: %2; "
												   "border-radius: 4px; border-bottom-left-radius: %3px; "
												   "border-bottom-right-radius: %3px}")
										   .arg(headerColor.name(), divider).arg(open ? 0 : 4));
		page->m_arrowIcon->setPixmap((open ? m_arrowDown : m_arrowRight).pixmap(QSize(16, 16), devicePixelRatioF()));
		// theme icons resolve against the current icon theme, so render them again
		if (!page->m_iconSource.isNull())
			page->m_icon->setPixmap(page->m_iconSource.pixmap(QSize(20, 20), devicePixelRatioF()));
	}
}


bool ToolBox::eventFilter(QObject * watched, QEvent * event) {
	if (event->type() == QEvent::Enter || event->type() == QEvent::Leave) {
		const QVariant index = watched->property("pageIndex");
		if (index.isValid()) {
			const int hovered = event->type() == QEvent::Enter ? index.toInt() : -1;
			if (hovered != m_hoveredPage) {
				m_hoveredPage = hovered;
				updatePageBackgroundColorFromStyle();
			}
		}
	}
	return QWidget::eventFilter(watched, event);
}

void ToolBox::setPageVisibility(int idx, bool isVisible) {
	Q_ASSERT(idx < (int)m_pages.size());
	m_pages[idx]->m_frame->setVisible(isVisible);
}



void ToolBox::setPageToolTip(unsigned int index, const QString &toolTip) {
	Q_ASSERT(index < m_pages.size());
	if (m_pages[index]->m_tooltipLabel != nullptr) {
		// make visible first so showEvent fires and initializes decoration
		m_pages[index]->m_tooltipLabel->setVisible(!toolTip.isEmpty());
		m_pages[index]->m_tooltipLabel->setTooltipText(toolTip);
	}
}


void ToolBox::setPageColor(unsigned int index, const QColor & color) {
	Q_ASSERT(index < m_pages.size());
	QFrame * stripe = m_pages[index]->m_colorStripe;
	if (stripe == nullptr)
		return;
	if (!color.isValid()) {
		stripe->setVisible(false);
		stripe->setStyleSheet(QString());
		return;
	}
	stripe->setStyleSheet(QString("QFrame#%1 { background-color: %2; border-radius: 2px; }")
						  .arg(stripe->objectName(), color.name()));
	stripe->setVisible(true);
}


void ToolBox::setPageIcon(unsigned int index, const QIcon & icon) {
	Q_ASSERT(index < m_pages.size());
	Page * page = m_pages[index];
	page->m_iconSource = icon;
	if (icon.isNull()) {
		page->m_icon->clear();
		page->m_icon->setVisible(false);
		return;
	}
	page->m_icon->setPixmap(icon.pixmap(QSize(20, 20), devicePixelRatioF()));
	page->m_icon->setVisible(true);
}


void ToolBox::setPageCheckable(unsigned int index, bool checkable, const QString & toolTip) {
	Q_ASSERT(index < m_pages.size());
	QCheckBox * checkBox = m_pages[index]->m_checkBox;
	if (checkBox == nullptr)
		return;
	checkBox->setToolTip(toolTip);
	checkBox->setVisible(checkable);
	// a page that has no switch must never stay disabled by one
	m_pages[index]->m_widget->setEnabled(checkable ? checkBox->isChecked() : true);
}


void ToolBox::setPageChecked(unsigned int index, bool checked) {
	Q_ASSERT(index < m_pages.size());
	QCheckBox * checkBox = m_pages[index]->m_checkBox;
	if (checkBox == nullptr)
		return;
	// the toggled signal does the rest, including the enabled state of the page content
	checkBox->setChecked(checked);
}


void ToolBox::setPageCheckEnabled(unsigned int index, bool enabled) {
	Q_ASSERT(index < m_pages.size());
	QCheckBox * checkBox = m_pages[index]->m_checkBox;
	if (checkBox != nullptr)
		checkBox->setEnabled(enabled);
}


bool ToolBox::isPageChecked(unsigned int index) const {
	Q_ASSERT(index < m_pages.size());
	QCheckBox * checkBox = m_pages[index]->m_checkBox;
	return checkBox != nullptr && checkBox->isChecked();
}


// NOTE: unlike onLabelClicked() below this neither updates m_currentIndex nor emits indexChanged().
// Expanding a page this way therefore leaves it stale: widgets guard their updateUi() with isVisible() and
// skip refreshes while collapsed, and nothing tells them they are visible now. Collapsing is safe, which is
// all the only caller (SVNetworkReportDialog) does.
void ToolBox::setPageExpanded(unsigned int index, bool expanded) {
	Q_ASSERT(index < m_pages.size());
	Page * page = m_pages[index];
	page->m_widget->setVisible(expanded);
	page->m_arrowIcon->setPixmap((expanded ? m_arrowDown : m_arrowRight).pixmap(QSize(16, 16), devicePixelRatioF()));
	page->m_label->setActive(expanded);

	// without the spacer the collapsed headers would be spread over the full height, see addPage()
	bool anyExpanded = false;
	for (const Page * p: m_pages)
		anyExpanded = anyExpanded || p->m_widget->isVisibleTo(this);
	m_spacerWidget->setVisible(!anyExpanded);

	updatePageBackgroundColorFromStyle();
	updateStretchFactors();
}


void ToolBox::updateStretchFactors() {
	for (unsigned int i = 0; i < m_pages.size(); ++i)
		m_layout->setStretchFactor(m_pages[i]->m_frame, m_pages[i]->m_widget->isVisible() ? 1 : 0);
}


} // namespace QtExt
