#include "ImportDXFDialog.h"
#include "ui_ImportDXFDialog.h"

#include <QApplication>
#include <QLayout>
#include <QMessageBox>
#include <QFileInfo>
#include <QTimer>
#include <QSettings>
#include <QFont>
#include <QFontMetricsF>

#include <algorithm>
#include <cctype>
#include <clocale>
#include <cmath>
#include <cstring>
#include <limits>
#include <regex>
#include <set>

#include <IBK_physics.h>
#include <IBK_messages.h>

#include <IBKMK_3DCalculations.h>

#include <QtExt_SmartLabel.h>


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

	m_ui->checkBoxGeoreference->setChecked(false);
	// The plugin links its own copy of QtExt, so the settings SIM-VICUS applies to its SmartLabels do
	// not reach ours - read them from the host's configuration instead of overriding the user's choice.
	QSettings hostSettings("VICUS-SOFTWARE", "VICUS");
	QtExt::SmartLabel::setSmartLabelsVisible(hostSettings.value("ShowInfoLabels", true).toBool());
	QtExt::SmartLabel::setDarkMode(qApp->palette().color(QPalette::Window).lightness() < 128);
	setGeoreferenceInfo(QString(), false);
	updateGeoreferenceControls();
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
	m_converted = false;

	QFileInfo finfo(fname);
	m_ui->lineEditDrawingName->setText(finfo.fileName());

	detectGeoreferencing();

	int res = exec();
	if (res == QDialog::Rejected)
		return ImportCancelled;

	// a georeferenced drawing is placed absolutely, the centering options must not touch it
	if (!m_georeferenced && m_ui->checkBoxMove->isChecked()) {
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
	m_converted = false;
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

		// calculate center - a georeferenced drawing gets its offset from the coordinate reference system
		if (!m_ui->checkBoxGeoreference->isChecked() && m_drawing.m_offset == IBKMK::Vector3D()) {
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
				// take the auto-determined unit; the message box below may still override it
				m_drawing.m_scalingFactor = scalingFactor[SU_Auto];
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
			else {
				// no auto unit - the header is the next best source, millimeters are the last resort
				if (!m_dxfScalingUnit.empty())
					scalingFactor[SU_Auto] = m_dxfScalingFactor;
				m_drawing.m_scalingFactor = scalingFactor[SU_Auto];
				log += QString("Could not find auto scaling unit. Taking: %1 m\n").arg(scalingFactor[SU_Auto]);
			}
		}
		else
			m_drawing.m_scalingFactor = scalingFactor[su];

		// report what is actually used - in auto mode that may be the header factor, not scalingFactor[su]
		double usedScaling = m_drawing.m_scalingFactor;

		log += QString("Current dimensions - X: %1 Y: %2 Z: %3\n").arg(usedScaling * bounding.m_x)
				.arg(usedScaling * bounding.m_y)
				.arg(usedScaling * bounding.m_z);

		log += QString("Current center - X: %1 Y: %2 Z: %3\n")
				.arg(usedScaling * m_drawing.m_offset.m_x)
				.arg(usedScaling * m_drawing.m_offset.m_y)
				.arg(usedScaling * m_drawing.m_offset.m_z);
		log += QString("---------------------------------------------------------\n");
		log += QString("\nPLEASE MIND: Currently are no hatchings supported.\n");

		m_georeferenced = false;

		// neither the file nor the user named a system - see whether the data tells us
		bool crsFieldEmpty = m_ui->lineEditCRS->text().trimmed().isEmpty();
		bool inferred = false;
		if (!m_ui->checkBoxGeoreference->isChecked() && crsFieldEmpty)
			inferred = inferCoordinateSystem(log);

		if (m_ui->checkBoxGeoreference->isChecked())
			m_georeferenced = applyGeoreferencing(log);
		// with a system in the line edit the label already explains why it was not used, keep that message
		else if (!inferred && crsFieldEmpty)
			warnIfFarFromOrigin(log);

		// the georeferenced offset is already absolute, only the centering offset is in drawing units
		if (!m_georeferenced)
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

	m_converted = success;
	updateImportButtonEnabledState();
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

void ImportDXFDialog::setProjectWorldOrigin(const IBKMK::Vector3D & origin, int utmZone, bool north) {
	m_worldOrigin = origin;
	m_worldUtmZone = utmZone;
	m_worldNorth = north;
	m_haveProjectOrigin = true;
}


void ImportDXFDialog::on_checkBoxGeoreference_toggled(bool /*checked*/) {
	updateGeoreferenceControls();
	invalidateConversion();
}


void ImportDXFDialog::invalidateConversion() {
	if (!m_converted)
		return;
	m_converted = false;
	m_georeferenced = false;
	updateImportButtonEnabledState();
	if (m_detailedMode)
		setGeoreferenceInfo(tr("The placement changed, please convert again before importing."), false);
}


void ImportDXFDialog::on_lineEditCRS_editingFinished() {
	QString crsText = m_ui->lineEditCRS->text().trimmed();
	if (crsText == m_coordinateSystem.m_name)
		return;

	// applyGeoreferencing() places the drawing from the text in this line edit, so any change to it
	// makes the last conversion stale - also when the user clears it or types something unusable
	invalidateConversion();

	if (crsText.isEmpty())
		return;

	Georeferencing::CoordinateSystem crs = Georeferencing::fromUserInput(crsText);
	if (!crs.isValid()) {
		setGeoreferenceInfo(tr("Unknown coordinate reference system '%1'. Enter an EPSG code such as "
							   "'EPSG:25832', or a WKT or PROJ definition.").arg(crsText), true);
		return;
	}

	// the user supplied what the file did not carry, so switch georeferencing on
	m_coordinateSystem = crs;
	m_ui->lineEditCRS->setText(crs.m_name);
	m_ui->checkBoxGeoreference->setChecked(true);
	setGeoreferenceInfo(tr("Coordinate reference system %1 taken from your input.").arg(crs.m_name), false);
	updateGeoreferenceControls();
}


void ImportDXFDialog::updateGeoreferenceControls() {
	bool georeference = m_ui->checkBoxGeoreference->isChecked();

	// The CRS field stays editable even with georeferencing switched off - a DXF without a .prj file
	// and without an AcDbGeoData object can only be placed if the user supplies the CRS here.

	// georeferencing dictates the placement, the centering options would fight it
	m_ui->checkBoxMove->setEnabled(!georeference);
	m_ui->checkBoxCustomOrigin->setEnabled(!georeference && m_ui->checkBoxMove->isChecked());
	bool customOrigin = !georeference && m_ui->checkBoxCustomOrigin->isChecked();
	m_ui->labelX->setEnabled(customOrigin);
	m_ui->labelY->setEnabled(customOrigin);
	m_ui->lineEditCustomCenterX->setEnabled(customOrigin);
	m_ui->lineEditCustomCenterY->setEnabled(customOrigin);

	QString tooltip;
	if (georeference)
		tooltip = tr("Disabled, the drawing is placed through its coordinate reference system.");
	m_ui->checkBoxMove->setToolTip(tooltip);
	m_ui->checkBoxCustomOrigin->setToolTip(tooltip);
}


void ImportDXFDialog::setGeoreferenceInfo(const QString & text, bool warning) {
	m_ui->labelGeoreferenceInfo->setMode(warning ? QtExt::SmartLabel::SM_Warning : QtExt::SmartLabel::SM_Info);
	m_ui->labelGeoreferenceInfo->setText(text);
	m_ui->labelGeoreferenceInfo->setVisible(!text.isEmpty());
	updateDialogHeight();
}


void ImportDXFDialog::showEvent(QShowEvent * event) {
	QDialog::showEvent(event);
	// Before the dialog is up, the top level layout does not report a width-dependent height yet, so
	// the info text set during file detection would be cut off. Measure again now.
	updateDialogHeight();
}


int ImportDXFDialog::contentHeightFor(int w) const {
	// The info label wraps its text, so its height depends on the width. sizeHint() does not know the
	// width, only the layout does - asking it is what keeps a long message from being cut off.
	const QLayout * l = layout();
	int h = (l != nullptr && l->hasHeightForWidth()) ? l->heightForWidth(w) : sizeHint().height();
	return std::max(h, minimumSizeHint().height());
}


void ImportDXFDialog::updateDialogHeight() {
	QLayout * l = layout();
	if (l == nullptr)
		return;
	l->activate();

	int w = width(); // keep the current width, only the height changed
	int h = contentHeightFor(w);

	// Snap to the height the content needs, but leave the dialog resizable - the log window in
	// detailed mode is of little use in a window the user cannot enlarge.
	setMinimumHeight(h);
	setMaximumHeight(QWIDGETSIZE_MAX);
	resize(w, h);
}


void ImportDXFDialog::resizeEvent(QResizeEvent * event) {
	QDialog::resizeEvent(event);
	// A narrower dialog makes the wrapping info label taller, so the lower bound has to follow the
	// width - otherwise the text is clipped once the user drags the dialog narrow.
	int h = contentHeightFor(width());
	if (h != minimumHeight())
		setMinimumHeight(h);
}


void ImportDXFDialog::detectGeoreferencing() {
	m_coordinateSystem = Georeferencing::CoordinateSystem();
	m_designTransform = Georeferencing::DesignTransform();
	m_georeferenced = false;

	m_coordinateSystem = Georeferencing::detectCoordinateSystem(m_filePath, m_designTransform);

	QString projectInfo;
	if (m_haveProjectOrigin)
		projectInfo = tr(" The drawing is placed relative to the world coordinate origin of the project in %1.")
					  .arg(Georeferencing::utmName(m_worldUtmZone, m_worldNorth));

	if (!m_coordinateSystem.isValid()) {
		m_ui->checkBoxGeoreference->setChecked(false);
		m_ui->lineEditCRS->clear();
		setGeoreferenceInfo(tr("No coordinate reference system found in the DXF file - neither a '.prj' file "
							   "next to it nor an AcDbGeoData object. Enter the system above, for example "
							   "'EPSG:25832', to place the drawing at its real world position."), false);
	}
	else {
		m_ui->checkBoxGeoreference->setChecked(true);
		m_ui->lineEditCRS->setText(m_coordinateSystem.m_name);
		if (m_designTransform.m_fromGeoData)
			setGeoreferenceInfo(tr("Coordinate reference system %1 read from the %2, including the placement "
								   "of the drawing.%3")
								.arg(m_coordinateSystem.m_name).arg(m_coordinateSystem.m_source).arg(projectInfo), false);
		else
			setGeoreferenceInfo(tr("Coordinate reference system %1 read from the %2.%3")
								.arg(m_coordinateSystem.m_name).arg(m_coordinateSystem.m_source).arg(projectInfo), false);
	}

	updateGeoreferenceControls();
}


IBKMK::Vector2D ImportDXFDialog::referencePoint(const Drawing & drawing) {
	double minX =  std::numeric_limits<double>::max();
	double minY =  std::numeric_limits<double>::max();
	double maxX = -std::numeric_limits<double>::max();
	double maxY = -std::numeric_limits<double>::max();

	auto addPoint = [&](const IBKMK::Vector2D & p) {
		minX = std::min(minX, p.m_x);
		minY = std::min(minY, p.m_y);
		maxX = std::max(maxX, p.m_x);
		maxY = std::max(maxY, p.m_y);
	};

	// objects that belong to a block are stored in block local coordinates and must be skipped
	for (const Drawing::Point & o : drawing.m_points)
		if (o.m_block == nullptr) addPoint(o.m_point);
	for (const Drawing::Line & o : drawing.m_lines)
		if (o.m_block == nullptr) { addPoint(o.m_point1); addPoint(o.m_point2); }
	for (const Drawing::PolyLine & o : drawing.m_polylines)
		if (o.m_block == nullptr) for (const IBKMK::Vector2D & p : o.m_polyline) addPoint(p);
	for (const Drawing::Circle & o : drawing.m_circles)
		if (o.m_block == nullptr) addPoint(o.m_center);
	for (const Drawing::Arc & o : drawing.m_arcs)
		if (o.m_block == nullptr) addPoint(o.m_center);
	for (const Drawing::Ellipse & o : drawing.m_ellipses)
		if (o.m_block == nullptr) addPoint(o.m_center);
	for (const Drawing::Solid & o : drawing.m_solids)
		if (o.m_block == nullptr) { addPoint(o.m_point1); addPoint(o.m_point2);
									addPoint(o.m_point3); addPoint(o.m_point4); }
	for (const Drawing::Text & o : drawing.m_texts)
		if (o.m_block == nullptr) addPoint(o.m_basePoint);
	for (const Drawing::Insert & o : drawing.m_inserts)
		addPoint(o.m_insertionPoint);

	if (minX > maxX)
		return IBKMK::Vector2D(0,0); // drawing without geometry

	return IBKMK::Vector2D(0.5*(minX + maxX), 0.5*(minY + maxY));
}


namespace {

/*! Key the last coordinate reference system the user confirmed is stored under. */
const char * const LAST_CRS_SETTING = "Georeferencing/lastCoordinateSystem";

/*! True if the coordinates have the magnitude of a UTM easting/northing pair. */
bool looksLikeUtm(const IBKMK::Vector2D & p) {
	return (p.m_x > 100000 && p.m_x < 1000000 && p.m_y > 1000000 && p.m_y < 10000000);
}

/*! Returns the Gauss-Krueger zone encoded in the easting, or -1 if the coordinates do not have that
	shape. A Gauss-Krueger easting is  zone*1e6 + 500000 +- a few hundred kilometers.
*/
int gaussKruegerZone(const IBKMK::Vector2D & p) {
	if (p.m_y < 4000000 || p.m_y > 7000000)
		return -1;
	int zone = (int)std::floor(p.m_x/1000000.0);
	if (zone < 2 || zone > 5)
		return -1;
	double easting = p.m_x - zone*1000000.0;
	if (easting < 300000 || easting > 700000)
		return -1;
	return zone;
}

} // namespace


bool ImportDXFDialog::inferCoordinateSystem(QString & log) {
	// The heuristics below judge the magnitude of map coordinates, so they need meters. Without an
	// AcDbGeoData object the drawing coordinates are the CRS coordinates, scaled by the drawing unit -
	// this is exactly what applyGeoreferencing() feeds into Georeferencing::drawingToCRS().
	IBKMK::Vector2D ref = referencePoint(m_drawing) * m_drawing.m_scalingFactor;

	// The system the user confirmed last. Where we know the zone but not the datum, this fills that gap:
	// EPSG:25832 and EPSG:32632 are the same zone but different datums, about a meter apart.
	QSettings settings("VICUS", "DXFImportPlugin");
	QString lastCrsText = settings.value(LAST_CRS_SETTING).toString();
	Georeferencing::CoordinateSystem lastCrs;
	bool lastNorth = true;
	int lastZone = -1;
	if (!lastCrsText.isEmpty()) {
		lastCrs = Georeferencing::fromUserInput(lastCrsText);
		if (lastCrs.isValid())
			lastZone = Georeferencing::utmZone(lastCrs, lastNorth);
	}

	// Returns the UTM system of the given zone, preferring the last confirmed system when it covers
	// exactly that zone.
	auto systemForZone = [&](int zone, bool north) {
		if (lastZone == zone && lastNorth == north)
			return lastCrs;
		return Georeferencing::utmSystem(zone, north);
	};

	Georeferencing::CoordinateSystem crs;
	QString source;
	bool confident = false;

	// 1) the DXF header names the site of the drawing - that fixes the zone
	if (m_dxfLatitude < UNSET_GEO_COORDINATE && m_dxfLongitude < UNSET_GEO_COORDINATE && looksLikeUtm(ref)) {
		int zone = (int)std::floor((m_dxfLongitude + 180.0)/6.0) + 1;
		crs = systemForZone(zone, m_dxfLatitude >= 0);
		source = tr("the geographic location stored in the DXF header");
		confident = true;
	}
	// 2) the project already works in a UTM zone, so a UTM drawing is in that zone
	else if (m_haveProjectOrigin && looksLikeUtm(ref)) {
		crs = systemForZone(m_worldUtmZone, m_worldNorth);
		source = tr("the UTM zone of the project");
		confident = true;
	}
	// 3) a Gauss-Krueger easting carries its zone, but not its datum - DHDN is the common case and
	//    picking the wrong datum displaces the drawing by about a hundred meters, so ask
	else if (gaussKruegerZone(ref) > 0) {
		int zone = gaussKruegerZone(ref);
		crs = Georeferencing::fromUserInput(QString("EPSG:%1").arg(31464 + zone));
		source = tr("the Gauss-Krueger zone %1 of the easting, assuming the DHDN datum").arg(zone);
	}
	// 4) fall back to what the user confirmed the last time - usually the same region
	else if (looksLikeUtm(ref) && lastCrs.isValid()) {
		crs = lastCrs;
		source = tr("the coordinate reference system you used last");
	}

	if (!crs.isValid())
		return false;

	m_coordinateSystem = crs;
	m_ui->lineEditCRS->setText(crs.m_name);

	// name the spot the drawing would end up at, so that a wrong guess is easy to spot
	QString position;
	double lon = 0, lat = 0;
	if (Georeferencing::toGeographic(crs, ref, lon, lat))
		position = tr(" The drawing then sits at %L1\u00b0 %2 / %L3\u00b0 %4.")
				   .arg(std::fabs(lat), 0, 'f', 4).arg(lat >= 0 ? tr("N") : tr("S"))
				   .arg(std::fabs(lon), 0, 'f', 4).arg(lon >= 0 ? tr("E") : tr("W"));

	if (confident) {
		m_ui->checkBoxGeoreference->setChecked(true);
		setGeoreferenceInfo(tr("Coordinate reference system %1 derived from %2.%3")
							.arg(crs.m_name).arg(source).arg(position), false);
		log += QString("Coordinate reference system %1 derived from %2.\n")
			   .arg(crs.m_name).arg(source);
	}
	else {
		// a guess must not be applied behind the user's back
		setGeoreferenceInfo(tr("The coordinates suggest %1, derived from %2.%3 Please check it and switch "
							   "georeferencing on, then convert again.")
							.arg(crs.m_name).arg(source).arg(position), true);
		log += QString("Coordinate reference system %1 suggested from %2, waiting for confirmation.\n")
			   .arg(crs.m_name).arg(source);
	}

	updateGeoreferenceControls();
	return true;
}


void ImportDXFDialog::warnIfFarFromOrigin(QString & log) {
	// A drawing given in projected map coordinates (UTM, Gauss-Krueger, ...) ends up millions of
	// meters away from the project origin when it is imported unreferenced - that looks like an
	// empty scene and is easy to mistake for a broken import, so point it out.
	const double FAR_FROM_ORIGIN = 10000; // no local CAD drawing sits 10 km from its own origin

	IBKMK::Vector2D ref = referencePoint(m_drawing);
	double refX = std::fabs(ref.m_x * m_drawing.m_scalingFactor);
	double refY = std::fabs(ref.m_y * m_drawing.m_scalingFactor);
	if (refX <= FAR_FROM_ORIGIN && refY <= FAR_FROM_ORIGIN)
		return;

	setGeoreferenceInfo(tr("The drawing sits at %L1 / %L2, which looks like projected map coordinates. "
						   "Enter its coordinate reference system above to place it correctly - otherwise "
						   "it ends up that far from the project origin and you will not see it.")
						.arg(refX, 0, 'f', 0).arg(refY, 0, 'f', 0), true);
	log += QString("Drawing center at %1 / %2 looks like projected map coordinates, "
				   "but no coordinate reference system was given.\n")
		   .arg(refX, 0, 'f', 0).arg(refY, 0, 'f', 0);
}


bool ImportDXFDialog::applyGeoreferencing(QString & log) {
	QString crsText = m_ui->lineEditCRS->text().trimmed();

	// what the user typed wins over what was detected
	Georeferencing::CoordinateSystem crs = m_coordinateSystem;
	if (crsText != m_coordinateSystem.m_name)
		crs = Georeferencing::fromUserInput(crsText);

	if (!crs.isValid()) {
		setGeoreferenceInfo(tr("Unknown coordinate reference system '%1', the drawing is imported without "
							   "georeferencing.").arg(crsText), true);
		log += QString("Georeferencing skipped: unknown coordinate reference system '%1'.\n").arg(crsText);
		return false;
	}

	// without an AcDbGeoData object the drawing coordinates are CRS coordinates already and only the
	// drawing unit has to be converted to meters
	Georeferencing::DesignTransform design = m_designTransform;
	if (!design.m_fromGeoData)
		design.m_scale = m_drawing.m_scalingFactor;

	IBKMK::Vector2D refPoint = referencePoint(m_drawing);

	int utmZone = m_worldUtmZone;
	bool north = m_worldNorth;
	if (!m_haveProjectOrigin) {
		utmZone = Georeferencing::utmZoneForPoint(crs, Georeferencing::drawingToCRS(design, refPoint), north);
		if (utmZone < 1) {
			setGeoreferenceInfo(tr("Cannot determine the UTM zone of the drawing, the drawing is imported "
								   "without georeferencing."), true);
			log += "Georeferencing skipped: cannot determine the UTM zone of the drawing.\n";
			return false;
		}
	}

	Georeferencing::Placement placement;
	QString errmsg;
	if (!Georeferencing::computePlacement(crs, design, utmZone, north, refPoint, placement, errmsg)) {
		setGeoreferenceInfo(errmsg, true);
		log += QString("Georeferencing skipped: %1\n").arg(errmsg);
		return false;
	}

	if (!m_haveProjectOrigin) {
		// the world coordinate origin keeps the local coordinates small, put it at the drawing center
		m_worldOrigin = IBKMK::Vector3D(std::floor(placement.m_referenceUtm.m_x),
										std::floor(placement.m_referenceUtm.m_y), 0);
		m_worldUtmZone = utmZone;
		m_worldNorth = north;
	}

	double rotationInDeg = placement.m_rotation/IBK::DEG2RAD;

	m_drawing.m_scalingFactor = placement.m_scale;
	m_drawing.m_rotationMatrix = RotationMatrix(QQuaternion::fromAxisAndAngle(0, 0, 1, (float)rotationInDeg));
	m_drawing.m_offset = IBKMK::Vector3D(placement.m_translation.m_x - m_worldOrigin.m_x,
										 placement.m_translation.m_y - m_worldOrigin.m_y, 0);

	setGeoreferenceInfo(tr("Drawing placed in %1 from %2. Rotation %L3 \u00b0, scaling factor %L4.")
						.arg(Georeferencing::utmName(m_worldUtmZone, m_worldNorth))
						.arg(crs.m_name).arg(rotationInDeg, 0, 'f', 4).arg(placement.m_scale), false);

	log += QString("Georeferenced from %1 to %2.\n").arg(crs.m_name)
		   .arg(Georeferencing::utmName(m_worldUtmZone, m_worldNorth));
	log += QString("World coordinate origin - X: %1 Y: %2\n").arg(m_worldOrigin.m_x, 0, 'f', 3)
		   .arg(m_worldOrigin.m_y, 0, 'f', 3);
	log += QString("Rotation: %1 deg, scaling factor: %2\n").arg(rotationInDeg, 0, 'f', 4).arg(placement.m_scale);
	// diagnostics of the linearization - a grid scale far from 1 or a large convergence means the
	// drawing is far from the central meridian of the target zone
	log += QString("Grid scale: %1, meridian convergence: %2 deg\n")
		   .arg(placement.m_gridScale, 0, 'f', 8)
		   .arg(placement.m_convergence/IBK::DEG2RAD, 0, 'f', 4);
	log += QString("---------------------------------------------------------\n");

	// remember it, the next drawing is usually from the same region
	QSettings settings("VICUS", "DXFImportPlugin");
	settings.setValue(LAST_CRS_SETTING, crs.m_name);

	return true;
}


void ImportDXFDialog::updateImportButtonEnabledState() {
	bool valid = true;
	if (m_ui->checkBoxCustomOrigin->isChecked())
		valid = m_ui->lineEditCustomCenterX->isValid() && m_ui->lineEditCustomCenterY->isValid();
	// in simple mode the import button converts itself, in detailed mode the conversion must be
	// up to date - otherwise the drawing would be imported with a placement the dialog no longer shows
	m_ui->pushButtonImport->setEnabled(valid && (!m_detailedMode || m_converted));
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

	DRW_InterfaceImpl drwIntImpl(&drawing, &m_dxfScalingFactor, &m_dxfScalingUnit,
								 &m_dxfLatitude, &m_dxfLongitude, m_nextId);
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

	// paper space (layout sheets with frames, title blocks, viewports) is not part of the model
	unsigned int removed = drawing.removePaperSpaceObjects();
	if (removed > 0)
		IBK::IBK_Message(IBK::FormatString("%1 paper space object(s) (layout sheets) were not imported.").arg(removed),
						 IBK::MSG_PROGRESS, FUNC_ID);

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
	// the unit is the scaling factor, and georeferencing places the drawing through it
	invalidateConversion();
}


DRW_InterfaceImpl::DRW_InterfaceImpl(Drawing *drawing, double *dxfScalingFactor,
									 std::string *dxfScalingUnit, double *dxfLatitude, double *dxfLongitude,
									 unsigned int &nextId) :
	m_drawing(drawing),
	m_nextId(&nextId),
	m_dxfScalingFactor(dxfScalingFactor),
	m_dxfScalingUnit(dxfScalingUnit),
	m_dxfLatitude(dxfLatitude),
	m_dxfLongitude(dxfLongitude)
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

	// AutoCAD stores the site of the drawing here. A drawing that was never located carries the
	// AutoCAD default (San Francisco), which tells us nothing.
	const double DEFAULT_LATITUDE = 37.795;
	const double DEFAULT_LONGITUDE = -122.394;

	// DRW_Variant::content is a union, the active member depends on the group code the reader saw -
	// reading the wrong one yields a reinterpreted pointer, so check the type first
	auto readDouble = [&](const char * name, double * target) {
		if (target == nullptr)
			return;
		auto it = data->vars.find(name);
		if (it == data->vars.end() || it->second == nullptr)
			return;
		if (it->second->type() != DRW_Variant::DOUBLE)
			return;
		*target = it->second->content.d;
	};
	readDouble("$LATITUDE", m_dxfLatitude);
	readDouble("$LONGITUDE", m_dxfLongitude);

	// A location we cannot trust is worse than none: inferCoordinateSystem() applies a system derived
	// from it without asking, so anything but a plausible site must fall back to "unset" here.
	if (m_dxfLatitude != nullptr && m_dxfLongitude != nullptr) {
		bool haveBoth     = *m_dxfLatitude < UNSET_GEO_COORDINATE && *m_dxfLongitude < UNSET_GEO_COORDINATE;
		bool inRange      = std::fabs(*m_dxfLatitude) <= 90 && std::fabs(*m_dxfLongitude) <= 180;
		// (0,0) is in the Gulf of Guinea - in practice it means the variable was never set
		bool nullIsland   = IBK::near_zero(*m_dxfLatitude) && IBK::near_zero(*m_dxfLongitude);
		bool autoCadSite  = IBK::near_equal(*m_dxfLatitude, DEFAULT_LATITUDE) &&
							IBK::near_equal(*m_dxfLongitude, DEFAULT_LONGITUDE);

		if (!haveBoth || !inRange || nullIsland || autoCadSite) {
			*m_dxfLatitude = UNSET_GEO_COORDINATE;
			*m_dxfLongitude = UNSET_GEO_COORDINATE;
		}
	}

	auto itUnits = data->vars.find("$INSUNITS");
	if (itUnits == data->vars.end() || itUnits->second == nullptr)
		return;

	DRW_Variant *var = itUnits->second;
	if (var->type() != DRW_Variant::INTEGER)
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


void DRW_InterfaceImpl::addTextStyle(const DRW_Textstyle& data){
	// Map the font file of the style to a font family. Only used for measuring text widths
	// (MTEXT word wrapping and alignment), rendering in VICUS always uses Arial.
	struct FontFileInfo {
		const char *	m_file;
		const char *	m_family;
		bool			m_bold;
		bool			m_italic;
	};
	static const FontFileInfo FONT_FILES[] = {
		{"arial",	"Arial",			false, false},
		{"arialbd",	"Arial",			true,  false},
		{"ariali",	"Arial",			false, true},
		{"arialbi",	"Arial",			true,  true},
		{"arialn",	"Arial Narrow",		false, false},
		{"arialnb",	"Arial Narrow",		true,  false},
		{"arialni",	"Arial Narrow",		false, true},
		{"arialnbi","Arial Narrow",		true,  true},
		{"ariblk",	"Arial Black",		false, false},
		{"calibri",	"Calibri",			false, false},
		{"times",	"Times New Roman",	false, false},
		{"cour",	"Courier New",		false, false},
		{"verdana",	"Verdana",			false, false},
		{"tahoma",	"Tahoma",			false, false},
		{"segoeui",	"Segoe UI",			false, false},
		{"isocpeur","ISOCPEUR",			false, false},
	};

	TextStyleFont style;
	QString fontFile = QFileInfo(QString::fromStdString(data.font)).completeBaseName().toLower();
	for (const FontFileInfo &info : FONT_FILES) {
		if (fontFile == info.m_file) {
			style.m_family = info.m_family;
			style.m_bold = info.m_bold;
			style.m_italic = info.m_italic;
			break;
		}
	}
	if (data.width > 0)
		style.m_widthFactor = data.width;
	m_textStyles[QString::fromStdString(data.name).toLower().toStdString()] = style;
}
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

	newPoint.m_paperSpace = inPaperSpace(data);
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

	newLine.m_paperSpace = inPaperSpace(data);
	m_drawing->m_lines.push_back(newLine);
}

