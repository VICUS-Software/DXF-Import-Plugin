This directory contains a debugger extension script to be used with Qt Creator.

Open QtCreator Settings -> Debugger -> Local and set there the path to the ibktypes.py as additional helper library.

Für den deutschen Qt Creator:

Einstellungen -> Debugger:
  - Lokale Variablen & Ausdrücke
  - Zusätzliche Ausgabe-Hilfsbibliothek: <Pfad zur ibktypes.py dort eintragen>


To test the helper without opening Qt Creator:

cd DebugHelperTest/headless
./run_dumper.sh ../../build-DebugHelperTest/DebugHelperTest ../../IBK/debugging/ibktypes.py main.cpp:181 1 para
