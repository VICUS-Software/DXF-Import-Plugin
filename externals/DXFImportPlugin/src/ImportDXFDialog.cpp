#include "ImportDXFDialog.h"
#include "ui_ImportDXFDialog.h"

#include <QMessageBox>
#include <QFileInfo>
#include <QTimer>
#include <QFont>
#include <QFontMetricsF>

#include <regex>
#include <cmath>
#include <clocale>

#include <IBK_physics.h>
#include <IBK_messages.h>

#include <IBKMK_3DCalculations.h>


ImportDXFDialog::ImportDXFDialog(QWidget *parent) :
	QDialog(parent),
	m_ui(new Ui::ImportDXFDialog)
{
	m_ui->setupUi(this);

	resize(800, 600);

	setWindowTitle(tr("Import DXF Drawing"));

	QString defaultName = tr("Drawing");

	m_ui->lineEditDrawingName->setText(defaultName);

	m_ui->comboBoxUnit->addItem(tr("Auto"), SU_Auto);
	m_ui->comboBoxUnit->addItem(tr("Meter"), SU_Meter);
	m_ui->comboBoxUnit->addItem(tr("Decimeter"), SU_Decimeter);
	m_ui->comboBoxUnit->addItem(tr("Centimeter"), SU_Centimeter);
	m_ui->comboBoxUnit->addItem(tr("Millimeter"), SU_Millimeter);

	// we start with simple mode
	m_ui->checkBoxShowDetails->setChecked(false);
	m_detailedMode = false;

	m_ui->progressBar->setValue(0);
	m_ui->progressBar->update();
	m_ui->progressBar->setEnabled(false);

	m_ui->checkBoxCustomOrigin->setChecked(false);

	m_ui->lineEditCustomCenterX->setup(std::numeric_limits<double>::lowest(), std::numeric_limits<double>::max(),
									   tr("Custom center x coordinate"));
	m_ui->lineEditCustomCenterY->setup(std::numeric_limits<double>::lowest(), std::numeric_limits<double>::max(),
									   tr("Custom center y coordinate"));
}

ImportDXFDialog::~ImportDXFDialog() {
	delete m_ui;
}


ImportDXFDialog::ImportResults ImportDXFDialog::importFile(const QString &fname) {

	if (m_ui->lineEditDrawingName->text().trimmed().isEmpty()) {
		QMessageBox::critical(this, QString(), tr("Please enter a descriptive name!"));
		m_ui->lineEditDrawingName->selectAll();
		m_ui->lineEditDrawingName->setFocus();
	}

	if (m_detailedMode)
		m_ui->pushButtonImport->setEnabled(false);

	m_filePath = fname;

	QFileInfo finfo(fname);
	m_ui->lineEditDrawingName->setText(finfo.fileName());

	int res = exec();
	if (res == QDialog::Rejected)
		return ImportCancelled;

	if (m_ui->checkBoxMove->isChecked()) {
		// set custom origin ?
		if (m_ui->checkBoxCustomOrigin->isChecked())
			m_drawing.m_offset = IBKMK::Vector3D(m_ui->lineEditCustomCenterX->value(),
												 m_ui->lineEditCustomCenterY->value(),
												 0);
		// move to origin
		// m_drawing.moveToOrigin();
	}

	//	if (m_ui->checkBoxFixFonts->isChecked())
	fixFonts();

	m_ui->plainTextEditLogWindow->clear();

	return m_returnCode;
}


