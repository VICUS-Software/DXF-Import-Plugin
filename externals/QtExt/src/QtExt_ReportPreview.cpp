#include "QtExt_ReportPreview.h"
#include "ui_QtExt_ReportPreview.h"

#include <QPrinter>
#include <QPrintPreviewWidget>
#include <QPrintDialog>
#include <QPageSetupDialog>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDatabase>
#include <QDebug>
#include <QMessageBox>
#include <QRegularExpression>
#include <QMetaMethod>

#include <IBK_messages.h>
#include <IBK_Exception.h>
#include <IBK_Path.h>

#include "QtExt_Report.h"
#include "QtExt_AsciiDocReportWriter.h"
#include "QtExt_HtmlReportWriter.h"
#include "QtExt_OdtReportWriter.h"
#include "QtExt_ReportDocumentWriter.h"
#include "QtExt_ReportSettingsBase.h"
#include "QtExt_Style.h"

namespace QtExt {

namespace {

QString extensionFromFilter(const QString & selectedFilter) {
	static const QRegularExpression extensionRegExp("\\*\\.([A-Za-z0-9]+)");
	QRegularExpressionMatch match = extensionRegExp.match(selectedFilter);
	if(match.hasMatch())
		return match.captured(1);
	return QString();
}

}


ReportPreview::ReportPreview(QtExt::Report* report, QtExt::ReportData* data, QWidget *parent) :
	QDialog(parent,
#ifdef Q_OS_LINUX
			Qt::Window),
#else
			Qt::WindowMinMaxButtonsHint |
			Qt::WindowCloseButtonHint |
			Qt::WindowSystemMenuHint),
#endif
	ui(new Ui::ReportPreview),
	m_printer(nullptr),
	m_report(report),
	m_data(data),
	m_reportSettings(report->m_reportSettings),
	m_updateNecessary(false)
{
	ui->setupUi(this);


	Style::resizeToScreen(this, 0.8, 0.8);

	try {
		// This is the printer used for the preview widget and the printer.
		m_printer = new QPrinter(QPrinter::HighResolution);
		if(m_printer == nullptr) {
		}
		Q_ASSERT(m_printer != nullptr);

		// set default margins
		m_printer->setPageMargins(QMarginsF(20, 20, 20, 20), QPageLayout::Millimeter);
	}
	catch(std::exception&) {
	}


	// create print preview widget
	m_previewWidget = new QPrintPreviewWidget(m_printer, this);
	m_previewWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

	// Note: the dummy widget is replaced by the previewWidget in showEvent()
	ui->mainLayout->insertWidget(0, m_previewWidget);
	delete ui->widgetPreview;


//	connect(m_report, SIGNAL(progress(int)), this , SLOT(progress(int)));
	connect(this, &ReportPreview::visibilityChanged, this, &ReportPreview::onVisibilityChanged);

	// populate combo box
	ui->comboBoxZoomOptions->addItem(tr("Fit Page in View"));
	ui->comboBoxZoomOptions->addItem(tr("Fit to Page Width"));
	ui->comboBoxZoomOptions->addItem(tr("Custom Zoom"));
	ui->comboBoxZoomOptions->setCurrentIndex(1);


	// add all checkbox with their corresponding frame ids to the mapping
	m_activatedFrames[ui->checkBoxHeader] = QtExt::ReportSettingsBase::ReportHeader;
	m_activatedFrames[ui->checkBoxFooter] = QtExt::ReportSettingsBase::ReportFooter;

	// connect all checkboxes to the toggled slot
	for (auto it = m_activatedFrames.constBegin();
		it != m_activatedFrames.constEnd(); ++it)
	{
		connect(it.key(), SIGNAL(stateChanged(int)), this, SLOT(checkBoxStateChanged(int)));
	}


	// calculate the width of the dialog part
	updateToolBoxWidth();

	ui->checkBoxFooter->setVisible(false);
	ui->checkBoxFooter->setChecked(true);
	ui->checkBoxHeader->setVisible(false);
	ui->checkBoxHeader->setChecked(true);


	ui->fontComboBoxFont->blockSignals(true);
	QFont df = m_reportSettings->m_defaultFont;
	ui->fontComboBoxFont->setFont(df);
	setFontSizes(df);
	ui->fontComboBoxFont->blockSignals(false);


	m_previewWidget->blockSignals(true);
	m_previewWidget->setZoomMode(QPrintPreviewWidget::FitInView);
	m_previewWidget->blockSignals(false);

	registerDocumentWriter(new AsciiDocReportWriter);
	registerDocumentWriter(new HtmlReportWriter);
	registerDocumentWriter(new OdtReportWriter);

	// connect the printing signal
	connect( m_previewWidget, SIGNAL(paintRequested(QPrinter*)), this, SLOT(printReport(QPrinter*)));

}

