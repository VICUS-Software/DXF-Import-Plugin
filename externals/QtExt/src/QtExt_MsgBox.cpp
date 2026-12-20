#include "QtExt_MsgBox.h"
#include "ui_QtExt_MsgBox.h"

#include <QApplication>
#include <QIcon>
#include <QPushButton>
#include <QStyle>
#include <QTextEdit>

#include "QtExt_Style.h"

namespace QtExt {

MsgBox::MsgBox(QMessageBox::Icon iconType, const QString &title, const QString &text,
			   QString detailedText,
			   QDialogButtonBox::StandardButtons buttons,
			   QWidget *parent,
			   DetailsState detailsState)
	: QDialog(parent)
	, m_ui(new Ui::MsgBox)
{
	setupUi(iconType, title, text, detailedText, detailsState);
	m_ui->buttonBox->setStandardButtons(buttons);
}


MsgBox::MsgBox(QMessageBox::Icon iconType, const QString &title, const QString &text,
			   const QString &detailedText, QWidget *parent,
			   DetailsState detailsState)
	: QDialog(parent)
	, m_ui(new Ui::MsgBox)
{
	setupUi(iconType, title, text, detailedText, detailsState);
	// Custom-button mode: strip any standard buttons placed by the UI file,
	// caller will add buttons via addButton().
	m_ui->buttonBox->setStandardButtons(QDialogButtonBox::NoButton);
}


MsgBox::~MsgBox() {
	delete m_ui;
}


void MsgBox::setupUi(QMessageBox::Icon iconType, const QString &title, const QString &text,
					 const QString &detailedText, DetailsState detailsState)
{
	m_ui->setupUi(this);
	setWindowTitle(title);

	// --- Icon (prefer themed SVG icons, fall back to style standard pixmap) ---
	QIcon icon;
	QStyle::StandardPixmap sp;
	switch (iconType) {
		case QMessageBox::Critical:
			icon = QIcon::fromTheme("dialog-error");
			sp = QStyle::SP_MessageBoxCritical;
		break;
		case QMessageBox::Warning:
			icon = QIcon::fromTheme("dialog-warning");
			sp = QStyle::SP_MessageBoxWarning;
		break;
		case QMessageBox::Question:
			icon = QIcon::fromTheme("dialog-question");
			sp = QStyle::SP_MessageBoxQuestion;
		break;
		case QMessageBox::Information:
			icon = QIcon::fromTheme("dialog-information");
			sp = QStyle::SP_MessageBoxInformation;
		break;
		default:
			icon = QIcon::fromTheme("dialog-information");
			sp = QStyle::SP_MessageBoxInformation;
		break;
	}
	if (icon.isNull())
		icon = QApplication::style()->standardIcon(sp);
	m_ui->labelIcon->setPixmap(icon.pixmap(48, 48));

	// --- Message text ---
	m_ui->labelText->setText(text);

	// --- Detail area via ExpandableWidget ---
	// Hide the expandable details widget entirely when no detailed text is provided
	if (detailedText.isEmpty()) {
		m_ui->widgetDetails->hide();
	}
	else {
		// set before setTitle(), which builds the widget: the initial state then needs no animation
		m_ui->widgetDetails->setExpanded(detailsState == DS_Expanded);
		m_ui->widgetDetails->setTitle(tr("Details"));

		m_detailEdit = new QTextEdit(this);
		m_detailEdit->setReadOnly(true);
		m_detailEdit->setPlainText(detailedText);
		m_detailEdit->setFrameShape(QFrame::NoFrame);
		m_detailEdit->setStyleSheet("QTextEdit { background: transparent; }");
		m_detailEdit->setMinimumHeight(250);

		// Monospace font
#ifdef Q_OS_MACX
		QString monoFamily = "Monaco";
		int monoSize = 12;
#elif defined(Q_OS_UNIX)
		QString monoFamily = "monospace";
		int monoSize = 9;
#else
		QString monoFamily = "Courier New";
		int monoSize = 9;
#endif
		QFont monoFont(monoFamily, monoSize);
		m_detailEdit->setFont(monoFont);

		m_ui->widgetDetails->setContentWidget(m_detailEdit);
	}

	connect(m_ui->buttonBox, &QDialogButtonBox::clicked, this, &MsgBox::onButtonClicked);

	// initial size fits the message (and the details, when they start expanded)
	adjustSize();

	// grow/shrink the dialog when the details are toggled, keeping the width the user may have chosen
	connect(m_ui->widgetDetails, &ExpandableWidget::expanded, this, [this]() {
		adjustSize();
	});
	connect(m_ui->widgetDetails, &ExpandableWidget::collapsed, this, [this]() {
		layout()->activate();
		resize(width(), sizeHint().height());
	});
}


int MsgBox::critical(QWidget *parent, const QString &title, const QString &text,
					 QString detailedText,
					 QDialogButtonBox::StandardButtons buttons,
					 DetailsState detailsState)
{
	MsgBox dlg(QMessageBox::Critical, title, text, detailedText, buttons, parent, detailsState);
	dlg.exec();
	return dlg.m_result;
}


int MsgBox::warning(QWidget *parent, const QString &title, const QString &text,
					QString detailedText,
					QDialogButtonBox::StandardButtons buttons,
					DetailsState detailsState)
{
	MsgBox dlg(QMessageBox::Warning, title, text, detailedText, buttons, parent, detailsState);
	dlg.exec();
	return dlg.m_result;
}


int MsgBox::information(QWidget *parent, const QString &title, const QString &text,
						const QString detailedText,
						QDialogButtonBox::StandardButtons buttons,
						DetailsState detailsState)
{
	MsgBox dlg(QMessageBox::Information, title, text, detailedText, buttons, parent, detailsState);
	dlg.exec();
	return dlg.m_result;
}


bool MsgBox::askYesNo(QWidget *parent, const QString &title, const QString &text,
					  const QString &yesText, const QString &noText, bool yesIsDefault)
{
	return askYesNo(parent, title, text, QString(), yesText, noText, yesIsDefault);
}


bool MsgBox::askYesNo(QWidget *parent, const QString &title, const QString &text,
					  const QString &detailedText,
					  const QString &yesText, const QString &noText, bool yesIsDefault)
{
	MsgBox dlg(QMessageBox::Question, title, text, detailedText, parent);
	int idxYes = dlg.addButton(yesText);
	int idxNo  = dlg.addButton(noText);
	dlg.setDefaultButton(yesIsDefault ? idxYes : idxNo);
	dlg.exec();
	return dlg.clickedButton() == idxYes;
}


int MsgBox::addButton(const QString &text, const QIcon &icon, bool separated) {
	// all platforms place buttons with ResetRole at the left edge and keep the order of those with ActionRole
	QPushButton *btn = m_ui->buttonBox->addButton(text, separated ? QDialogButtonBox::ResetRole
																  : QDialogButtonBox::ActionRole);
	btn->setIcon(icon);
	int index = m_customButtons.size();
	m_customButtons.append(btn);
	// Newly added buttons may need a wider dialog.
	adjustSize();
	return index;
}


void MsgBox::setRecommendedButton(int index) {
	// Restore any previously highlighted button
	if (m_recommendedIndex >= 0 && m_recommendedIndex < m_customButtons.size()) {
		m_customButtons[m_recommendedIndex]->setPalette(QPalette());
		m_customButtons[m_recommendedIndex]->setIcon(m_recommendedIcon);
	}
	m_recommendedIndex = index;
	if (index < 0 || index >= m_customButtons.size())
		return;
	// Style paints the (rounded) button background from QPalette::Button,
	// so no autoFillBackground — that would flood the full rect and square the corners.
	QPushButton *btn = m_customButtons[index];
	QPalette pal = btn->palette();
	const QColor textColor = pal.color(QPalette::HighlightedText);
	pal.setColor(QPalette::Button,     pal.color(QPalette::Highlight));
	pal.setColor(QPalette::ButtonText, textColor);
	btn->setPalette(pal);
	m_recommendedIcon = btn->icon();
	if (!m_recommendedIcon.isNull())
		btn->setIcon(Style::solidIcon(m_recommendedIcon, btn->iconSize(), textColor, devicePixelRatioF()));
}


void MsgBox::setDefaultButton(int index) {
	for (int i = 0; i < m_customButtons.size(); ++i)
		m_customButtons[i]->setDefault(i == index);
	// Enter triggers the focused button, otherwise this would be the first one
	if (index >= 0 && index < m_customButtons.size())
		m_customButtons[index]->setFocus();
}


void MsgBox::onButtonClicked(QAbstractButton *button) {
	int idx = m_customButtons.indexOf(qobject_cast<QPushButton*>(button));
	if (idx >= 0) {
		m_clickedIndex = idx;
		accept();
		return;
	}
	m_result = (int)m_ui->buttonBox->standardButton(button);
	accept();
}

} // namespace QtExt