void DRW_InterfaceImpl::addRay(const DRW_Ray& /*data*/){}
void DRW_InterfaceImpl::addXline(const DRW_Xline& /*data*/){}
/*! Converts coordinates of DXF entities defined in their object coordinate system (OCS) to world
	coordinates (WCS), using the arbitrary axis algorithm of the DXF reference. The OCS is given by the
	extrusion direction of the entity. CIRCLE, ARC, LWPOLYLINE, 2D POLYLINE, SOLID, TEXT and INSERT use
	the OCS; mirrored objects have the extrusion direction (0,0,-1), i.e. OCS x is the negative world x.
	Only x and y of the world coordinates are used (2D drawing).
*/
class OcsTransform {
public:
	explicit OcsTransform(const DRW_Coord &extrusion) {
		IBKMK::Vector3D n(extrusion.x, extrusion.y, extrusion.z);
		double len = n.magnitude();
		if (len < 1e-12 || (std::fabs(n.m_x) < 1e-12 && std::fabs(n.m_y) < 1e-12 && n.m_z > 0)) {
			m_identity = true;
			return;
		}
		n /= len;
		// arbitrary axis algorithm
		if (std::fabs(n.m_x) < 1.0/64 && std::fabs(n.m_y) < 1.0/64)
			m_ax = IBKMK::Vector3D(0, 1, 0).crossProduct(n);
		else
			m_ax = IBKMK::Vector3D(0, 0, 1).crossProduct(n);
		m_ax.normalize();
		m_ay = n.crossProduct(m_ax);
		m_ay.normalize();
		m_n = n;
	}