void ImportDXFDialog::on_pushButtonConvert_clicked() {
	FUNCID(ImportDXFDialog::on_pushButtonConvert_clicked);

	setEnabled(false);
	m_ui->progressBar->setEnabled(true);
	m_ui->progressBar->setRange(0,4);
	m_ui->progressBar->setFormat("Reading file %p%");
	m_ui->progressBar->setValue(1);
	m_ui->progressBar->setTextVisible(true);
	m_ui->progressBar->update();

	QString log;
	QFile fileName(m_filePath);
	if (!fileName.exists()) {
		throw QMessageBox::warning(this, tr("DXF Conversion"), tr("File %1 does not exist.").arg(fileName.fileName()));
		log += "File " + fileName.fileName() + " does not exist! Aborting Conversion.\n";
	}

	bool success;
	try {
		// we clear the drawing
		m_drawing = Drawing();
		m_drawing.m_id = 1;
		m_nextId = 3;

		success = readDxfFile(m_drawing, fileName.fileName());

		m_ui->progressBar->setValue(2);
		m_ui->progressBar->setFormat("Update References %p%");

		// we need to generate inserted geometries here only in order to find the correct drawing center!

		m_drawing.sortLayersAlphabetical();
		m_drawing.updateParents();

		if (!m_ui->checkBoxImportText->isChecked()) {
			m_drawing.m_texts.clear();
			m_drawing.m_linearDimensions.clear();
		}

		if (!success)
			throw IBK::Exception(IBK::FormatString("Import of DXF-File was not successful!"), FUNC_ID);

		// set name for drawing from lineEdit
		m_drawing.m_displayName = m_ui->lineEditDrawingName->text();

		log += "Import successful!\nThe following objects were imported:\n";
		log += QString("---------------------------------------------------------\n");
		log += QString("Layers:\t\t%1\n").arg(m_drawing.m_drawingLayers.size());
		log += QString("Lines:\t\t%1\n").arg(m_drawing.m_lines.size());
		log += QString("Polylines:\t\t%1\n").arg(m_drawing.m_polylines.size());
		log += QString("Arcs:\t\t%1\n").arg(m_drawing.m_arcs.size());
		log += QString("Circles:\t\t%1\n").arg(m_drawing.m_circles.size());
		log += QString("Ellipses:\t\t%1\n").arg(m_drawing.m_ellipses.size());
		log += QString("Points:\t\t%1\n").arg(m_drawing.m_points.size());
		log += QString("Linear Dimensions:\t%1\n").arg(m_drawing.m_linearDimensions.size());
		log += QString("Dimension Styles:\t%1\n").arg(m_drawing.m_dimensionStyles.size());
		log += QString("Inserts:\t\t%1\n").arg(m_drawing.m_inserts.size());
		log += QString("Solids:\t\t%1\n").arg(m_drawing.m_solids.size());
		log += QString("---------------------------------------------------------\n");

		ScaleUnit su = (ScaleUnit)m_ui->comboBoxUnit->currentData().toInt();

		double scalingFactor[NUM_SU] = {0.001, 1.0, 0.1, 0.01, 0.001};

		std::map<ScaleUnit, std::string> unit {
			{SU_Meter,  "Meter"},
			{SU_Centimeter,  "Centimeter"},
			{SU_Decimeter,  "Decimeter"},
			{SU_Millimeter,  "Millimeter"},
		};

		m_ui->progressBar->setValue(3);
		m_ui->progressBar->setFormat("Calculate bounding box and center %p%");

		IBKMK::Vector3D dummy;
		m_drawing.updatePointer();
		IBKMK::Vector3D bounding = boundingBox(&m_drawing, dummy, false, 1.0);

		// compensate coordinates
		// m_drawing.compensateCoordinates();

		// calculate center
		if (m_drawing.m_offset == IBKMK::Vector3D()) {
			IBKMK::Vector3D center = m_drawing.weightedCenterMedian(m_nextId);
			m_drawing.m_offset = -1.0 * center;
		}

		// Drawing should be at least bigger than 150 m
		double AUTO_SCALING_MIN_THRESHOLD =	  800;
		double AUTO_SCALING_MAX_THRESHOLD =  2000;
		std::string foundUnit;
		if (su == SU_Auto) {
			bool foundAutoScaling = false;
			for (unsigned int i=1; i<NUM_SU; ++i) { // skip auto scaling

				if (scalingFactor[i] * bounding.m_x > AUTO_SCALING_MIN_THRESHOLD)
					continue;

				if (scalingFactor[i] * bounding.m_y > AUTO_SCALING_MIN_THRESHOLD)
					continue;

				scalingFactor[SU_Auto] = scalingFactor[i];
				foundUnit = unit[(ScaleUnit)i];
				foundAutoScaling = true;
				break;
			}

			if (!foundAutoScaling) {
				for (unsigned int i=SU_Millimeter; i>0; --i) {

					if (scalingFactor[i] * bounding.m_x < AUTO_SCALING_MAX_THRESHOLD)
						continue;

					if (scalingFactor[i] * bounding.m_y < AUTO_SCALING_MAX_THRESHOLD)
						continue;

					scalingFactor[SU_Auto] = scalingFactor[i];
					foundUnit = unit[(ScaleUnit)i];
					foundAutoScaling = true;
					break;
				}
			}

			if (foundAutoScaling) {
				log += QString("Found auto scaling unit: %1 m\n").arg(scalingFactor[SU_Auto]);
				if (!IBK::near_equal(scalingFactor[SU_Auto], m_dxfScalingFactor)) {
					log += QString("Scaling factor from header does not match auto-determined scale factor.\n");

					// Create a message box
					QMessageBox msgBox(this);
					msgBox.setWindowTitle(tr("Choose scaling factor"));
					msgBox.setText(tr("Scaling factor from header does not match auto-determined "
									  "scale factor.\nChoose the scaling factor to use:"));

					IBKMK::Vector3D boundingDxf = boundingBox(&m_drawing, dummy, false, m_dxfScalingFactor);
					IBKMK::Vector3D boundingAuto = boundingBox(&m_drawing, dummy, false, scalingFactor[SU_Auto]);

					// Add two buttons with different scaling factors
					QPushButton *button2 = msgBox.addButton(tr("Auto-determinded: %1\n(%2 to Meters)\nWidht: %3 m\nHeight: %4 m")
															.arg(scalingFactor[SU_Auto])
															.arg(QString::fromStdString(foundUnit))
															.arg(boundingAuto.m_x, 0, 'f', 2)
															.arg(boundingAuto.m_y, 0, 'f', 2), QMessageBox::AcceptRole);
					QPushButton *button1 = msgBox.addButton(tr("DXF: %1\n(%2 to Meters)\nWidht: %3 m\nHeight: %4 m")
															.arg(m_dxfScalingFactor)
															.arg(QString::fromStdString(m_dxfScalingUnit))
															.arg(boundingDxf.m_x, 0, 'f', 2)
															.arg(boundingDxf.m_y, 0, 'f', 2), QMessageBox::AcceptRole);

					// msgBox.setFixedWidth(1500);
					// Show the message box and wait for user input
					msgBox.exec();

					// Determine which button was clicked
					if (msgBox.clickedButton() == button1)
						m_drawing.m_scalingFactor = m_dxfScalingFactor;
					else if (msgBox.clickedButton() == button2)
						m_drawing.m_scalingFactor = scalingFactor[SU_Auto];

					qDebug() << "Current scaling factor is: " << m_drawing.m_scalingFactor;
				}
			}
			else
				log += QString("Could not find auto scaling unit. Taking: %1 m\n").arg(scalingFactor[SU_Auto]);
		}
		else
			m_drawing.m_scalingFactor = scalingFactor[su];

		log += QString("Current dimensions - X: %1 Y: %2 Z: %3\n").arg(scalingFactor[su] * bounding.m_x)
				.arg(scalingFactor[su] * bounding.m_y)
				.arg(scalingFactor[su] * bounding.m_z);

		log += QString("Current center - X: %1 Y: %2 Z: %3\n")
				.arg(scalingFactor[su] * m_drawing.m_offset.m_x,
					 scalingFactor[su] * m_drawing.m_offset.m_y,
					 scalingFactor[su] * m_drawing.m_offset.m_z);
		log += QString("---------------------------------------------------------\n");
		log += QString("\nPLEASE MIND: Currently are no hatchings supported.\n");

		m_drawing.m_offset *= m_drawing.m_scalingFactor;

	} catch (IBK::Exception &ex) {

		log += "Error in converting DXF-File. See Error below\n";
		log += QString::fromStdString(ex.msgStack());

		QMessageBox messageBox(this);
		messageBox.setIcon(QMessageBox::Critical);
		messageBox.setText(tr("Could not import DXF file."));
		std::string msg = ex.msgStack();
		messageBox.setDetailedText(QString("%1").arg(QString::fromStdString(msg)));
		messageBox.exec();

		setEnabled(true);
		bool lineEditsEnabled = m_ui->checkBoxCustomOrigin->isChecked();
		m_ui->lineEditCustomCenterX->setEnabled(lineEditsEnabled);
		m_ui->lineEditCustomCenterY->setEnabled(lineEditsEnabled);
		return;
	}

	m_ui->plainTextEditLogWindow->setPlainText(log);

	m_ui->progressBar->setFormat("Finished %p%");
	m_ui->progressBar->setValue(4);

	m_ui->pushButtonImport->setEnabled(success);
	QMessageBox::information(this, tr("DXF-Import"), tr("DXF import successful. If the scaling factor is not set correctly, "
														"you can adjust it by double-clicking the DXF node in the left navigation tree."));
	setEnabled(true);
	bool lineEditsEnabled = m_ui->checkBoxCustomOrigin->isChecked();
	m_ui->lineEditCustomCenterX->setEnabled(lineEditsEnabled);
	m_ui->lineEditCustomCenterY->setEnabled(lineEditsEnabled);
}


void ImportDXFDialog::on_pushButtonImport_clicked() {
	if (!m_detailedMode)
		on_pushButtonConvert_clicked();
	m_returnCode = AddDrawings;
	accept();
}

void ImportDXFDialog::on_lineEditCustomCenterX_editingFinished() {
	updateImportButtonEnabledState();
}


void ImportDXFDialog::on_lineEditCustomCenterY_editingFinished() {
	updateImportButtonEnabledState();
}


void ImportDXFDialog::on_groupBoxCustomCenter_clicked() {
	updateImportButtonEnabledState();
}


void ImportDXFDialog::on_checkBoxMove_clicked(bool checked) {
	m_ui->checkBoxCustomOrigin->setEnabled(checked);
	if (!checked)
		m_ui->checkBoxCustomOrigin->setChecked(false);
	on_checkBoxCustomOrigin_stateChanged(checked);
}

void ImportDXFDialog::on_checkBoxCustomOrigin_stateChanged(int arg1) {
	m_ui->labelX->setEnabled(arg1);
	m_ui->labelY->setEnabled(arg1);
	m_ui->lineEditCustomCenterX->setEnabled(arg1);
	m_ui->lineEditCustomCenterY->setEnabled(arg1);
}

void ImportDXFDialog::updateImportButtonEnabledState() {
	bool valid = true;
	if (m_ui->checkBoxCustomOrigin->isChecked())
		valid = m_ui->lineEditCustomCenterX->isValid() && m_ui->lineEditCustomCenterY->isValid();
	m_ui->pushButtonImport->setEnabled(valid);
}


/*! Returns a human readable description of a libdxfrw error code. */
static const char * drwErrorText(DRW::error err) {
	switch (err) {
		case DRW::BAD_NONE				: return "no error";
		case DRW::BAD_OPEN				: return "file could not be opened";
		case DRW::BAD_VERSION			: return "unsupported file version";
		case DRW::BAD_READ_METADATA		: return "error reading metadata";
		case DRW::BAD_READ_FILE_HEADER	: return "error reading file header";
		case DRW::BAD_READ_HEADER		: return "error reading header variables";
		case DRW::BAD_READ_HANDLES		: return "error reading object map";
		case DRW::BAD_READ_CLASSES		: return "error reading classes";
		case DRW::BAD_READ_TABLES		: return "error reading tables";
		case DRW::BAD_READ_BLOCKS		: return "error reading blocks";
		case DRW::BAD_READ_ENTITIES		: return "error reading entities";
		case DRW::BAD_READ_OBJECTS		: return "error reading objects";
		case DRW::BAD_READ_SECTION		: return "error reading sections";
		case DRW::BAD_CODE_PARSED		: return "invalid group code data";
		default							: return "unknown error";
	}
}


