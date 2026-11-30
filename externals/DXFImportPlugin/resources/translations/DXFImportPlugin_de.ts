<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="de_DE">
<context>
    <name>DXFImportPlugin</name>
    <message>
        <location filename="../../src/DXFImportPlugin.cpp" line="85"/>
        <source>Select DXF/DWG file</source>
        <translation>DXF/DWG-Datei auswählen</translation>
    </message>
    <message>
        <location filename="../../src/DXFImportPlugin.cpp" line="87"/>
        <source>CAD files (*.dxf *.dwg);;DXF files (*.dxf);;DWG files (*.dwg);;All files (*.*)</source>
        <translation>CAD-Dateien (*.dxf *.dwg);;DXF-Dateien (*.dxf);;DWG-Dateien (*.dwg);;Alle Dateien (*.*)</translation>
    </message>
    <message>
        <location filename="../../src/DXFImportPlugin.cpp" line="96"/>
        <source>File not found</source>
        <translation>Datei nicht gefunden</translation>
    </message>
    <message>
        <location filename="../../src/DXFImportPlugin.cpp" line="97"/>
        <source>The file &apos;%1&apos; does not exist or cannot be accessed.</source>
        <translation>Die Datei &apos;%1&apos; existiert nicht oder konnte nicht gefunden werden.</translation>
    </message>
    <message>
        <location filename="../../src/DXFImportPlugin.cpp" line="173"/>
        <source>Import DXF/DWG file</source>
        <translation>DXF/DWG Import</translation>
    </message>
    <message>
        <location filename="../../src/DXFImportPlugin.cpp" line="177"/>
        <source>DXF/DWG file ...</source>
        <translation>DXF/DWG-Datei ...</translation>
    </message>
    <message>
        <source>Import DXF file ...</source>
        <translation type="vanished">Importiere DXF Datei ...</translation>
    </message>
</context>
<context>
    <name>Georeferencing</name>
    <message>
        <location filename="../../src/Georeferencing.cpp" line="226"/>
        <source>Sidecar file &apos;%1&apos;</source>
        <translation>der Begleitdatei &apos;%1&apos;</translation>
    </message>
    <message>
        <location filename="../../src/Georeferencing.cpp" line="317"/>
        <source>AcDbGeoData object of the DXF file</source>
        <translation>dem AcDbGeoData-Objekt der DXF-Datei</translation>
    </message>
    <message>
        <location filename="../../src/Georeferencing.cpp" line="355"/>
        <source>User input</source>
        <translation>der Benutzereingabe</translation>
    </message>
    <message>
        <location filename="../../src/Georeferencing.cpp" line="454"/>
        <source>No coordinate reference system given.</source>
        <translation>Kein Koordinatenreferenzsystem angegeben.</translation>
    </message>
    <message>
        <location filename="../../src/Georeferencing.cpp" line="458"/>
        <source>Invalid UTM zone %1, expected a value between 1 and 60.</source>
        <translation>Ungültige UTM-Zone %1, erwartet wird ein Wert zwischen 1 und 60.</translation>
    </message>
    <message>
        <location filename="../../src/Georeferencing.cpp" line="462"/>
        <source>Invalid drawing unit scaling factor.</source>
        <translation>Ungültiger Skalierungsfaktor der Zeichnungseinheit.</translation>
    </message>
    <message>
        <location filename="../../src/Georeferencing.cpp" line="471"/>
        <source>Cannot interpret the coordinate reference system of the drawing.</source>
        <translation>Das Koordinatenreferenzsystem der Zeichnung kann nicht interpretiert werden.</translation>
    </message>
    <message>
        <location filename="../../src/Georeferencing.cpp" line="489"/>
        <source>Cannot transform from &apos;%1&apos; to UTM zone %2.</source>
        <translation>Transformation von &apos;%1&apos; in die UTM-Zone %2 nicht möglich.</translation>
    </message>
    <message>
        <location filename="../../src/Georeferencing.cpp" line="497"/>
        <source>Cannot transform the drawing coordinates to UTM zone %1. Please check the selected coordinate reference system.</source>
        <translation>Die Zeichnungskoordinaten können nicht in die UTM-Zone %1 transformiert werden. Bitte prüfen Sie das gewählte Koordinatenreferenzsystem.</translation>
    </message>
    <message>
        <location filename="../../src/Georeferencing.cpp" line="508"/>
        <source>The coordinate reference system &apos;%1&apos; mirrors the drawing, which is not supported.</source>
        <translation>Das Koordinatenreferenzsystem &apos;%1&apos; spiegelt die Zeichnung, das wird nicht unterstützt.</translation>
    </message>
    <message>
        <location filename="../../src/Georeferencing.cpp" line="515"/>
        <source>Degenerated transformation from &apos;%1&apos; to UTM zone %2.</source>
        <translation>Entartete Transformation von &apos;%1&apos; in die UTM-Zone %2.</translation>
    </message>
