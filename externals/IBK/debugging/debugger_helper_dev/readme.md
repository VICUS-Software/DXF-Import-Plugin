What's where:
- DebugHelperTest/: the test app, README and the headless/ test scripts.
- IBK/debugging/ibktypes.py: the debugging helper. It shows Parameters with the stored value (SI base unit)
  followed by the value converted to the IO unit, e.g. Temperature: 293.15 (20 C).

Some examples:
- An empty Parameter shows <empty>.
- One without a name shows <no name>: 1.5 (1.5 m).
- One without a unit shows Factor: 42.
- If the value cannot be converted, only the IO unit is shown: Length: 1 (IO-Unit: cm).

To test the helper without opening Qt Creator:

Copy IBK into this directory, the build with CMake in DebugHelperTest.

cd DebugHelperTest/headless
./run_dumper.sh ../../build-DebugHelperTest/DebugHelperTest ../../IBK/debugging/ibktypes.py main.cpp:181 1 para