/*! Sets the numeric C locale for its lifetime and restores the previous one afterwards.
	libdxfrw parses numbers with std::strtod, which depends on LC_NUMERIC: with e.g. a German
	locale (set by QApplication from the environment) "0.5" cannot be parsed and reading fails.
*/
class NumericCLocaleGuard {
public:
	NumericCLocaleGuard() {
		const char * current = std::setlocale(LC_NUMERIC, nullptr);
		if (current != nullptr)
			m_previous = current;
		std::setlocale(LC_NUMERIC, "C");
	}
	~NumericCLocaleGuard() {
		if (!m_previous.empty())
			std::setlocale(LC_NUMERIC, m_previous.c_str());
	}
private:
	std::string m_previous;
};


bool ImportDXFDialog::readDxfFile(Drawing &drawing, const QString &fname) {
	FUNCID(ImportDXFDialog::readDxfFile);

	NumericCLocaleGuard localeGuard;

	DRW_InterfaceImpl drwIntImpl(&drawing, &m_dxfScalingFactor, &m_dxfScalingUnit, m_nextId);
	const std::string fileName = fname.toStdString();

	bool success;
	DRW::error err;
	const bool isDwg = fname.endsWith(".dwg", Qt::CaseInsensitive);
	if (isDwg) {
		dwgRW dwg(fileName.c_str());
		success = dwg.read(&drwIntImpl, false);
		err = dwg.getError();
	}
	else {
		dxfRW dxf(fileName.c_str());
		success = dxf.read(&drwIntImpl, false);
		err = dxf.getError();
		if (dxf.skippedObjectCount() > 0)
			IBK::IBK_Message(IBK::FormatString("%1 object(s) in the OBJECTS section of '%2' could not be read and were skipped "
											   "(not relevant for the drawing geometry).")
							 .arg(dxf.skippedObjectCount()).arg(fileName), IBK::MSG_WARNING, FUNC_ID);
	}

	if (!success)
		throw IBK::Exception(IBK::FormatString("Could not read %1 file '%2': %3.")
							 .arg(isDwg ? "DWG" : "DXF").arg(fileName).arg(drwErrorText(err)), FUNC_ID);

	return success;
}

template <typename t>
void movePoints(const IBKMK::Vector2D &center, std::vector<t> &objects) {
	for (Drawing::AbstractDrawingObject &obj: objects) {
		for (const IBKMK::Vector2D &v2D : obj.points2D()) {
			const_cast<IBKMK::Vector2D &>(v2D) -= center;
		}
	}
}


void ImportDXFDialog::fixFonts() {
	double HEIGHT = 15;

	for (Drawing::Text &text : m_drawing.m_texts) {
		if (text.m_height > HEIGHT) {
			text.m_height *= 0.1;
			// lines of multi-line texts: shrink the line offsets as well, so that the
			// text block keeps its layout around the MTEXT insertion point
			if (text.m_hasAnchorPoint)
				text.m_basePoint = text.m_anchorPoint + 0.1 * (text.m_basePoint - text.m_anchorPoint);
		}
	}
	for (Drawing::LinearDimension &linDem : m_drawing.m_linearDimensions) {
		if (linDem.m_style->m_textHeight > HEIGHT)
			linDem.m_style->m_textHeight *= 0.1;
	}
}

const Drawing& ImportDXFDialog::drawing() const {
	return m_drawing;
}


template <typename t>
void drawingBoundingBox(const Drawing &d,
						const std::vector<t> &drawingObjects,
						IBKMK::Vector3D &upperValues,
						IBKMK::Vector3D &lowerValues,
						const IBKMK::Vector3D &offset = IBKMK::Vector3D(0,0,0),
						const IBKMK::Vector3D &xAxis = IBKMK::Vector3D(1,0,0),
						const IBKMK::Vector3D &yAxis = IBKMK::Vector3D(0,1,0),
						const IBKMK::Vector3D &zAxis = IBKMK::Vector3D(0,0,1)) {

	// store selected surfaces
	if (drawingObjects.empty())
		return;

	// process all drawings
	for (const t &drawObj : drawingObjects) {
		const DrawingLayer *dl = dynamic_cast<const DrawingLayer *>(drawObj.m_layerRef);

		Q_ASSERT(dl != nullptr);

		if (!dl->m_visible)
			continue;

		if (dl->m_displayName == "0")
			continue; // Skipping historic layer 0 for better bounding box results

		const std::vector<IBKMK::Vector3D> &points = d.points3D(drawObj.points2D(), drawObj);

		for (const IBKMK::Vector3D &v : points) {

			IBKMK::Vector3D vLocal, point;

			IBKMK::lineToPointDistance(offset, xAxis, v, vLocal.m_x, point);
			IBKMK::lineToPointDistance(offset, yAxis, v, vLocal.m_y, point);
			IBKMK::lineToPointDistance(offset, zAxis, v, vLocal.m_z, point);

			upperValues.m_x = std::max(upperValues.m_x, (double)vLocal.m_x);
			upperValues.m_y = std::max(upperValues.m_y, (double)vLocal.m_y);
			upperValues.m_z = std::max(upperValues.m_z, (double)vLocal.m_z);

			lowerValues.m_x = std::min(lowerValues.m_x, (double)vLocal.m_x);
			lowerValues.m_y = std::min(lowerValues.m_y, (double)vLocal.m_y);
			lowerValues.m_z = std::min(lowerValues.m_z, (double)vLocal.m_z);
		}
	}
}


IBKMK::Vector3D ImportDXFDialog::boundingBox(const Drawing *drawing, IBKMK::Vector3D & center, bool transformPoints, const double scalingFactor = 1.0) {

	IBKMK::Vector3D lowerValues(std::numeric_limits<double>::max(),
								std::numeric_limits<double>::max(),
								std::numeric_limits<double>::max());
	IBKMK::Vector3D upperValues(std::numeric_limits<double>::lowest(),
								std::numeric_limits<double>::lowest(),
								std::numeric_limits<double>::lowest());

	drawingBoundingBox<Drawing::Arc>(*drawing, drawing->m_arcs, upperValues, lowerValues);
	drawingBoundingBox<Drawing::Circle>(*drawing, drawing->m_circles, upperValues, lowerValues);
	drawingBoundingBox<Drawing::Ellipse>(*drawing, drawing->m_ellipses, upperValues, lowerValues);
	drawingBoundingBox<Drawing::Line>(*drawing, drawing->m_lines, upperValues, lowerValues);
	drawingBoundingBox<Drawing::PolyLine>(*drawing, drawing->m_polylines, upperValues, lowerValues);
	drawingBoundingBox<Drawing::Point>(*drawing, drawing->m_points, upperValues, lowerValues);
	drawingBoundingBox<Drawing::Solid>(*drawing, drawing->m_solids, upperValues, lowerValues);
	drawingBoundingBox<Drawing::Text>(*drawing, drawing->m_texts, upperValues, lowerValues);
	drawingBoundingBox<Drawing::LinearDimension>(*drawing, drawing->m_linearDimensions, upperValues, lowerValues);

	// center point of bounding box
	center = 0.5 * scalingFactor * (lowerValues+upperValues);
	// difference between upper and lower values gives bounding box (dimensions of selected geometry)
	return scalingFactor * (upperValues-lowerValues);
}


void ImportDXFDialog::on_comboBoxUnit_activated(int index) {
	m_ui->comboBoxUnit->setCurrentIndex(index);
}