	/*! World x,y of an OCS point. */
	IBKMK::Vector2D point(double x, double y, double z = 0) const {
		if (m_identity)
			return IBKMK::Vector2D(x, y);
		return IBKMK::Vector2D(m_ax.m_x*x + m_ay.m_x*y + m_n.m_x*z,
							   m_ax.m_y*x + m_ay.m_y*y + m_n.m_y*z);
	}

	/*! World angle (in rad) of an OCS direction given by its angle (in rad). */
	double angle(double a) const {
		if (m_identity)
			return a;
		IBKMK::Vector2D d = point(std::cos(a), std::sin(a));
		return std::atan2(d.m_y, d.m_x);
	}

	/*! True, if the OCS appears mirrored in the world x-y plane (e.g. extrusion (0,0,-1)). */
	bool mirrored() const {
		return !m_identity && (m_ax.m_x*m_ay.m_y - m_ax.m_y*m_ay.m_x) < 0;
	}

private:
	bool			m_identity = false;
	IBKMK::Vector3D	m_ax;
	IBKMK::Vector3D	m_ay;
	IBKMK::Vector3D	m_n;
};


/*! Appends the points of a polyline segment from p1 to p2 to points (p2 itself is not appended).
	A segment with bulge != 0 is a circular arc: bulge = tan(included angle / 4), positive for
	counter-clockwise. Arcs are approximated by line segments (about one per 10 degrees).
	Coordinates are OCS coordinates of the polyline.
*/
static void appendPolylineSegment(const IBKMK::Vector2D &p1, const IBKMK::Vector2D &p2, double bulge,
								  std::vector<IBKMK::Vector2D> &points)
{
	points.push_back(p1);
	if (std::fabs(bulge) < 1e-9)
		return;
	double dx = p2.m_x - p1.m_x;
	double dy = p2.m_y - p1.m_y;
	double chord = std::sqrt(dx*dx + dy*dy);
	if (chord < 1e-12)
		return;
	double theta = 4*std::atan(bulge); // included angle, signed
	double radius = std::fabs(chord / (2*std::sin(theta/2)));
	// center lies on the perpendicular bisector, left of p1->p2 for counter-clockwise arcs < 180 deg
	double h = 0.5*chord / std::tan(theta/2);
	IBKMK::Vector2D center(0.5*(p1.m_x + p2.m_x) - dy/chord*h, 0.5*(p1.m_y + p2.m_y) + dx/chord*h);
	double startAngle = std::atan2(p1.m_y - center.m_y, p1.m_x - center.m_x);
	int segments = std::max(2, (int)std::ceil(std::fabs(theta) / (10*IBK::DEG2RAD)));
	for (int k = 1; k < segments; ++k) {
		double a = startAngle + theta*k/segments;
		points.push_back(IBKMK::Vector2D(center.m_x + radius*std::cos(a), center.m_y + radius*std::sin(a)));
	}
}