</context>
<context>
    <name>ImportDXFDialog</name>
    <message>
        <location filename="../../src/ImportDXFDialog.ui" line="20"/>
        <source>Dialog</source>
        <translation>Dialog</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.ui" line="36"/>
        <source>Places the drawing at its real world position, using the coordinate reference system above.</source>
        <translation>Platziert die Zeichnung mit dem oben angegebenen Koordinatenreferenzsystem an ihrer realen Position.</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.ui" line="39"/>
        <source>Use georeferencing</source>
        <translation>Georeferenzierung verwenden</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.ui" line="46"/>
        <source>Coordinate reference system:</source>
        <translation>Koordinatenreferenzsystem:</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.ui" line="53"/>
        <source>Coordinate reference system of the drawing, for example EPSG:25832. Detected automatically from a &apos;.prj&apos; file next to the DXF or from an AcDbGeoData object inside it.</source>
        <translation>Koordinatenreferenzsystem der Zeichnung, z. B. EPSG:25832. Wird automatisch aus einer &apos;.prj&apos;-Datei neben der DXF-Datei oder aus einem AcDbGeoData-Objekt in der Datei erkannt.</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.ui" line="56"/>
        <source>EPSG:25832</source>
        <translation>EPSG:25832</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.ui" line="156"/>
        <source>show detailed settings</source>
        <translation>zeige detaillierte Einstellungen</translation>
    </message>
    <message>
        <source>Convert DXF-File</source>
        <translation type="vanished">Konvertiere DXF Datei</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.ui" line="73"/>
        <source>Settings</source>
        <translation>Einstellungen</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.ui" line="82"/>
        <source>Import Text (experimental)</source>
        <translation>Importiere Text (experimentell)</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.ui" line="94"/>
        <source>Specify custom center:</source>
        <translation>Eigenen Mittelpunkt definieren:</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.ui" line="123"/>
        <source>Move drawing to center</source>
        <translation>Zeichnung zu Mittelpunkt verschieben</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.ui" line="174"/>
        <source>Convert DXF</source>
        <translation>DXF konvertieren</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.ui" line="217"/>
        <source>Import DXF</source>
        <translation>DXF importieren</translation>
    </message>
    <message>
        <source>Specify custom origin:</source>
        <translation type="vanished">Eigenen Ursprung definieren:</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.ui" line="101"/>
        <source>x</source>
        <translation>x</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.ui" line="111"/>
        <source>y</source>
        <translation>y</translation>
    </message>
    <message>
        <source>Move drawing to origin</source>
        <translation type="obsolete">Zeichung zu Ursprung</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.ui" line="149"/>
        <source>Scaling unit:</source>
        <translation>Maßeinheit:</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.ui" line="26"/>
        <source>Name:</source>
        <translation>Name:</translation>
    </message>
    <message>
        <source>Import drawings to project</source>
        <translation type="vanished">Zeichnungen in Projekt importieren</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="38"/>
        <source>Import DXF Drawing</source>
        <translation>DXF Zeichnung importieren</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="40"/>
        <source>Drawing</source>
        <translation>Zeichnung</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="44"/>
        <source>Auto</source>
        <translation>Auto</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="45"/>
        <source>Meter</source>
        <translation>Meter</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="46"/>
        <source>Decimeter</source>
        <translation>Dezimeter</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="47"/>
        <source>Centimeter</source>
        <translation>Centimeter</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="48"/>
        <source>Millimeter</source>
        <translation>Millimeter</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="61"/>
        <source>Custom center x coordinate</source>
        <translation>Eigener Mittelpunkt x-Koordinate</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="63"/>
        <source>Custom center y coordinate</source>
        <translation>Eigener Mittelpunkt y-Koordinate</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="83"/>
        <source>Please enter a descriptive name!</source>
        <translation>Bitte geben Sie einen Namen ein!</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="138"/>
        <source>DXF Conversion</source>
        <translation>DXF Konvertierung</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="138"/>
        <source>File %1 does not exist.</source>
        <translation>Datei %1 existiert nicht.</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="257"/>
        <source>Choose scaling factor</source>
        <translation>Skalierungsfaktor wählen</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="258"/>
        <source>Scaling factor from header does not match auto-determined scale factor.