DRW_InterfaceImpl::DRW_InterfaceImpl(Drawing *drawing, double *dxfScalingFactor,
									 std::string *dxfScalingUnit, unsigned int &nextId) :
	m_drawing(drawing),
	m_nextId(&nextId),
	m_dxfScalingFactor(dxfScalingFactor),
	m_dxfScalingUnit(dxfScalingUnit)
{}

// Function to get the unit name and scaling factor relative to meters from INSUNITS value
std::pair<std::string, double> getUnitInfo(int insunits) {
	// INSUNITS value to units mapping
	std::map<int, std::pair<std::string, double>> unitsMapping = {
		{0, {"Unitless", 1.0}},
		{1, {"Inches", 0.0254}},
		{2, {"Feet", 0.3048}},
		{3, {"Miles", 1609.34}},
		{4, {"Millimeters", 0.001}},
		{5, {"Centimeters", 0.01}},
		{6, {"Meters", 1.0}},
		{7, {"Kilometers", 1000.0}},
		{8, {"Microinches", 0.0000000254}},
		{9, {"Mils", 0.0000254}},
		{10, {"Yards", 0.9144}},
		{11, {"Angstroms", 0.0000000001}},
		{12, {"Nanometers", 0.000000001}},
		{13, {"Microns", 0.000001}},
		{14, {"Decimeters", 0.1}},
		{15, {"Decameters", 10.0}},
		{16, {"Hectometers", 100.0}},
		{17, {"Gigameters", 1000000000.0}},
		{18, {"Astronomical units", 149597870700.0}},
		{19, {"Light years", 9.4607e15}},
		{20, {"Parsecs", 3.0857e16}}
	};

	// Find the unit in the map
	auto it = unitsMapping.find(insunits);
	if (it != unitsMapping.end()) {
		return it->second;
	} else {
		return {"Unknown", 1.0};
	}
}

void DRW_InterfaceImpl::addHeader(const DRW_Header* data){
	if (data->vars.find("$INSUNITS") == data->vars.end())
		return;

	DRW_Variant *var = data->vars.at("$INSUNITS");
	if (var == nullptr)
		return;

	int unitCode = var->content.i;

	std::pair<std::string, double> scalingFactor = getUnitInfo(unitCode);
	*m_dxfScalingFactor = scalingFactor.second;
	*m_dxfScalingUnit = scalingFactor.first;
}

void DRW_InterfaceImpl::addLType(const DRW_LType& /*data*/){}
void DRW_InterfaceImpl::addLayer(const DRW_Layer& data){

	// only read ONE layer without name
	if (data.name.empty()) {
		if (m_emptyLayerExists)
			return;
		m_emptyLayerExists = true;
	}

	// If nullptr return
	if(m_activeBlock != nullptr)
		return;

	// initialise struct Layer and populate the attributes
	DrawingLayer newLayer;

	// Set ID
	newLayer.m_id = (*m_nextId)++;

	// name of layer
	newLayer.m_displayName = QString::fromStdString(data.name);

	// read linewidth from dxf file, convert to double using lineWidth2dxfInt from libdxfrw
	newLayer.m_lineWeight = DRW_LW_Conv::lineWidth2dxfInt(data.lWeight);

	// is visible?
	newLayer.m_visible = data.plotF;

	/* value 256 means use defaultColor, value 7 is black */
	if (data.color != 256 && data.color != 7)
		newLayer.m_color = QColor(DRW::dxfColors[data.color][0], DRW::dxfColors[data.color][1], DRW::dxfColors[data.color][2]);
	//	else
	//		newLayer.m_color = SVStyle::instance().m_defaultDrawingColor;

	// Push new layer into vector<Layer*> m_layer
	m_drawing->m_drawingLayers.push_back(newLayer);
}


void DRW_InterfaceImpl::addDimStyle(const DRW_Dimstyle& data) {
	Drawing::DimStyle dimStyle;
	dimStyle.m_name = QString::fromStdString(data.name);
	dimStyle.m_upperLineDistance = data.dimexe;
	dimStyle.m_extensionLineLowerDistance = data.dimexo;

	dimStyle.m_fixedExtensionLength = data.dimfxlon == 1;
	dimStyle.m_extensionLineLength = data.dimfxl;
	dimStyle.m_textHeight = data.dimtxt;
	dimStyle.m_globalScalingFactor = data.dimscale;
	dimStyle.m_textScalingFactor = data.dimtfac;
	dimStyle.m_textLinearFactor = data.dimlfac;
	dimStyle.m_textDecimalPlaces = data.dimdec;

	dimStyle.m_id = (*m_nextId)++;

	// Add object
	m_drawing->m_dimensionStyles.push_back(dimStyle);
}


void DRW_InterfaceImpl::addVport(const DRW_Vport& data){
	m_drawing->m_offset.m_x = (double)-1.0 * data.center.x;
	m_drawing->m_offset.m_y = (double)-1.0 * data.center.y;
	m_drawing->m_offset.m_z = (double)-1.0 * data.center.z;
}


void DRW_InterfaceImpl::addTextStyle(const DRW_Textstyle& /*data*/){}
void DRW_InterfaceImpl::addAppId(const DRW_AppId& /*data*/){}
void DRW_InterfaceImpl::addBlock(const DRW_Block& data){

	if (data.name.empty())
		return;

	// New Block
	Drawing::Block newBlock;

	// Set name
	newBlock.m_name = QString::fromStdString(data.name);

	// qDebug() << "Block name: " << newBlock.m_name;

	// Set color
	newBlock.m_color = QColor();

	// Set line weight
	newBlock.m_lineWeight = 0;

	// ID
	newBlock.m_id = (*m_nextId)++;

	// Set base
	newBlock.m_basePoint = IBKMK::Vector2D(data.basePoint.x, data.basePoint.y);

	m_drawing->m_blocks.push_back(newBlock);

	// Set actove block
	m_activeBlock = &m_drawing->m_blocks.back();
}


void DRW_InterfaceImpl::setBlock(const int /*handle*/){}
void DRW_InterfaceImpl::endBlock(){
	// if (m_activeBlock != nullptr)
	// 	m_activeBlock->m_basePoint = IBKMK::Vector2D(0,0);
	// Active block not existing
	m_activeBlock = nullptr;
}


void DRW_InterfaceImpl::addPoint(const DRW_Point& data){

	Drawing::Point newPoint;
	newPoint.m_zPosition = m_drawing->m_zCounter;
	m_drawing->m_zCounter++;

	//create new point, insert into vector m_points from drawing
	newPoint.m_point = IBKMK::Vector2D(data.basePoint.x, data.basePoint.y);
	newPoint.m_lineWeight = DRW_LW_Conv::lineWidth2dxfInt(data.lWeight);
	newPoint.m_layerName = QString::fromStdString(data.layer);

	newPoint.m_id = (*m_nextId)++;
	if (m_activeBlock != nullptr) {
		newPoint.m_blockName = m_activeBlock->m_name;
		// newPoint.m_point -= m_activeBlock->m_basePoint;
	}
	/* value 256 means use defaultColor, value 7 is black */
	if(!(data.color == 256 || data.color == 7))
		newPoint.m_color = QColor(DRW::dxfColors[data.color][0], DRW::dxfColors[data.color][1], DRW::dxfColors[data.color][2]);
	else
		newPoint.m_color = QColor();

	m_drawing->m_points.push_back(newPoint);

}