/*! Converts polyline vertices (OCS coordinates and bulges) into points; arc segments are
	approximated by line segments. For closed polylines the closing segment is included, but the
	first point is not appended again. */
static std::vector<IBKMK::Vector2D> polylinePoints(const std::vector<IBKMK::Vector2D> &vertices,
												  const std::vector<double> &bulges, bool closed)
{
	std::vector<IBKMK::Vector2D> points;
	for (size_t i = 0; i < vertices.size(); ++i) {
		if (i + 1 < vertices.size())
			appendPolylineSegment(vertices[i], vertices[i+1], bulges[i], points);
		else if (closed && vertices.size() > 1)
			appendPolylineSegment(vertices[i], vertices[0], bulges[i], points);
		else
			points.push_back(vertices[i]);
	}
	return points;
}


void DRW_InterfaceImpl::addArc(const DRW_Arc& data){


	Drawing::Arc newArc;
	newArc.m_zPosition = m_drawing->m_zCounter;
	m_drawing->m_zCounter++;

	// create new arc, insert into vector m_arcs from drawing
	newArc.m_radius = data.radious;
	// center and angles are given in the OCS; mirrored arcs run in the opposite direction
	OcsTransform ocs(data.extPoint);
	if (ocs.mirrored()) {
		newArc.m_startAngle = ocs.angle(data.endangle);
		newArc.m_endAngle = ocs.angle(data.staangle);
	}
	else {
		newArc.m_startAngle = ocs.angle(data.staangle);
		newArc.m_endAngle = ocs.angle(data.endangle);
	}
	newArc.m_center = ocs.point(data.basePoint.x, data.basePoint.y, data.basePoint.z);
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

	newArc.m_paperSpace = inPaperSpace(data);
	m_drawing->m_arcs.push_back(newArc);
}