ReportPreview::~ReportPreview() {

	delete ui;
	delete m_printer;
}

void ReportPreview::set(const QString& registrationMessage, const QString& applicationName, const QString& projectName, const QString& title) {

	m_registrationMessage = registrationMessage;
	m_applicationName = applicationName;
	m_projectName = projectName;
	if (!title.isEmpty())
		setWindowTitle(title);
}

void ReportPreview::registerCheckBox(QCheckBox* checkBox, int frameType) {
	m_activatedFrames[checkBox] = frameType;
	QMetaObject::Connection connected = connect(checkBox, SIGNAL(stateChanged(int)), this, SLOT(checkBoxStateChanged(int)), Qt::UniqueConnection);
	Q_ASSERT(connected);
}

void ReportPreview::setFontSizes(QFont font) {
//	ui->comboBoxFontSize->blockSignals(true);
	QFontDatabase database;
	QList<int> fontSizes = database.pointSizes(font.family());
	ui->comboBoxFontSize->clear();
	int currentSize = font.pointSize();
	int currentIndex = -1;
	for(QList<int>::Iterator it=fontSizes.begin(); it != fontSizes.end(); ++it) {
		int size = *it;
		ui->comboBoxFontSize->addItem(QString("%1").arg(size), size);
		if(currentIndex == -1 && size >= currentSize) {
			if(currentSize == size)
				currentIndex = it - fontSizes.begin();
			else {
				it = fontSizes.insert(it, currentSize);
				currentIndex = it - fontSizes.begin() + 1;
			}
		}
	}
	ui->comboBoxFontSize->setCurrentIndex(currentIndex);
//	ui->comboBoxFontSize->blockSignals(false);
}

void ReportPreview::updatePreview() {
//	Logger::instance() << "ReportPreview::updatePreview start";

	// call of updatePreview invokes a emit of paintRequested signal
	// signal paintRequested is connected to printReport function
	m_previewWidget->updatePreview();
}

void ReportPreview::on_pushButtonPrint_clicked() {
	// start the printing on a printer
	QPrintDialog printDialog(m_printer, this);
	if (printDialog.exec() == QDialog::Accepted) {
		printReport(m_printer);
	}
}


void ReportPreview::printReport(QPrinter * printer) {
	FUNCID(ReportPreview::printReport);

	if( !m_updateNecessary)
		return;

	try {
		m_updateNecessary = false;

		m_report->setHeaderFooterData(m_registrationMessage, m_projectName, m_applicationName, m_logo);
		m_report->set(m_data);

		m_report->print(printer, m_reportSettings->m_defaultFont);
		emit progress(0);
		m_updateNecessary = true;
	}
	catch(std::exception& e) {
		IBK::IBK_Message( IBK::FormatString("Error while printing report.\n%1!")
						  .arg(e.what()),
						  IBK::MSG_ERROR, FUNC_ID, IBK::VL_STANDARD);
	}
}

void ReportPreview::onVisibilityChanged(int frameType, bool visible) {
	if (visible) {
		m_reportSettings->m_frames.insert(frameType);
	}
	else {
		m_reportSettings->m_frames.erase(frameType);
	}
	if( m_updateNecessary)
		updatePreview();
}

void ReportPreview::onReportSettingsChanged() {
	if( m_updateNecessary)
		updatePreview();
}

void ReportPreview::addPage(const QString& name, ReportPreviewPageWidget* widget) {
	ui->toolBox->addItem(widget, name);
	connect(widget, &ReportPreviewPageWidget::visibilityChanged, this, &ReportPreview::onVisibilityChanged);
	connect(widget, &ReportPreviewPageWidget::reportSettingsChanged, this, &ReportPreview::onReportSettingsChanged);
	widget->setSettings(m_reportSettings);
	updateToolBoxWidth();
}