void DRW_InterfaceImpl::addLine(const DRW_Line& data){

	Drawing::Line newLine;
	newLine.m_zPosition = m_drawing->m_zCounter;
	m_drawing->m_zCounter++;

	//create new line, insert into vector m_lines from drawing
	newLine.m_point1 = IBKMK::Vector2D(data.basePoint.x, data.basePoint.y);
	newLine.m_point2 = IBKMK::Vector2D(data.secPoint.x, data.secPoint.y);
	newLine.m_lineWeight = DRW_LW_Conv::lineWidth2dxfInt(data.lWeight);
	newLine.m_layerName = QString::fromStdString(data.layer);

	newLine.m_id = (*m_nextId)++;

	if (m_activeBlock != nullptr) {
		newLine.m_blockName = m_activeBlock->m_name;
		// newLine.m_point1 -= m_activeBlock->m_basePoint;
		// newLine.m_point2 -= m_activeBlock->m_basePoint;
	}
	/* value 256 means use defaultColor, value 7 is black */
	/* value 256 means use defaultColor, value 7 is black */
	if(!(data.color == 256 || data.color == 7))
		newLine.m_color = QColor(DRW::dxfColors[data.color][0], DRW::dxfColors[data.color][1], DRW::dxfColors[data.color][2]);
	else
		newLine.m_color = QColor();

	m_drawing->m_lines.push_back(newLine);
}

void DRW_InterfaceImpl::addRay(const DRW_Ray& /*data*/){}
void DRW_InterfaceImpl::addXline(const DRW_Xline& /*data*/){}
void DRW_InterfaceImpl::addArc(const DRW_Arc& data){

	Drawing::Arc newArc;
	newArc.m_zPosition = m_drawing->m_zCounter;
	m_drawing->m_zCounter++;

	// create new arc, insert into vector m_arcs from drawing
	newArc.m_radius = data.radious;
	newArc.m_startAngle = data.staangle;
	newArc.m_endAngle = data.endangle;
	newArc.m_center = IBKMK::Vector2D(data.basePoint.x, data.basePoint.y);
	newArc.m_lineWeight = DRW_LW_Conv::lineWidth2dxfInt(data.lWeight);
	newArc.m_layerName = QString::fromStdString(data.layer);

	newArc.m_id = (*m_nextId)++;
	if (m_activeBlock != nullptr) {
		newArc.m_blockName = m_activeBlock->m_name;
		// newArc.m_center -= m_activeBlock->m_basePoint;
	}

	/* value 256 means use defaultColor, value 7 is black */
	if(!(data.color == 256 || data.color == 7))
		newArc.m_color = QColor(DRW::dxfColors[data.color][0], DRW::dxfColors[data.color][1], DRW::dxfColors[data.color][2]);
	else
		newArc.m_color = QColor();

	m_drawing->m_arcs.push_back(newArc);
}


void DRW_InterfaceImpl::addCircle(const DRW_Circle& data){

	Drawing::Circle newCircle;
	newCircle.m_zPosition = m_drawing->m_zCounter;
	m_drawing->m_zCounter++;

	newCircle.m_center = IBKMK::Vector2D(data.basePoint.x, data.basePoint.y);

	newCircle.m_radius = data.radious;
	newCircle.m_lineWeight = DRW_LW_Conv::lineWidth2dxfInt(data.lWeight);
	newCircle.m_layerName = QString::fromStdString(data.layer);

	newCircle.m_id = (*m_nextId)++;
	if (m_activeBlock != nullptr) {
		newCircle.m_blockName = m_activeBlock->m_name;
		// newCircle.m_center -= m_activeBlock->m_basePoint;
	}

	/* value 256 means use defaultColor, value 7 is black */
	if(!(data.color == 256 || data.color == 7))
		newCircle.m_color = QColor(DRW::dxfColors[data.color][0], DRW::dxfColors[data.color][1], DRW::dxfColors[data.color][2]);
	else
		newCircle.m_color = QColor();

	m_drawing->m_circles.push_back(newCircle);
}


void DRW_InterfaceImpl::addEllipse(const DRW_Ellipse& data){

	Drawing::Ellipse newEllipse;
	newEllipse.m_zPosition = m_drawing->m_zCounter;
	m_drawing->m_zCounter++;

	newEllipse.m_center = IBKMK::Vector2D(data.basePoint.x, data.basePoint.y);
	newEllipse.m_majorAxis = IBKMK::Vector2D(data.secPoint.x, data.secPoint.y);
	newEllipse.m_ratio = data.ratio;
	newEllipse.m_startAngle = data.staparam;
	newEllipse.m_endAngle = data.endparam;
	newEllipse.m_lineWeight = DRW_LW_Conv::lineWidth2dxfInt(data.lWeight);
	newEllipse.m_layerName = QString::fromStdString(data.layer);

	newEllipse.m_id = (*m_nextId)++;
	if (m_activeBlock != nullptr) {
		newEllipse.m_blockName = m_activeBlock->m_name;
		// newEllipse.m_center -= m_activeBlock->m_basePoint;
	}

	/* value 256 means use defaultColor, value 7 is black */
	if(!(data.color == 256 || data.color == 7))
		newEllipse.m_color = QColor(DRW::dxfColors[data.color][0], DRW::dxfColors[data.color][1], DRW::dxfColors[data.color][2]);
	else
		newEllipse.m_color = QColor();

	m_drawing->m_ellipses.push_back(newEllipse);
}


void DRW_InterfaceImpl::addLWPolyline(const DRW_LWPolyline& data){

	Drawing::PolyLine newPolyline;
	newPolyline.m_zPosition = m_drawing->m_zCounter;
	m_drawing->m_zCounter++;

	newPolyline.m_polyline = std::vector<IBKMK::Vector2D>();
	newPolyline.m_lineWeight = DRW_LW_Conv::lineWidth2dxfInt(data.lWeight);

	newPolyline.m_id = (*m_nextId)++;

	// iterate over data.vertlist, insert all vertices of Polyline into vector
	for(size_t i = 0; i < data.vertlist.size(); i++){
		IBKMK::Vector2D point(data.vertlist[i]->x, data.vertlist[i]->y);
		newPolyline.m_polyline.push_back(point);

		// qDebug() << QString("PL Point | %1 %2").arg(point.m_x).arg(point.m_y);
	}

	if (m_activeBlock != nullptr) {
		newPolyline.m_blockName = m_activeBlock->m_name;
		// for(IBKMK::Vector2D &pl : newPolyline.m_polyline){
		// 	pl -= m_activeBlock->m_basePoint;
		// }
	}


	newPolyline.m_layerName = QString::fromStdString(data.layer);

	/* value 256 means use defaultColor, value 7 is black */
	if (!(data.color == 256 || data.color == 7))
		newPolyline.m_color = QColor(DRW::dxfColors[data.color][0], DRW::dxfColors[data.color][1], DRW::dxfColors[data.color][2]);
	else
		newPolyline.m_color = QColor();

	newPolyline.m_endConnected = data.flags == 129 || data.flags == 1 ;

	// insert vector into m_lines[data.layer] vector
	m_drawing->m_polylines.push_back(newPolyline);
}


void DRW_InterfaceImpl::addPolyline(const DRW_Polyline& data){

	Drawing::PolyLine newPolyline;
	newPolyline.m_zPosition = m_drawing->m_zCounter;
	m_drawing->m_zCounter++;
	newPolyline.m_polyline = std::vector<IBKMK::Vector2D>();

	// if data.vertexcount is not set, use size of vertlist
	int vertexcount = data.vertexcount;
	if(vertexcount == 0) vertexcount = data.vertlist.size();

	// qDebug() << " ";

	// iterateover data.vertlist, insert all vertices of Polyline into vector
	for (int i = 0; i < vertexcount; i++){
		IBKMK::Vector2D point(data.vertlist[i]->basePoint.x, data.vertlist[i]->basePoint.y);
		// if(m_activeBlock != nullptr) {
		// 	point -= m_activeBlock->m_basePoint;
		// }

		// qDebug() << QString("PL Point | %1 %2").arg(point.m_x).arg(point.m_y);

		newPolyline.m_polyline.push_back(point);
	}

	newPolyline.m_id = (*m_nextId)++;
	if (m_activeBlock != nullptr)
		newPolyline.m_blockName = m_activeBlock->m_name;

	newPolyline.m_layerName = QString::fromStdString(data.layer);
	newPolyline.m_lineWeight = DRW_LW_Conv::lineWidth2dxfInt(data.lWeight);

	/* value 256 means use defaultColor, value 7 is black */
	if(!(data.color == 256 || data.color == 7))
		newPolyline.m_color = QColor(DRW::dxfColors[data.color][0], DRW::dxfColors[data.color][1], DRW::dxfColors[data.color][2]);
	else
		newPolyline.m_color = QColor();

	newPolyline.m_endConnected = data.flags == 129 || data.flags == 1 ;

	// insert vector into m_lines[data.layer] vector
	m_drawing->m_polylines.push_back(newPolyline);
}
void DRW_InterfaceImpl::addSpline(const DRW_Spline* /*data*/){}
void DRW_InterfaceImpl::addKnot(const DRW_Entity & /*data*/){}