void DRW_InterfaceImpl::addCircle(const DRW_Circle& data){


	Drawing::Circle newCircle;
	newCircle.m_zPosition = m_drawing->m_zCounter;
	m_drawing->m_zCounter++;

	newCircle.m_center = OcsTransform(data.extPoint).point(data.basePoint.x, data.basePoint.y, data.basePoint.z);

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

	newCircle.m_paperSpace = inPaperSpace(data);
	m_drawing->m_circles.push_back(newCircle);
}


void DRW_InterfaceImpl::addEllipse(const DRW_Ellipse& data){


	Drawing::Ellipse newEllipse;
	newEllipse.m_zPosition = m_drawing->m_zCounter;
	m_drawing->m_zCounter++;

	newEllipse.m_center = IBKMK::Vector2D(data.basePoint.x, data.basePoint.y);
	newEllipse.m_majorAxis = IBKMK::Vector2D(data.secPoint.x, data.secPoint.y);
	newEllipse.m_ratio = data.ratio;
	// center and major axis are given in world coordinates, but the minor axis is extrusion x major axis:
	// for mirrored ellipses (extrusion (0,0,-1)) the parameter runs clockwise
	if (OcsTransform(data.extPoint).mirrored()) {
		newEllipse.m_startAngle = 2*IBK::PI - data.endparam;
		newEllipse.m_endAngle = 2*IBK::PI - data.staparam;
	}
	else {
		newEllipse.m_startAngle = data.staparam;
		newEllipse.m_endAngle = data.endparam;
	}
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

	newEllipse.m_paperSpace = inPaperSpace(data);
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
	// vertices in OCS coordinates, segments with bulge are arcs
	const bool closed = (data.flags & 1) != 0;
	std::vector<IBKMK::Vector2D> vertices;
	std::vector<double> bulges;
	for (size_t i = 0; i < data.vertlist.size(); i++) {
		vertices.push_back(IBKMK::Vector2D(data.vertlist[i]->x, data.vertlist[i]->y));
		bulges.push_back(data.vertlist[i]->bulge);
	}
	OcsTransform ocs(data.extPoint);
	for (const IBKMK::Vector2D &p : polylinePoints(vertices, bulges, closed))
		newPolyline.m_polyline.push_back(ocs.point(p.m_x, p.m_y, data.elevation));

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

	newPolyline.m_endConnected = closed;

	// insert vector into m_lines[data.layer] vector
	newPolyline.m_paperSpace = inPaperSpace(data);
	m_drawing->m_polylines.push_back(newPolyline);
}


