#include "DXFImportPlugin.h"

#include "ImportDXFDialog.h"

#include <QFileDialog>
#include <QDir>
#include <QMessageBox>
#include <QProgressDialog>
#include <QProcess>

#include <QtExt_Directories.h>
#include <QtExt_LanguageHandler.h>

#include <IBK_MessageHandlerRegistry.h>


const std::string VERSION = "1.1";

DXFImportPlugin::DXFImportPlugin(QObject *parent) :
	QObject(parent)
{}

bool DXFImportPlugin::import(QWidget * parent, QString& projectText) {

	// ask for filename and check

	QString filename = QFileDialog::getOpenFileName(
				parent,
				tr("Select DXF/DWG file"),
				m_dxfFileName,
				tr("CAD files (*.dxf *.dwg);;DXF files (*.dxf);;DWG files (*.dwg);;All files (*.*)"), nullptr );

	if (filename.isEmpty())
		return false;

	QFile f1(filename);
	if (!f1.exists()) {
		QMessageBox::critical(
					parent,
					tr("File not found"),
					tr("The file '%1' does not exist or cannot be accessed.").arg(filename)
					);
		m_dxfFileName.clear();
		return false;
	}

	m_dxfFileName = filename;

	// open dialog
	ImportDXFDialog diag(parent);
	ImportDXFDialog::ImportResults res = diag.importFile(filename);

	if (res == ImportDXFDialog::AddDrawings) {

		TiXmlDocument doc;
		TiXmlDeclaration * decl = new TiXmlDeclaration( "1.1", "UTF-8", "" );
		doc.LinkEndChild( decl );

		TiXmlElement * root = new TiXmlElement( "VicusProject" );
		doc.LinkEndChild(root);

		root->SetAttribute("fileVersion", VERSION);

		TiXmlElement * e = new TiXmlElement("Project");
		root->LinkEndChild(e);

		TiXmlElement * drs = new TiXmlElement("Drawings");
		e->LinkEndChild(drs);

		/* if file was read successfully, add drawing to project */
		Drawing dr = diag.drawing();
		dr.writeXML(drs);

		// Declare a printer
		TiXmlPrinter printer;

		// attach it to the document you want to convert in to a std::string
		doc.Accept(&printer);

		// Create a std::string and copy your document data in to the string
		std::string str = printer.CStr();

		projectText = QString::fromStdString(str);

//		std::ofstream outFile("C:/Test/imported_drawing.xml");
//		outFile << str;
//		outFile.close();

		return true;
	}

	return false;
}


QString DXFImportPlugin::title() const {
	return tr("Import DXF/DWG file");
}

QString DXFImportPlugin::importMenuCaption() const {
	return tr("DXF/DWG file ...");
}

void DXFImportPlugin::setLanguage(QString langId, QString appname) {
	QtExt::Directories::appname = appname;
	QtExt::Directories::devdir = appname;

	// initialize resources in dependent libraries
	Q_INIT_RESOURCE(QtExt);

	// *** Create log file directory and setup message handler ***
	QDir baseDir;
	baseDir.mkpath(QtExt::Directories::userDataDir());

	IBK::MessageHandlerRegistry::instance().setMessageHandler( &m_messageHandler );
	std::string errmsg;
	std::string logfile = QtExt::Directories::userDataDir().toStdString();
	logfile += "/DXFImportPlugin.log";
	m_messageHandler.openLogFile(logfile, false, errmsg);

	// reset the appname here, so that the correct translation file can be found
	QtExt::Directories::appname = "DXFImportPlugin";
	QtExt::LanguageHandler::instance().installTranslator(langId);
}

QString DXFImportPlugin::DXFFileName() const {
	return m_dxfFileName;
}