void ReportPreview::updateToolBoxWidth() {
	int targetWidth = ui->toolBox->minimumSizeHint().width();
	for (auto it = m_activatedFrames.constBegin(); it != m_activatedFrames.constEnd(); ++it) {
		QCheckBox* box = it.key();
		if (box != nullptr)
			targetWidth = std::max(targetWidth, box->sizeHint().width());
	}
	for (int i = 0; i < ui->toolBox->count(); ++i) {
		QWidget * pageWidget = ui->toolBox->widget(i);
		if (pageWidget != nullptr)
			targetWidth = std::max(targetWidth, pageWidget->minimumSizeHint().width());
	}
	// Keep a little margin to avoid clipped labels on style/font differences.
	targetWidth += 18;
	// Guard against oversized page hints from nested widgets/spacers.
	const int maxReasonableWidth = std::max(360, width() / 3);
	targetWidth = std::min(targetWidth, maxReasonableWidth);
	ui->toolBox->setMinimumWidth(targetWidth);
}

void ReportPreview::registerDocumentWriter(ReportDocumentWriter * writer) {
	Q_ASSERT(writer != nullptr);
	m_documentWriters.emplace_back(writer);
}

const ReportDocumentWriter * ReportPreview::semanticDocumentWriter(const QString & selectedFilter,
																   const QString & filePath) const {
	for(const auto & writer : m_documentWriters) {
		if(writer->fileFilter() == selectedFilter)
			return writer.get();
	}

	const QString filterExtension = extensionFromFilter(selectedFilter);
	if(!filterExtension.isEmpty()) {
		for(const auto & writer : m_documentWriters) {
			for(const QString & extension : writer->fileExtensions()) {
				if(filterExtension.compare(extension, Qt::CaseInsensitive) == 0)
					return writer.get();
			}
		}
	}

	const QString suffix = QFileInfo(filePath).suffix();
	for(const auto & writer : m_documentWriters) {
		for(const QString & extension : writer->fileExtensions()) {
			if(suffix.compare(extension, Qt::CaseInsensitive) == 0)
				return writer.get();
		}
	}
	return nullptr;
}

QString ReportPreview::adjustedExportFilePath(const QString & filePath, const QString & selectedFilter,
											  const ReportDocumentWriter & writer) const {
	if(!QFileInfo(filePath).suffix().isEmpty())
		return filePath;

	QString extension = extensionFromFilter(selectedFilter);
	if(extension.isEmpty())
		extension = writer.fileExtensions().front();

	return filePath + "." + extension;
}

void ReportPreview::showEvent(QShowEvent *) {

	m_updateNecessary = false;

	// loop over all checkboxes in the map and set the respective state
	for (auto it = m_activatedFrames.constBegin();
		it != m_activatedFrames.constEnd(); ++it)
	{
		it.key()->setChecked(m_reportSettings->hasFrameId(it.value()) );
	}

	ui->checkBoxPageNumbers->setChecked( m_reportSettings->m_showPageNumbers );
	updateToolBoxWidth();

	m_updateNecessary = true;
	updatePreview();
}

void ReportPreview::checkBoxStateChanged(int state) {
	QCheckBox * cb = dynamic_cast<QCheckBox*>(QObject::sender());
	auto it = m_activatedFrames.find(cb);
	if (it == m_activatedFrames.end())
		return;

	cb->setCheckState(static_cast<Qt::CheckState>(state));
	if (state == Qt::Checked) {
		m_reportSettings->m_frames.insert(it.value());
	}
	else {
		m_reportSettings->m_frames.erase(it.value());
	}
	if( m_updateNecessary)
		updatePreview();
}

void ReportPreview::on_pushButtonClose_clicked() {
	close();
}

void ReportPreview::on_pushButtonZoomIn_clicked() {
	ui->comboBoxZoomOptions->setCurrentIndex(2);
	m_previewWidget->zoomIn();
}

void ReportPreview::on_pushButtonZoomOut_clicked() {
	ui->comboBoxZoomOptions->setCurrentIndex(2);
	m_previewWidget->zoomOut();
}

