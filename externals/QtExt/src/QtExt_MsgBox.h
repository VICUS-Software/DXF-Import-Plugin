#ifndef QtExt_MsgBoxH
#define QtExt_MsgBoxH

#include <QDialog>
#include <QDialogButtonBox>
#include <QIcon>
#include <QList>
#include <QMessageBox>
#include <QPalette>

#include "QtExt_global.h"

class QPushButton;
class QTextEdit;

namespace QtExt {

namespace Ui {
	class MsgBox;
}

/*! A resizable message box with phantom-style detailed text area.
	Unlike QMessageBox, this dialog is freely resizable and renders the
	detailed text in a collapsible area using QtExt::ExpandableWidget.

	Supports two modes:
	- Standard button mode (QDialogButtonBox::StandardButtons) via the original ctor
	  and the critical()/warning()/information() static helpers.
	- Custom button mode — caller-added buttons via addButton(), with an optional
	  recommended button highlighted via QPalette::Highlight/HighlightedText.

	The detailed text area starts expanded: in most messages the details hold the actual cause
	(error stack, list of affected objects), the main text only summarizes. Pass DS_Collapsed when
	the main text is self-explanatory and the details are only a reference list.
*/
class QtExt_EXPORT MsgBox : public QDialog {
	Q_OBJECT
public:

	/*! Initial state of the detailed text area. */
	enum DetailsState {
		DS_Expanded,	///< Details visible when the dialog opens (default).
		DS_Collapsed	///< Details hidden until the user expands them.
	};

	/*! Convenience function that creates and shows a critical message box with detailed text.
		Returns QDialogButtonBox::StandardButton of the clicked button.
	*/
	static int critical(QWidget *parent, const QString &title, const QString &text,
						QString detailedText = "",
						QDialogButtonBox::StandardButtons buttons = QDialogButtonBox::Ok,
						DetailsState detailsState = DS_Expanded);

	/*! Convenience function that creates and shows a warning message box with detailed text. */
	static int warning(QWidget *parent, const QString &title, const QString &text,
					   QString detailedText = "",
					   QDialogButtonBox::StandardButtons buttons = QDialogButtonBox::Ok,
					   DetailsState detailsState = DS_Expanded);

	/*! Convenience function that creates and shows an information message box with detailed text. */
	static int information(QWidget *parent, const QString &title, const QString &text,
						   const QString detailedText = "",
						   QDialogButtonBox::StandardButtons buttons = QDialogButtonBox::Ok,
						   DetailsState detailsState = DS_Expanded);

	/*! Question dialog with custom Yes/No labels (no detailed text).
		Drop-in replacement for the former QtExt::QuestionBoxIndividual::askYesNo. */
	static bool askYesNo(QWidget *parent, const QString &title, const QString &text,
						 const QString &yesText, const QString &noText,
						 bool yesIsDefault = true);

	/*! Question dialog with custom Yes/No labels and detailed text. */
	static bool askYesNo(QWidget *parent, const QString &title, const QString &text,
						 const QString &detailedText,
						 const QString &yesText, const QString &noText,
						 bool yesIsDefault = true);

	/*! Standard-button ctor. */
	explicit MsgBox(QMessageBox::Icon iconType, const QString &title, const QString &text,
					QString detailedText = "",
					QDialogButtonBox::StandardButtons buttons = QDialogButtonBox::Ok,
					QWidget *parent = nullptr,
					DetailsState detailsState = DS_Expanded);

	/*! Custom-button ctor — no standard buttons attached. Buttons are added via addButton(). */
	explicit MsgBox(QMessageBox::Icon iconType, const QString &title, const QString &text,
					const QString &detailedText, QWidget *parent,
					DetailsState detailsState = DS_Expanded);

	~MsgBox() override;

	/*! Adds a push button with the given label to the button box.
		\param separated If true, the button is placed at the left edge, apart from the other buttons.
		Returns the 0-based index of the added button (matches insertion order). */
	int addButton(const QString &text, const QIcon &icon = QIcon(), bool separated = false);

	/*! Highlights the button at `index` using QPalette::Highlight / HighlightedText
		(theme-aware accent colour), its icon is drawn in the text colour. Pass -1 to clear. */
	void setRecommendedButton(int index);

	/*! Sets the default (Enter) button by index. -1 = none. */
	void setDefaultButton(int index);

	/*! Returns the 0-based index of the clicked custom button,
		or -1 if the dialog was closed/Escaped (or no custom buttons were added). */
	int clickedButton() const { return m_clickedIndex; }

private slots:
	void onButtonClicked(QAbstractButton *button);

private:
	/*! Shared UI setup used by both constructors. */
	void setupUi(QMessageBox::Icon iconType, const QString &title, const QString &text,
				 const QString &detailedText, DetailsState detailsState);

	Ui::MsgBox				*m_ui = nullptr;
	QTextEdit				*m_detailEdit = nullptr;
	int						 m_result = 0;               // StandardButton int (standard-button mode)
	QList<QPushButton*>		 m_customButtons;            // tracks addButton() order
	QList<QPalette>			 m_customButtonOrigPalettes; // original palette per custom button
	int						 m_recommendedIndex = -1;
	QIcon					 m_recommendedIcon;          // original icon of the recommended button
	int						 m_clickedIndex = -1;
};

} // namespace QtExt

#endif // QtExt_MsgBoxH