Choose the scaling factor to use:</source>
        <translation>Der Skalierungsfaktor aus dem Header stimmt nicht mit dem automatisch ermittelten Skalierungsfaktor überein.
Bitte wählen Sie den zu verwendenden Skalierungsfaktor:</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="265"/>
        <source>Auto-determinded: %1
(%2 to Meters)
Widht: %3 m
Height: %4 m</source>
        <translation>Automatisch ermittelt: %1
(%2 zu Meter)
Breite: %3 m
Höhe: %4 m</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="270"/>
        <source>DXF: %1
(%2 to Meters)
Widht: %3 m
Height: %4 m</source>
        <translation>DXF: %1
(%2 zu Meter)
Breite: %3 m
Höhe: %4 m</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="339"/>
        <source>Could not import DXF file.</source>
        <translation>DXF Datei konnte nicht importiert werden.</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="358"/>
        <source>DXF-Import</source>
        <translation>DXF-Import</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="358"/>
        <source>DXF import successful. If the scaling factor is not set correctly, you can adjust it by double-clicking the DXF node in the left navigation tree.</source>
        <translation>DXF-Import erfolgreich. Falls der Skalierungsfaktor nicht korrekt eingestellt ist, können Sie ihn anpassen, indem Sie in der linken Navigationsstruktur auf den DXF-Knoten doppelklicken.</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="424"/>
        <source>The placement changed, please convert again before importing.</source>
        <translation>Die Platzierung hat sich geändert, bitte vor dem Import erneut konvertieren.</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="442"/>
        <source>Unknown coordinate reference system &apos;%1&apos;. Enter an EPSG code such as &apos;EPSG:25832&apos;, or a WKT or PROJ definition.</source>
        <translation>Unbekanntes Koordinatenreferenzsystem &apos;%1&apos;. Geben Sie einen EPSG-Code wie &apos;EPSG:25832&apos; oder eine WKT- bzw. PROJ-Definition ein.</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="451"/>
        <source>Coordinate reference system %1 taken from your input.</source>
        <translation>Koordinatenreferenzsystem %1 aus Ihrer Eingabe übernommen.</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="473"/>
        <source>Disabled, the drawing is placed through its coordinate reference system.</source>
        <translation>Deaktiviert, die Zeichnung wird über ihr Koordinatenreferenzsystem platziert.</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="540"/>
        <source> The drawing is placed relative to the world coordinate origin of the project in %1.</source>
        <translation> Die Zeichnung wird relativ zum Weltkoordinatenursprung des Projekts in %1 platziert.</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="546"/>
        <source>No coordinate reference system found in the DXF file - neither a &apos;.prj&apos; file next to it nor an AcDbGeoData object. Enter the system above, for example &apos;EPSG:25832&apos;, to place the drawing at its real world position.</source>
        <translation>Kein Koordinatenreferenzsystem in der DXF-Datei gefunden - weder eine &apos;.prj&apos;-Datei daneben noch ein AcDbGeoData-Objekt. Geben Sie das System oben ein, z. B. &apos;EPSG:25832&apos;, um die Zeichnung an ihrer realen Position zu platzieren.</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="554"/>
        <source>Coordinate reference system %1 read from the %2, including the placement of the drawing.%3</source>
        <translation>Koordinatenreferenzsystem %1 und Platzierung der Zeichnung aus %2 gelesen.%3</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="558"/>
        <source>Coordinate reference system %1 read from the %2.%3</source>
        <translation>Koordinatenreferenzsystem %1 aus %2 gelesen.%3</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="670"/>
        <source>the geographic location stored in the DXF header</source>
        <translation>der im DXF-Header gespeicherten geografischen Position</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="676"/>
        <source>the UTM zone of the project</source>
        <translation>der UTM-Zone des Projekts</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="684"/>
        <source>the Gauss-Krueger zone %1 of the easting, assuming the DHDN datum</source>
        <translation>der Gauß-Krüger-Zone %1 des Rechtswerts (unter Annahme des DHDN-Datums)</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="689"/>
        <source>the coordinate reference system you used last</source>
        <translation>dem zuletzt verwendeten Koordinatenreferenzsystem</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="702"/>
        <source> The drawing then sits at %L1° %2 / %L3° %4.</source>
        <translation> Die Zeichnung liegt dann bei %L1° %2 / %L3° %4.</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="703"/>
        <source>N</source>
        <translation>N</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="703"/>
        <source>S</source>
        <translation>S</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="704"/>
        <source>E</source>
        <translation>O</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="704"/>
        <source>W</source>
        <translation>W</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="708"/>
        <source>Coordinate reference system %1 derived from %2.%3</source>
        <translation>Koordinatenreferenzsystem %1, abgeleitet aus %2.%3</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="715"/>
        <source>The coordinates suggest %1, derived from %2.%3 Please check it and switch georeferencing on, then convert again.</source>
        <translation>Die Koordinaten deuten auf %1 hin, abgeleitet aus %2.%3 Bitte prüfen Sie das, schalten Sie die Georeferenzierung ein und konvertieren Sie erneut.</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="739"/>
        <source>The drawing sits at %L1 / %L2, which looks like projected map coordinates. Enter its coordinate reference system above to place it correctly - otherwise it ends up that far from the project origin and you will not see it.</source>
        <translation>Die Zeichnung liegt bei %L1 / %L2, das sieht nach projizierten Kartenkoordinaten aus. Geben Sie oben ihr Koordinatenreferenzsystem ein, um sie korrekt zu platzieren - sonst liegt sie so weit vom Projektursprung entfernt, dass sie nicht zu sehen ist.</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="758"/>
        <source>Unknown coordinate reference system &apos;%1&apos;, the drawing is imported without georeferencing.</source>
        <translation>Unbekanntes Koordinatenreferenzsystem &apos;%1&apos;, die Zeichnung wird ohne Georeferenzierung importiert.</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="777"/>
        <source>Cannot determine the UTM zone of the drawing, the drawing is imported without georeferencing.</source>
        <translation>Die UTM-Zone der Zeichnung kann nicht bestimmt werden, die Zeichnung wird ohne Georeferenzierung importiert.</translation>
    </message>
    <message>
        <location filename="../../src/ImportDXFDialog.cpp" line="807"/>
        <source>Drawing placed in %1 from %2. Rotation %L3 °, scaling factor %L4.</source>
        <translation>Zeichnung aus %2 in %1 platziert. Drehung %L3 °, Skalierungsfaktor %L4.</translation>
    </message>
</context>
</TS>