void ReportPreview::on_comboBoxZoomOptions_currentIndexChanged(int index) {
	switch (index) {
		case 0 : m_previewWidget->setZoomMode(QPrintPreviewWidget::FitInView); break;
		case 1 : m_previewWidget->setZoomMode(QPrintPreviewWidget::FitToWidth); break;
		case 2 : m_previewWidget->setZoomMode(QPrintPreviewWidget::CustomZoom); break;
	}
}

void ReportPreview::on_checkBoxPageNumbers_toggled(bool checked) {
	m_reportSettings->m_showPageNumbers = checked;
	m_previewWidget->updatePreview();
}

void ReportPreview::on_pushButtonPageSetup_clicked() {
	// open Print setup dialog
	QPageSetupDialog setupDlg(m_printer, this);
	setupDlg.exec();
	m_previewWidget->updatePreview();
}

void ReportPreview::on_pushButtonWritePdf_clicked() {
	QString fileName = QFileDialog::getSaveFileName(this,
			tr("Export PDF"),
			QString(),
			"*.pdf",
			nullptr,
#ifdef Q_OS_LINUX
			QFileDialog::DontUseNativeDialog);
#else
			QFileDialog::Options());
#endif
	if (QFileInfo(fileName).suffix().isEmpty()) {
		fileName.append(".pdf");
	}

	QPrinter printer(QPrinter::HighResolution);
	printer.setOutputFormat(QPrinter::PdfFormat);
	printer.setPageSize(QPageSize(QPageSize::A4));
	printer.setOutputFileName(fileName);
	QMarginsF margins(20, 20, 20, 20);
	printer.setPageMargins(margins, QPageLayout::Millimeter);
	m_updateNecessary = true;
	printReport(&printer);

}

void ReportPreview::on_pushButtonExportPage_clicked() {
	QFileDialog exportDialog(this, "Export file", "./");
#ifdef Q_OS_LINUX
	exportDialog.setOption(QFileDialog::DontUseNativeDialog, true);
#endif
	QStringList filters;
	filters << "Pdf file (*.pdf)";
	for(const auto & writer : m_documentWriters)
		filters << writer->fileFilter();
	exportDialog.setNameFilters(filters);
	exportDialog.setDirectory("./");
	exportDialog.exec();
	const QString selectedFilter = exportDialog.selectedNameFilter();
	QStringList files = exportDialog.selectedFiles();
	if(files.isEmpty())
		return;

	QString newPath = files[0];

	if (newPath.isEmpty())
		 return;

	const ReportDocumentWriter * writer = semanticDocumentWriter(selectedFilter, newPath);
	if(writer != nullptr) {
		newPath = adjustedExportFilePath(newPath, selectedFilter, *writer);
		SemanticDocument doc = m_report->semanticDocument(m_printer, m_reportSettings->m_defaultFont);
		QString err;
		if(!writer->write(doc, newPath, &err)) {
			QMessageBox::critical(this, tr("%1 export failed").arg(writer->displayName()), err);
		}
		else {
			QMessageBox::information(
				this,
				tr("%1 export").arg(writer->displayName()),
				tr("Export to file '%1' successful.").arg(newPath));
		}
		return;
	}

	QPrinter printer(QPrinter::HighResolution);
	printer.setOutputFormat(QPrinter::PdfFormat);
	printer.setPageSize(QPageSize(QPageSize::A4));
	printer.setPageMargins(QMarginsF(20, 20, 20, 20), QPageLayout::Millimeter);

	if(QFileInfo(newPath).suffix().isEmpty()) {
		QString extension = extensionFromFilter(selectedFilter);
		if(extension.isEmpty())
			extension = QStringLiteral("pdf");
		newPath += "." + extension;
	}
	printer.setOutputFileName(newPath);

	m_updateNecessary = true;
	m_report->printPage(&printer, m_previewWidget->currentPage(), this->font());
}

void ReportPreview::on_fontComboBoxFont_currentFontChanged(const QFont &f) {
	m_reportSettings->m_defaultFont = f;
	setFontSizes(f);
	m_report->setDocumentFont(f);
	updatePreview();
}

void ReportPreview::on_comboBoxFontSize_currentIndexChanged(int index) {
	int size = ui->comboBoxFontSize->itemData(index).toInt();
	m_reportSettings->m_defaultFont.setPointSize(size);
	m_report->setDocumentFont(m_reportSettings->m_defaultFont);
	updatePreview();
}


} // namespace QtExt