void DRW_InterfaceImpl::addInsert(const DRW_Insert& data){
	if (data.name.empty())
		return;

	Drawing::Insert newInsert;
	newInsert.m_currentBlockName = QString::fromStdString(data.name);

	newInsert.m_angle = data.angle;

	newInsert.m_xScale = data.xscale;
	newInsert.m_yScale = data.yscale;
	newInsert.m_zScale = data.zscale;

	newInsert.m_insertionPoint = IBKMK::Vector2D(data.basePoint.x, data.basePoint.y);
	if (m_activeBlock != nullptr) {
		newInsert.m_parentBlockName = m_activeBlock->m_name;
		// newInsert.m_insertionPoint -= m_activeBlock->m_basePoint;
	}

	m_drawing->m_inserts.push_back(newInsert);
}

void DRW_InterfaceImpl::addTrace(const DRW_Trace& /*data*/){}
void DRW_InterfaceImpl::add3dFace(const DRW_3Dface& data){
	// auto printPoint = [](const DRW_Coord &coord, const QString &text) {
	// 	qDebug() << QString("%4 | Point X %1 Y %2 Z %3").arg(coord.x, coord.y, coord.z).arg(text);
	// };

	// printPoint(data.basePoint, "p0");
	// printPoint(data.secPoint, "p1");
	// printPoint(data.thirdPoint, "p2");
	// printPoint(data.fourPoint, "p3");
}


void DRW_InterfaceImpl::addSolid(const DRW_Solid& data){

	Drawing::Solid newSolid;
	newSolid.m_zPosition = m_drawing->m_zCounter;
	m_drawing->m_zCounter++;

	newSolid.m_point1 = IBKMK::Vector2D(data.basePoint.x, data.basePoint.y);
	newSolid.m_point2 = IBKMK::Vector2D(data.secPoint.x, data.secPoint.y);
	newSolid.m_point3 = IBKMK::Vector2D(data.fourPoint.x, data.fourPoint.y);
	newSolid.m_point4 = IBKMK::Vector2D(data.thirdPoint.x, data.thirdPoint.y);

	newSolid.m_lineWeight = DRW_LW_Conv::lineWidth2dxfInt(data.lWeight);
	newSolid.m_layerName = QString::fromStdString(data.layer);

	newSolid.m_id = (*m_nextId)++;
	if (m_activeBlock != nullptr) {
		newSolid.m_blockName = m_activeBlock->m_name;
		// newSolid.m_point1 -= m_activeBlock->m_basePoint;
		// newSolid.m_point2 -= m_activeBlock->m_basePoint;
		// newSolid.m_point3 -= m_activeBlock->m_basePoint;
		// newSolid.m_point4 -= m_activeBlock->m_basePoint;
	}

	/* value 256 means use defaultColor, value 7 is black */
	if(!(data.color == 256 || data.color == 7))
		newSolid.m_color = QColor(DRW::dxfColors[data.color][0], DRW::dxfColors[data.color][1], DRW::dxfColors[data.color][2]);
	else
		newSolid.m_color = QColor();

	m_drawing->m_solids.push_back(newSolid);

}


/*! Removes MTEXT inline formatting codes from the string.
	If keepLineBreaks is true, paragraph breaks (\P) and column breaks (\N) are converted to '\n',
	otherwise they are replaced by a space.
*/
std::string replaceFormatting(const std::string &str, bool keepLineBreaks) {
	std::string replaced = str;

	try {
		// 0) Protect literal backslashes "\\" -> placeholder (ASCII 26)
		replaced = std::regex_replace(
					replaced,
					std::regex(R"(\\\\)"),
					std::string(1, '\x1A')
					);

		// 1) Replace real newlines/tabs with a space, DXF paragraph and column breaks with
		//    a newline (multi-line mode) or a space
		replaced = std::regex_replace(
					replaced,
					std::regex(R"(\n|\t)"),
					" "
					);
		replaced = std::regex_replace(
					replaced,
					std::regex(R"(\\[PN])"),
					keepLineBreaks ? "\n" : " "
					);

		// 2) Drop \pt...; positioning codes (present in your DXF)
		replaced = std::regex_replace(
					replaced,
					std::regex(R"(\\pt[^;]*;)"),
					""
					);

		// 3) Superscript digits: map \S0^ ; ... \S9^ ; to Unicode ⁰¹²³⁴⁵⁶⁷⁸⁹
		//    (used e.g. for "m²" and for German dimensions like "2,19⁵");
		//    must run before the stacked fractions, otherwise "\S2^ ;" is converted to "2/ "
		{
			static const char * const SUPERSCRIPT_DIGITS[10] = {
				"\xE2\x81\xB0", "\xC2\xB9", "\xC2\xB2", "\xC2\xB3", "\xE2\x81\xB4",
				"\xE2\x81\xB5", "\xE2\x81\xB6", "\xE2\x81\xB7", "\xE2\x81\xB8", "\xE2\x81\xB9"
			};
			for (int digit = 0; digit < 10; ++digit) {
				replaced = std::regex_replace(
							replaced,
							std::regex("\\\\S" + std::to_string(digit) + "\\^ *;"),
							SUPERSCRIPT_DIGITS[digit]
							);
			}
		}

		// 4) TRUE stacked fractions: \Snum/den; or \Snum#den; or \Snum^den;
		//    -> "num/den"
		replaced = std::regex_replace(
					replaced,
					std::regex(R"(\\S([^/#\^;]+)[/#\^]([^;]+);)"),
					"$1/$2"
					);

		// 5) Remove any remaining \S...; (baseline shifts etc.)
		replaced = std::regex_replace(
					replaced,
					std::regex(R"(\\S[^;]*;)"),
					""
					);

		// 6) Remove stray slash after superscript (e.g. "m²/")
		replaced = std::regex_replace(
					replaced,
					std::regex(R"((\xC2[\xB9\xB2\xB3]|\xE2\x81[\xB0\xB4-\xB9])/)"),
					"$1"
					);

		// 6b) Alignment code \A0..\A2: some CAD programs omit the terminating ';' (e.g. "\A1{"),
		//     which step 7 would not remove completely (leaving the digit)
		replaced = std::regex_replace(
					replaced,
					std::regex(R"(\\A[012];?)"),
					""
					);

		// 7) Strip inline formatting codes like \A, \C, \F, \H, \L, \O, \Q, \T, \W
		//    with or without argument blocks: \C1;  \H0.7x;  \L  etc.
		//    (argument blocks never span line breaks)
		replaced = std::regex_replace(
					replaced,
					std::regex(R"(\\[ACcFfHLlOopQTW](?:[^\\;\n]*;)?)"),
					""
					);

		// 8) Remove MTEXT grouping braces { ... }, including "{/"
		replaced = std::regex_replace(
					replaced,
					std::regex(R"(\{/?|\})"),
					""
					);

		// 9) Restore literal backslashes from placeholder
		std::replace(replaced.begin(), replaced.end(), '\x1A', '\\');

		// 10) Collapse repeated spaces (and tabs) to a single space
		replaced = std::regex_replace(
					replaced,
					std::regex(R"([ \t]+)"),
					" "
					);

		// 11) Trim leading/trailing whitespace
		auto is_space = [](unsigned char ch) { return std::isspace(ch) != 0; };

		auto it_begin = std::find_if_not(replaced.begin(), replaced.end(), is_space);
		auto it_end   = std::find_if_not(replaced.rbegin(), replaced.rend(), is_space).base();

		if (it_begin < it_end)
			replaced = std::string(it_begin, it_end);
		else
			replaced.clear();
	}
	catch (const std::exception &ex) {
		// Replace this with your own logging if you don't use IBK:
		IBK::IBK_Message(
					IBK::FormatString("Could not replace all regex expressions.\n%1").arg(ex.what()),
					IBK::MSG_WARNING
					);
	}

	return replaced;
}