void DRW_InterfaceImpl::addPolyline(const DRW_Polyline& data){
	// point chains to create polylines from (in world x,y)
	std::vector<std::vector<IBKMK::Vector2D> > chains;
	std::vector<bool> chainClosed;

	auto vertexPoint = [&data](std::size_t i) {
		return IBKMK::Vector2D(data.vertlist[i]->basePoint.x, data.vertlist[i]->basePoint.y);
	};

	if (data.flags & 64) {
		// polyface mesh: vertices (flag 64) followed by face records with 1-based vertex indices;
		// a negative index marks an invisible edge, all edges are drawn nevertheless
		std::vector<IBKMK::Vector2D> positions;
		std::set<std::pair<int,int> > edges;
		for (std::size_t i = 0; i < data.vertlist.size(); ++i) {
			const DRW_Vertex &v = *data.vertlist[i];
			if (v.flags & 64) {
				positions.push_back(vertexPoint(i));
				continue;
			}
			int idx[4] = { v.vindex1, v.vindex2, v.vindex3, v.vindex4 };
			int n = 0;
			while (n < 4 && idx[n] != 0)
				++n;
			for (int k = 0; k < n; ++k) {
				int from = idx[k];
				int to = idx[(k + 1) % n];
				if (n < 2)
					continue;
				int i1 = std::abs(from) - 1;
				int i2 = std::abs(to) - 1;
				if (i1 == i2)
					continue;
				edges.insert(std::make_pair(std::min(i1, i2), std::max(i1, i2)));
			}
		}
		for (const std::pair<int,int> &edge : edges) {
			if (edge.first >= (int)positions.size() || edge.second >= (int)positions.size())
				continue;
			chains.push_back({ positions[edge.first], positions[edge.second] });
			chainClosed.push_back(false);
		}
	}
	else if (data.flags & 16) {
		// polygon mesh: M x N grid of vertices (codes 71, 72), flags 1 / 32: closed in M / N direction
		int m = data.vertexcount;
		int n = data.facecount;
		if (m > 0 && n > 0 && (std::size_t)(m*n) <= data.vertlist.size()) {
			for (int i = 0; i < m; ++i) {
				std::vector<IBKMK::Vector2D> row;
				for (int j = 0; j < n; ++j)
					row.push_back(vertexPoint((std::size_t)(i*n + j)));
				chains.push_back(row);
				chainClosed.push_back((data.flags & 32) != 0);
			}
			for (int j = 0; j < n; ++j) {
				std::vector<IBKMK::Vector2D> column;
				for (int i = 0; i < m; ++i)
					column.push_back(vertexPoint((std::size_t)(i*n + j)));
				chains.push_back(column);
				chainClosed.push_back((data.flags & 1) != 0);
			}
		}
	}
	else {
		// 2D polylines are defined in the OCS (with bulges), 3D polylines (flag 8) in world coordinates
		DRW_Coord extrusion = data.extPoint;
		if (data.flags & 8)
			extrusion = DRW_Coord(0, 0, 1);
		OcsTransform ocs(extrusion);
		const bool closed = (data.flags & 1) != 0;
		std::vector<IBKMK::Vector2D> vertices;
		std::vector<double> bulges;
		for (std::size_t i = 0; i < data.vertlist.size(); ++i) {
			vertices.push_back(vertexPoint(i));
			bulges.push_back((data.flags & 8) ? 0.0 : data.vertlist[i]->bulge);
		}
		std::vector<IBKMK::Vector2D> points;
		for (const IBKMK::Vector2D &p : polylinePoints(vertices, bulges, closed))
			points.push_back(ocs.point(p.m_x, p.m_y, data.basePoint.z));
		chains.push_back(points);
		chainClosed.push_back(closed);
	}

	for (std::size_t c = 0; c < chains.size(); ++c) {
		Drawing::PolyLine newPolyline;
		newPolyline.m_zPosition = m_drawing->m_zCounter;
		m_drawing->m_zCounter++;
		newPolyline.m_polyline = chains[c];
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

		newPolyline.m_endConnected = chainClosed[c];
		newPolyline.m_paperSpace = inPaperSpace(data);
		m_drawing->m_polylines.push_back(newPolyline);
	}
}
void DRW_InterfaceImpl::addSpline(const DRW_Spline* /*data*/){}
void DRW_InterfaceImpl::addKnot(const DRW_Entity & /*data*/){}

void DRW_InterfaceImpl::addInsert(const DRW_Insert& data){

	if (data.name.empty())
		return;

	Drawing::Insert newInsert;
	newInsert.m_currentBlockName = QString::fromStdString(data.name);

	// insertion point and rotation are given in the OCS. A mirrored OCS (extrusion (0,0,-1)) mirrors
	// the block: OCS x = -world x, i.e. Mirror_x * R(a) = R(pi - a) * Mirror_y
	OcsTransform ocs(data.extPoint);
	newInsert.m_angle = ocs.angle(data.angle);

	newInsert.m_xScale = data.xscale;
	newInsert.m_yScale = ocs.mirrored() ? -data.yscale : data.yscale;
	newInsert.m_zScale = data.zscale;

	newInsert.m_insertionPoint = ocs.point(data.basePoint.x, data.basePoint.y, data.basePoint.z);
	newInsert.m_layerName = QString::fromStdString(data.layer);
	if (m_activeBlock != nullptr) {
		newInsert.m_parentBlockName = m_activeBlock->m_name;
		// newInsert.m_insertionPoint -= m_activeBlock->m_basePoint;
	}

	newInsert.m_paperSpace = inPaperSpace(data);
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

	OcsTransform ocs(data.extPoint);
	newSolid.m_point1 = ocs.point(data.basePoint.x, data.basePoint.y, data.basePoint.z);
	newSolid.m_point2 = ocs.point(data.secPoint.x, data.secPoint.y, data.basePoint.z);
	newSolid.m_point3 = ocs.point(data.fourPoint.x, data.fourPoint.y, data.basePoint.z);
	newSolid.m_point4 = ocs.point(data.thirdPoint.x, data.thirdPoint.y, data.basePoint.z);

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

	newSolid.m_paperSpace = inPaperSpace(data);
	m_drawing->m_solids.push_back(newSolid);

}


/*! Replaces the digits of every match of re (in capture group 1) by the given UTF-8 digit glyphs
	(superscript or subscript digits). The whole match is replaced. */
static std::string replaceDigits(const std::string &str, const std::regex &re, const char * const digits[10]) {
	std::string out;
	std::size_t last = 0;
	for (std::sregex_iterator it(str.begin(), str.end(), re), end; it != end; ++it) {
		out += str.substr(last, (std::size_t)it->position() - last);
		for (char c : (*it)[1].str())
			out += std::isdigit((unsigned char)c) ? std::string(digits[c - '0']) : std::string(1, c);
		last = (std::size_t)(it->position() + it->length());
	}
	out += str.substr(last);
	return out;
}


