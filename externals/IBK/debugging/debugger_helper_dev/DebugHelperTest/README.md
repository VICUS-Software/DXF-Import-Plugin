# DebugHelperTest

Console application for testing the Qt Creator debugging helpers for IBK types
(`IBK::Unit`, `IBK::Flag`, `IBK::Parameter`, `IBK::IntPara`,
`IBK::Color`, `IBK::rectangle<T>`, `IBK::cuboid<T>`) in isolation.

Expected directory layout:

    IBK_Debug_Helper/
        IBK/                 <- IBK library (sources are compiled directly, IBK tree is not modified)
        DebugHelperTest/     <- this project

## Interactive test in Qt Creator

1. Open `CMakeLists.txt` in Qt Creator, build in Debug mode.
2. Preferences -> Debugger -> Locals & Expressions -> *Extra Debugging Helpers*:
   select the IBK helper file.
   **The file must not be called `personaltypes.py`**: Qt Creator ships its own
   `personaltypes.py` and imports helper files by module name, so a second file with
   that name is silently ignored. Use e.g. `ibktypes.py`.
3. Set breakpoints at the `BREAKPOINT 1..4` comments in `main.cpp` and compare the
   Locals view with the console output (which prints the expected display text).

CMake option `DEBUGHELPER_WITH_UNIT_NAME` (default ON) defines `IBK_DEBUG`, which adds
the member `IBK::Unit::m_name`. Switch OFF to test the code path without that member
(rebuild everything after toggling, as it changes the memory layout).

## Headless test (no Qt Creator UI)

`headless/run_dumper.sh` runs Qt Creator's gdb dumper bridge in gdb batch mode and
prints the Locals view as text, including the number of exceptions raised by the dumpers:

    cd headless
    ./run_dumper.sh <build-dir>/DebugHelperTest ../../IBK/debugging/ibktypes.py main.cpp:181 1 para flag unit

Arguments: binary, helper file, breakpoint, inferior calls allowed (0/1), optional
name filters for the top-level variables.