/*! Splits a paragraph into lines whose width does not exceed maxWidth (in drawing units).
	Text width is estimated with the font metrics given, scaled by unitScale (drawing units per font unit).
	A single word wider than maxWidth is kept on a line of its own. If maxWidth <= 0, no wrapping is done.
*/
static std::vector<QString> wrapParagraph(const QString &paragraph, double maxWidth,
										  const QFontMetricsF &fm, double unitScale)
{
	std::vector<QString> lines;
	if (maxWidth <= 0 || paragraph.isEmpty()) {
		lines.push_back(paragraph);
		return lines;
	}

	QString currentLine;
	for (const QString &word : paragraph.split(' ')) {
		if (word.isEmpty())
			continue;
		QString candidate = currentLine.isEmpty() ? word : currentLine + ' ' + word;
		if (!currentLine.isEmpty() && fm.horizontalAdvance(candidate) * unitScale > maxWidth) {
			lines.push_back(currentLine);
			currentLine = word;
		}
		else
			currentLine = candidate;
	}
	lines.push_back(currentLine);
	return lines;
}


void DRW_InterfaceImpl::addMText(const DRW_MText& data){
	// MTEXT is split into one Text object per line, since VICUS renders texts single-lined.

	// remove inline formatting, keep paragraph breaks as '\n'
	const QString formatted = QString::fromStdString(replaceFormatting(data.text, true));

	// font used for estimating text widths, same as used for rendering in VICUS;
	// DXF text height corresponds to the cap height
	QFont font("Arial");
	font.setPointSize(18);
	QFontMetricsF fm(font);
	double capHeight = fm.capHeight();
	if (capHeight <= 0)
		capHeight = 0.7 * fm.ascent();
	const double height = data.height;
	const double unitScale = height / capHeight;

	// paragraphs -> lines, wrapped at the reference rectangle width (code 41)
	std::vector<QString> lines;
	for (QString paragraph : formatted.split('\n')) {
		paragraph = paragraph.trimmed();
		for (const QString &line : wrapParagraph(paragraph, data.widthscale, fm, unitScale))
			lines.push_back(line);
	}
	// remove trailing empty lines (keep empty lines in between, they contribute to the line spacing)
	while (!lines.empty() && lines.back().isEmpty())
		lines.pop_back();
	if (lines.empty())
		return;

	// rotation angle in degrees: the x-axis direction (code 11) takes precedence, otherwise
	// code 50 is used, which for MTEXT is given in radians
	double angleDeg;
	if (data.secPoint.x != 0.0 || data.secPoint.y != 0.0)
		angleDeg = std::atan2(data.secPoint.y, data.secPoint.x) * 180.0 / IBK::PI;
	else
		angleDeg = data.angle * 180.0 / IBK::PI;
	const double angleRad = angleDeg * IBK::PI / 180.0;
	const IBKMK::Vector2D xDir(std::cos(angleRad), std::sin(angleRad));
	const IBKMK::Vector2D yDir(-std::sin(angleRad), std::cos(angleRad));

	// attachment point (code 71): 1..3 top, 4..6 middle, 7..9 bottom / left, center, right
	int attachment = data.textgen;
	if (attachment < DRW_MText::TopLeft || attachment > DRW_MText::BottomRight)
		attachment = DRW_MText::TopLeft;
	const int column = (attachment - 1) % 3; // 0 left, 1 center, 2 right
	const int row	 = (attachment - 1) / 3; // 0 top, 1 middle, 2 bottom

	// line spacing: AutoCAD uses 5/3 of the text height for spacing factor 1 (code 44)
	const double spacingFactor = data.interlin > 0 ? data.interlin : 1.0;
	const double lineSpacing = 5.0 / 3.0 * height * spacingFactor;
	const unsigned int lineCount = (unsigned int)lines.size();
	const double blockHeight = height + (lineCount - 1) * lineSpacing;

	// baseline of the first line relative to the insertion point
	double firstBaseline = -height;
	if (row == 1)
		firstBaseline += 0.5 * blockHeight;
	else if (row == 2)
		firstBaseline += blockHeight;

	const IBKMK::Vector2D anchor(data.basePoint.x, data.basePoint.y);

	/* value 256 means use defaultColor, value 7 is black */
	QColor color;
	if (!(data.color == 256 || data.color == 7))
		color = QColor(DRW::dxfColors[data.color][0], DRW::dxfColors[data.color][1], DRW::dxfColors[data.color][2]);

	for (unsigned int i = 0; i < lineCount; ++i) {
		const QString &line = lines[i];
		if (line.isEmpty())
			continue;

		double xOffset = 0.0;
		if (column != 0) {
			double lineWidth = fm.horizontalAdvance(line) * unitScale;
			xOffset = column == 1 ? -0.5 * lineWidth : -lineWidth;
		}
		const double yOffset = firstBaseline - i * lineSpacing;

		Drawing::Text newText;
		newText.m_text = line;
		newText.m_basePoint = anchor + xOffset * xDir + yOffset * yDir;
		newText.m_anchorPoint = anchor;
		newText.m_hasAnchorPoint = true;
		newText.m_zPosition = m_drawing->m_zCounter;
		m_drawing->m_zCounter++;
		newText.m_id = (*m_nextId)++;
		if (m_activeBlock != nullptr)
			newText.m_blockName = m_activeBlock->m_name;

		newText.m_lineWeight = DRW_LW_Conv::lineWidth2dxfInt(data.lWeight);
		newText.m_layerName = QString::fromStdString(data.layer);
		newText.m_height = height;
		// horizontal alignment is already contained in the base point
		newText.m_alignment = Qt::AlignLeft;
		newText.m_rotationAngle = angleDeg;
		newText.m_color = color;

		m_drawing->m_texts.push_back(newText);
	}
}

