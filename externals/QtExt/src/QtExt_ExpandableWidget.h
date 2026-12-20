#ifndef QtExt_ExpandableWidgetH
#define QtExt_ExpandableWidgetH

#include <QWidget>
#include <QFrame>
#include <QAbstractButton>
#include <QToolButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPropertyAnimation>
#include <QSpacerItem>

#include "QtExt_global.h"

namespace QtExt {

class QtExt_EXPORT ExpandableWidget : public QWidget
{
	Q_OBJECT
	Q_PROPERTY(QString title READ title WRITE setTitle)
	Q_PROPERTY(bool expanded READ isExpanded WRITE setExpanded)

public:
	/*! Constructor: sets an optional title and parent */
	explicit ExpandableWidget(QWidget *parent = nullptr);

	/*! Sets the widget to be shown/hidden in the content area */
	void setContentWidget(QWidget *widget);

	/*! Returns the current title text. */
	QString title() const;

	/*! Public method to change the title text. */
	void setTitle(const QString &title);

	/*! Sets the font of the title only, e.g. bold for a section heading. The content keeps its font. */
	void setTitleFont(const QFont &font);

	/*! Adds a widget right-aligned to the header row (e.g. an action button belonging to the section).
		It stays visible when the content is collapsed. The widget must not be part of another layout. */
	void addHeaderWidget(QWidget *widget);

	/*! Sets the animation duration in milliseconds (default 250). */
	void setAnimationDuration(int ms);

	/*! Returns true if the content area is currently expanded. */
	bool isExpanded() const;

	/*! Sets the initial expanded state (for use from Qt Designer). */
	void setExpanded(bool expanded);

protected:
	void showEvent(QShowEvent *event) override;
	/*! Draws a frame around header and content and a divider below the title while expanded. */
	void paintEvent(QPaintEvent *event) override;
	bool eventFilter(QObject *watched, QEvent *event) override;

signals:
	/*! Emitted when the content area has finished expanding. */
	void expanded();
	/*! Emitted when the content area has finished collapsing. */
	void collapsed();

private slots:
	/*! Slot to handle the button click and toggle the content's visibility */
	void onToggled(bool checked);

private:
	/*! Size policy and bottom margin for the collapsed/expanded state. */
	void updateCollapsedSize();

	/*! Initializes the internal layout, adopting any designer-placed children as content.
		Called lazily on first use of setTitle()/setContentWidget()/showEvent(). */
	void initLayout();

	QHBoxLayout				*m_headerLayout = nullptr;
	QVBoxLayout				*m_mainLayout = nullptr;
	/*! Header with chevron and title (ExpandableHeader, see cpp). */
	QAbstractButton			*m_toggleButton = nullptr;
	// QLabel					*m_titleLabel = nullptr;
	QFrame					*m_contentArea = nullptr;
	QSpacerItem				*m_bottomSpacer = nullptr;
	/*! Size policy for the expanded state (collapsed: vertically Maximum, see updateCollapsedSize()). */
	QSizePolicy			m_expandedSizePolicy;
	QPropertyAnimation		*m_animation = nullptr;

	/*! Title text (stored before initLayout for Designer use). */
	QString					m_title;

	/*! Animation duration in [ms]. */
	int						m_animationDuration = 250;

	/*! A flag to keep track of the expanded/collapsed state. */
	bool					m_isExpanded = false;

	/*! True once initLayout() has been called. */
	bool					m_initialized = false;
};

} // namespace QtExt

#endif // QtExt_ExpandableWidgetH