/*! Replaces the DXF special character codes %%c (Ø), %%d (°), %%p (±), %%% (%) and removes the
	under-/overline toggles %%u, %%o, %%k. Used for TEXT and MTEXT. */
std::string replaceSpecialCharacterCodes(const std::string &str) {
	if (str.find("%%") == std::string::npos)
		return str;
	std::string replaced = str;
	try {
		replaced = std::regex_replace(replaced, std::regex(R"(%%%)"), std::string(1, '\x1B'));
		replaced = std::regex_replace(replaced, std::regex(R"(%%[cC])"), "\xC3\x98");	// Ø
		replaced = std::regex_replace(replaced, std::regex(R"(%%[dD])"), "\xC2\xB0");	// °
		replaced = std::regex_replace(replaced, std::regex(R"(%%[pP])"), "\xC2\xB1");	// ±
		replaced = std::regex_replace(replaced, std::regex(R"(%%[uUoOkK])"), "");
		std::replace(replaced.begin(), replaced.end(), '\x1B', '%');
	}
	catch (const std::exception &ex) {
		IBK::IBK_Message(IBK::FormatString("Could not replace special character codes.\n%1").arg(ex.what()),
						 IBK::MSG_WARNING);
	}
	return replaced;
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

		// 0b) DXF special characters (%%c -> Ø ...)
		replaced = replaceSpecialCharacterCodes(replaced);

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

		// 3) Stacks with only one part (must run before the stacked fractions, otherwise
		//    "\S2^ ;" is converted to "2/ "):
		//    - digits above, e.g. "m\S2^ ;", "2,19\S5;", "\S10^;"  -> superscript digits (m², 2,19⁵)
		//    - digits below, e.g. "E\S^ 10;"                      -> subscript digits (E₁₀)
		//    - other text above or below, e.g. "\S ^ bauzeitlich;" -> the text itself
		{
			static const char * const SUPERSCRIPT_DIGITS[10] = {
				"\xE2\x81\xB0", "\xC2\xB9", "\xC2\xB2", "\xC2\xB3", "\xE2\x81\xB4",
				"\xE2\x81\xB5", "\xE2\x81\xB6", "\xE2\x81\xB7", "\xE2\x81\xB8", "\xE2\x81\xB9"
			};
			static const char * const SUBSCRIPT_DIGITS[10] = {
				"\xE2\x82\x80", "\xE2\x82\x81", "\xE2\x82\x82", "\xE2\x82\x83", "\xE2\x82\x84",
				"\xE2\x82\x85", "\xE2\x82\x86", "\xE2\x82\x87", "\xE2\x82\x88", "\xE2\x82\x89"
			};
			// empty stack (only spaces), e.g. "\S^  ;" -> removed
			replaced = std::regex_replace(replaced, std::regex(R"(\\S[ /#\^]*;)"), "");
			replaced = replaceDigits(replaced, std::regex(R"(\\S *([0-9]+) *\^? *;)"), SUPERSCRIPT_DIGITS);
			replaced = replaceDigits(replaced, std::regex(R"(\\S *\^ *([0-9]+) *;)"), SUBSCRIPT_DIGITS);
			replaced = std::regex_replace(replaced, std::regex(R"(\\S *([^;/#\^]*[^;/#\^ ]) *\^ *;)"), "$1");
			replaced = std::regex_replace(replaced, std::regex(R"(\\S *\^ *([^;]*[^; ]) *;)"), "$1");
		}

		// 4) TRUE stacked fractions: \Snum/den; or \Snum#den; or \Snum^den;
		//    -> "num/den"
		replaced = std::regex_replace(
					replaced,
					std::regex(R"(\\S([^/#\^;]+)[/#\^]([^;]+);)"),
					"$1/$2"
					);

		// 5) Remaining \S...; (stack with only one part, e.g. "\S^ ;" or "\S25;"):
		//    keep the content without the stack separators
		replaced = std::regex_replace(
					replaced,
					std::regex(R"(\\S[/#\^]*([^;/#\^]*)[/#\^]*;)"),
					"$1"
					);

		// 5b) Caret notation of control characters in DXF strings: "^I" is a tab, "^J" a line feed
		//     (after the stacks, "^" is a stack separator there)
		replaced = std::regex_replace(replaced, std::regex(R"(\^I)"), " ");
		replaced = std::regex_replace(replaced, std::regex(R"(\^J)"), keepLineBreaks ? "\n" : " ");

		// 6) Remove stray slash after superscript (e.g. "m²/")
		replaced = std::regex_replace(
					replaced,
					std::regex(R"((\xC2[\xB9\xB2\xB3]|\xE2\x81[\xB0\xB4-\xB9])/)"),
					"$1"
					);

		// 6a) Non-breaking space "\~" -> U+00A0 (not used as line break position when wrapping)
		replaced = std::regex_replace(
					replaced,
					std::regex(R"(\\~)"),
					"\xC2\xA0"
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

		// 10) Collapse repeated spaces (and tabs) to a single space; in multi-line mode they
		//     are kept, they are visible in the CAD program and matter for word wrapping
		if (!keepLineBreaks) {
			replaced = std::regex_replace(
						replaced,
						std::regex(R"([ \t]+)"),
						" "
						);
		}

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




/*! Font attributes of a text run in an MTEXT, as set by inline formatting codes. */
struct MTextRunFormat {
	QString	m_family;					///< Font family from \f, empty if not set (style font)
	bool	m_bold = false;
	bool	m_italic = false;
	double	m_height = 0;				///< Absolute height from \H, 0 if not set (MTEXT height)
	double	m_heightFactor = 1;			///< Relative height from \H...x
	double	m_widthFactor = 0;			///< Width factor from \W, 0 if not set (style width factor)

	bool operator==(const MTextRunFormat &other) const {
		return m_family == other.m_family && m_bold == other.m_bold && m_italic == other.m_italic
				&& m_height == other.m_height && m_heightFactor == other.m_heightFactor
				&& m_widthFactor == other.m_widthFactor;
	}
};

/*! Returns the formatting (font, height, width factor) that applies to most visible characters of
	the raw MTEXT string. Inline codes (\f, \H, \W) are scoped by {...} groups. Used to measure the
	text for word wrapping, e.g. "{\fWingdings;\H1.08x;ç} Richtung Grüna" is measured with the style
	font, "{\fArial|b1;\H0.18;Text}" with bold Arial and height 0.18.
*/
static MTextRunFormat dominantMTextFormat(const std::string &text) {
	std::vector<MTextRunFormat> stack(1);
	std::vector<std::pair<MTextRunFormat, unsigned int> > counts;
	auto countChars = [&counts](const MTextRunFormat &format, unsigned int n) {
		for (std::pair<MTextRunFormat, unsigned int> &c : counts) {
			if (c.first == format) {
				c.second += n;
				return;
			}
		}
		counts.push_back(std::make_pair(format, n));
	};

	std::size_t i = 0;
	while (i < text.size()) {
		char c = text[i];
		if (c == '{') {
			stack.push_back(stack.back());
			++i;
			continue;
		}
		if (c == '}') {
			if (stack.size() > 1)
				stack.pop_back();
			++i;
			continue;
		}
		if (c != '\\' || i + 1 >= text.size()) {
			// visible character (count UTF-8 lead bytes only), spaces do not decide the format
			if (((unsigned char)c & 0xC0) != 0x80 && c != ' ')
				countChars(stack.back(), 1);
			++i;
			continue;
		}
		char code = text[i+1];
		if (std::strchr("LlOoKkPN~", code) != nullptr) { // toggles and breaks without argument
			i += 2;
			continue;
		}
		if (code == 'A' && i + 2 < text.size() && std::isdigit((unsigned char)text[i+2])
				&& (i + 3 >= text.size() || text[i+3] != ';')) { // "\A1" without ';'
			i += 3;
			continue;
		}
		if (std::strchr("fFHWACcQTpS", code) == nullptr) { // escaped character, e.g. "\\" or "\{"
			countChars(stack.back(), 1);
			i += 2;
			continue;
		}
		std::size_t semi = text.find(';', i + 2);
		if (semi == std::string::npos)
			break;
		std::string arg = text.substr(i + 2, semi - i - 2);
		MTextRunFormat &format = stack.back();
		if (code == 'S') {
			// stacked text: counts with the current format
			unsigned int n = 0;
			for (char sc : arg)
				if (((unsigned char)sc & 0xC0) != 0x80 && sc != ' ' && sc != '^' && sc != '/' && sc != '#')
					++n;
			countChars(format, n);
		}
		else if (code == 'f') {
			// "Arial Narrow|b1|i0|c0|p34"
			std::size_t bar = arg.find('|');
			format.m_family = QString::fromStdString(arg.substr(0, bar)).trimmed();
			format.m_bold = arg.find("|b1") != std::string::npos;
			format.m_italic = arg.find("|i1") != std::string::npos;
		}
		else if (code == 'H' || code == 'W') {
			bool relative = !arg.empty() && (arg.back() == 'x' || arg.back() == 'X');
			if (relative)
				arg.pop_back();
			double value = std::atof(arg.c_str()); // C locale is set while reading
			if (value > 0) {
				if (code == 'W')
					format.m_widthFactor = value;
				else if (relative)
					format.m_heightFactor *= value;
				else {
					format.m_height = value;
					format.m_heightFactor = 1;
				}
			}
		}
		i = semi + 1;
	}

	MTextRunFormat dominant;
	unsigned int maxCount = 0;
	for (const std::pair<MTextRunFormat, unsigned int> &c : counts) {
		if (c.second > maxCount) {
			maxCount = c.second;
			dominant = c.first;
		}
	}
	return dominant;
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

	// split at single spaces, so runs of spaces are kept (they are visible in the CAD program)
	const QStringList words = paragraph.split(' ');
	QString currentLine = words.front();
	for (int i = 1; i < words.size(); ++i) {
		const QString &word = words[i];
		QString candidate = currentLine + ' ' + word;
		if (!word.isEmpty() && !currentLine.trimmed().isEmpty()
				&& fm.horizontalAdvance(candidate) * unitScale > maxWidth)
		{
			// line break: spaces at the end of a line are not shown
			while (currentLine.endsWith(' '))
				currentLine.chop(1);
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

	// font used for estimating text widths: font and width factor of the text style, as the
	// CAD program wraps and aligns MTEXT with these; inline formatting codes applying to most of
	// the text override them. DXF text height corresponds to the cap height.
	TextStyleFont style;
	std::map<std::string, TextStyleFont>::const_iterator styleIt =
			m_textStyles.find(QString::fromStdString(data.style).toLower().toStdString());
	if (styleIt != m_textStyles.end())
		style = styleIt->second;
	const MTextRunFormat format = dominantMTextFormat(data.text);
	if (!format.m_family.isEmpty()) {
		style.m_family = format.m_family;
		style.m_bold = format.m_bold;
		style.m_italic = format.m_italic;
	}
	if (format.m_widthFactor > 0)
		style.m_widthFactor = format.m_widthFactor;
	const double height = (format.m_height > 0 ? format.m_height : data.height) * format.m_heightFactor;

	QFont font(style.m_family);
	// large pixel size without hinting: design metrics, glyph advances are not rounded to pixels
	font.setPixelSize(1000);
	font.setHintingPreference(QFont::PreferNoHinting);
	font.setBold(style.m_bold);
	font.setItalic(style.m_italic);
	double fontWidthCorrection = 1.0;
	if (QFontInfo(font).family().compare(style.m_family, Qt::CaseInsensitive) != 0) {
		// font not installed: fall back to Arial; narrow fonts are approx. 82 % as wide as Arial
		if (style.m_family.contains("Narrow", Qt::CaseInsensitive) || style.m_family.contains("Condensed", Qt::CaseInsensitive))
			fontWidthCorrection = 0.82;
		font.setFamily("Arial");
	}
	QFontMetricsF fm(font);
	double capHeight = fm.capHeight();
	if (capHeight <= 0)
		capHeight = 0.7 * fm.ascent();
	// font units -> drawing units, horizontal scaling includes the width factor
	const double unitScale = height / capHeight * style.m_widthFactor * fontWidthCorrection;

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

		newText.m_paperSpace = inPaperSpace(data);
		m_drawing->m_texts.push_back(newText);
	}
}

void DRW_InterfaceImpl::addText(const DRW_Text& data){


	Drawing::Text newText;
	newText.m_text = QString::fromStdString(replaceSpecialCharacterCodes(data.text));
	OcsTransform ocs(data.extPoint);
	newText.m_basePoint = ocs.point(data.basePoint.x, data.basePoint.y, data.basePoint.z);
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
	newText.m_rotationAngle = ocs.angle(data.angle * IBK::DEG2RAD) / IBK::DEG2RAD;

	/* value 256 means use defaultColor, value 7 is black */
	if(!(data.color == 256 || data.color == 7))
		newText.m_color = QColor(DRW::dxfColors[data.color][0],
								 DRW::dxfColors[data.color][1],
								 DRW::dxfColors[data.color][2]);
	else
		newText.m_color = QColor();

	newText.m_paperSpace = inPaperSpace(data);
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
	newLinearDimension.m_styleName = QString::fromStdString(data->getStyle());

	// text override: may contain MTEXT formatting codes (e.g. "\A1;3,36\Q;{\H0.5x;\S9^;}"),
	// "<>" stands for the measured value
	QString measurement = QString::fromStdString(replaceFormatting(data->getText(), false));
	if (measurement.trimmed() == "<>")
		measurement.clear(); // VICUS calculates and displays the measured value
	else if (measurement.contains("<>")) {
		// measured length = distance of the definition points along the dimension direction
		double angleRad = data->getAngle() * IBK::DEG2RAD;
		double length = std::fabs((def2.m_x - def1.m_x) * std::cos(angleRad) + (def2.m_y - def1.m_y) * std::sin(angleRad));
		double linearFactor = 1.0;
		int decimalPlaces = 2;
		for (const Drawing::DimStyle &dimStyle : m_drawing->m_dimensionStyles) {
			if (dimStyle.m_name.compare(newLinearDimension.m_styleName, Qt::CaseInsensitive) == 0) {
				linearFactor = dimStyle.m_textLinearFactor;
				decimalPlaces = dimStyle.m_textDecimalPlaces;
				break;
			}
		}
		measurement.replace("<>", QString::number(length * linearFactor, 'f', decimalPlaces));
	}
	newLinearDimension.m_measurement = measurement;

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

	newLinearDimension.m_paperSpace = inPaperSpace(*data);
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
	updateImportButtonEnabledState();

	updateDialogHeight();
}


void ImportDXFDialog::on_checkBoxCustomOrigin_toggled(bool checked) {
	m_ui->lineEditCustomCenterX->setEnabled(checked);
	m_ui->lineEditCustomCenterY->setEnabled(checked);
}