void DRW_InterfaceImpl::addText(const DRW_Text& data){

	Drawing::Text newText;
	newText.m_text = QString::fromStdString(data.text);
	newText.m_basePoint = IBKMK::Vector2D(data.basePoint.x, data.basePoint.y);
	newText.m_zPosition = m_drawing->m_zCounter;
	m_drawing->m_zCounter++;
	newText.m_id = (*m_nextId)++;
	if (m_activeBlock != nullptr) {
		newText.m_blockName = m_activeBlock->m_name;
		// newText.m_basePoint -= m_activeBlock->m_basePoint;
	}

	newText.m_lineWeight = DRW_LW_Conv::lineWidth2dxfInt(data.lWeight);
	newText.m_layerName = QString::fromStdString(data.layer);
	newText.m_height = data.height;
	newText.m_alignment = data.alignH == DRW_Text::HCenter ? Qt::AlignHCenter : Qt::AlignLeft;
	newText.m_rotationAngle = data.angle;

	/* value 256 means use defaultColor, value 7 is black */
	if(!(data.color == 256 || data.color == 7))
		newText.m_color = QColor(DRW::dxfColors[data.color][0],
								 DRW::dxfColors[data.color][1],
								 DRW::dxfColors[data.color][2]);
	else
		newText.m_color = QColor();

	m_drawing->m_texts.push_back(newText);
}
void DRW_InterfaceImpl::addDimAlign(const DRW_DimAligned */*data*/){}
void DRW_InterfaceImpl::addDimLinear(const DRW_DimLinear *data){

	// Line points
	const DRW_Coord &def1Point = data->getDef1Point();
	const DRW_Coord &def2Point = data->getDef2Point();
	const DRW_Coord &defPoint = data->getDefPoint();
	const DRW_Coord &textPoint = data->getTextPoint();

	// Definitions
	IBKMK::Vector2D def (defPoint.x, defPoint.y);
	IBKMK::Vector2D def1 (def1Point.x, def1Point.y);
	IBKMK::Vector2D def2 (def2Point.x, def2Point.y);
	IBKMK::Vector2D text (textPoint.x, textPoint.y);

	Drawing::LinearDimension newLinearDimension;

	newLinearDimension.m_zPosition = m_drawing->m_zCounter;
	m_drawing->m_zCounter++;
	newLinearDimension.m_id = (*m_nextId)++;
	if (m_activeBlock != nullptr) {
		newLinearDimension.m_blockName = m_activeBlock->m_name;
		// def -= m_activeBlock->m_basePoint;
		// def1 -= m_activeBlock->m_basePoint;
		// def2 -= m_activeBlock->m_basePoint;
		// text -= m_activeBlock->m_basePoint;
	}

	newLinearDimension.m_lineWeight = DRW_LW_Conv::lineWidth2dxfInt(data->lWeight);
	newLinearDimension.m_layerName = QString::fromStdString(data->layer);
	newLinearDimension.m_point1 = def1;
	newLinearDimension.m_point2 = def2;
	newLinearDimension.m_dimensionPoint = def;
	newLinearDimension.m_textPoint = text;
	newLinearDimension.m_angle = data->getAngle();
	newLinearDimension.m_measurement = data->getText().c_str();
	newLinearDimension.m_styleName = QString::fromStdString(data->getStyle());

	// value 256 means use defaultColor, value 7 is black
	if(!(data->color == 256 || data->color == 7))
		newLinearDimension.m_color = QColor(DRW::dxfColors[data->color][0],
											DRW::dxfColors[data->color][1],
											DRW::dxfColors[data->color][2]);
	else
		newLinearDimension.m_color = QColor();


	/// Linear dimension needs to be fully constructed.
	/// Dimension point can belong to point 1 or 2 and has also an angle
	/// For more information look here:
	/// https://ezdxf.readthedocs.io/en/stable/tutorials/linear_dimension.html

	IBKMK::Vector2D xAxis(1, 0);
	IBKMK::Vector2D lineVec (std::cos(newLinearDimension.m_angle * IBK::DEG2RAD),
							 std::sin(newLinearDimension.m_angle * IBK::DEG2RAD));

	IBKMK::Vector2D lineVec2 (lineVec.m_y, -lineVec.m_x);

	const unsigned int SCALING_FACTOR = 1E6;

	IBKMK::Vector2D measurePoint1 = newLinearDimension.m_point1 + SCALING_FACTOR * lineVec2;
	IBKMK::Vector2D measurePoint2 = newLinearDimension.m_point2 + SCALING_FACTOR * lineVec2;

	IBK::Line lineMeasure (newLinearDimension.m_dimensionPoint -   SCALING_FACTOR * lineVec,
						   newLinearDimension.m_dimensionPoint + 2*SCALING_FACTOR * lineVec);

	IBK::Line lineLeft  (newLinearDimension.m_point1 - SCALING_FACTOR * lineVec2, measurePoint1);
	IBK::Line lineRight (newLinearDimension.m_point2 - SCALING_FACTOR * lineVec2, measurePoint2);

	IBKMK::Vector2D intersection1Left, intersection2Left;
	IBKMK::Vector2D intersection1Right, intersection2Right;
	bool intersect1 = lineMeasure.intersects(lineLeft, intersection1Left, intersection2Left) == 1;
	bool intersect2 = lineMeasure.intersects(lineRight, intersection1Right, intersection2Right) == 1;

	if (!intersect1 && !intersect2) {
		IBK::IBK_Message(IBK::FormatString("Linear dimension seems broken. Skipping."), IBK::MSG_WARNING);
		return;
	}

	IBKMK::Vector2D leftPoint, rightPoint;
	IBKMK::Vector2D point1, point2;
	bool left = false, right = false;
	if (intersect1 && (newLinearDimension.m_dimensionPoint - intersection1Left).magnitudeSquared() > 1E-3 ) {
		newLinearDimension.m_leftPoint = intersection1Left;
		newLinearDimension.m_rightPoint = newLinearDimension.m_dimensionPoint;
		left = true;
	}
	if (intersect2 && (newLinearDimension.m_dimensionPoint - intersection1Right).magnitudeSquared() > 1E-3 ) {
		newLinearDimension.m_leftPoint = newLinearDimension.m_dimensionPoint;
		newLinearDimension.m_rightPoint = intersection1Right;
		right = true;
	}

	if (!left && !right) {
		IBK::IBK_Message(IBK::FormatString("Linear dimension seems broken. Skipping."), IBK::MSG_WARNING);
		return;
	}

	m_drawing->m_linearDimensions.push_back(newLinearDimension);

}

void DRW_InterfaceImpl::addDimRadial(const DRW_DimRadial */*data*/){}
void DRW_InterfaceImpl::addDimDiametric(const DRW_DimDiametric */*data*/){}
void DRW_InterfaceImpl::addDimAngular(const DRW_DimAngular */*data*/){}
void DRW_InterfaceImpl::addDimAngular3P(const DRW_DimAngular3p */*data*/){}
void DRW_InterfaceImpl::addDimOrdinate(const DRW_DimOrdinate */*data*/){}
void DRW_InterfaceImpl::addDimArc(const DRW_DimArc */*data*/){}
void DRW_InterfaceImpl::addPlotSettings(const DRW_PlotSettings */*data*/){}
void DRW_InterfaceImpl::addLeader(const DRW_Leader */*data*/){}
void DRW_InterfaceImpl::addHatch(const DRW_Hatch */*data*/){}

void DRW_InterfaceImpl::addViewport(const DRW_Viewport& /*data*/) {}

void DRW_InterfaceImpl::addImage(const DRW_Image */*data*/){}
void DRW_InterfaceImpl::linkImage(const DRW_ImageDef */*data*/){}
void DRW_InterfaceImpl::addComment(const char* /*comment*/){}

// no need to implement
void DRW_InterfaceImpl::writeHeader(DRW_Header& /*data*/){}
void DRW_InterfaceImpl::writeBlocks(){}
void DRW_InterfaceImpl::writeBlockRecords(){}
void DRW_InterfaceImpl::writeEntities(){}
void DRW_InterfaceImpl::writeLTypes(){}
void DRW_InterfaceImpl::writeLayers(){}
void DRW_InterfaceImpl::writeTextstyles(){}
void DRW_InterfaceImpl::writeVports(){}
void DRW_InterfaceImpl::writeDimstyles(){}
void DRW_InterfaceImpl::writeObjects(){}
void DRW_InterfaceImpl::writeAppId(){}





void ImportDXFDialog::on_checkBoxShowDetails_stateChanged(int arg1) {
	m_detailedMode = arg1;
	m_ui->groupBox->setVisible(m_detailedMode);
	m_ui->pushButtonConvert->setVisible(m_detailedMode);
	m_ui->plainTextEditLogWindow->setVisible(m_detailedMode);
	m_ui->pushButtonImport->setEnabled(!m_detailedMode);

	// adjust size
	QSize preferredSize = sizeHint();
	preferredSize.setWidth(width()); // Maintain the current width
	setFixedSize(preferredSize);
}


void ImportDXFDialog::on_checkBoxCustomOrigin_toggled(bool checked) {
	m_ui->lineEditCustomCenterX->setEnabled(checked);
	m_ui->lineEditCustomCenterY->setEnabled(checked);
}

