# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

DXFImportPlugin is a Qt-based plugin for importing DXF (AutoCAD Drawing Exchange Format) and DWG files into SIM-VICUS, a building and district energy simulation tool. It uses the Qt Plugin System (`Q_PLUGIN_METADATA` / `SVImportPluginInterface`). Current version: 1.3.0.

## Build Commands

### Linux / macOS (CMake)
```bash
cd build/cmake
./build.sh                  # RelWithDebInfo (default), 8 CPUs
./build.sh release 4        # Release build, 4 CPUs
./build.sh debug            # Debug build
```
The build output (`libDXFImportPlugin.so` on Linux, `libDXFImportPlugin.dylib` on macOS) is copied to `bin/release/`. On macOS, Qt is taken from `~/Qt/6.9.3/macos` (override with `AQT_QT_PREFIX`); extra `-D...` arguments are passed to cmake, e.g. `./build.sh release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"` for a universal binary.

### Windows (VC 2022 + Qt6)
```bat
cd build\cmake
build.bat
```
Requires Visual Studio 2022, Qt 6.9.3, and vcpkg with zlib. Uses `jom` for parallel builds.

### CMake manually
```bash
cd build/cmake
mkdir -p bb-gcc && cd bb-gcc
cmake -DCMAKE_BUILD_TYPE=RelWithDebInfo ..
make -j$(nproc)
```

## Architecture

### Plugin Interface Chain
`SVCommonPluginInterface` → `SVImportPluginInterface` → `DXFImportPlugin`

The host app (SIM-VICUS) loads this plugin at runtime, calls `setLanguage()` for i18n, registers the menu via `importMenuCaption()`, and triggers `import()` when the user selects DXF import.

### Data Flow
1. **DXF Parsing**: `DRW_InterfaceImpl` (nested in `ImportDXFDialog`) implements libdxfrw's callback interface to receive DXF entities
2. **Data Model**: Entities are stored in `Drawing` — the central class managing all geometry (points, lines, polylines, circles, ellipses, arcs, solids, text, dimensions), blocks/inserts, layers, and transformation matrices
3. **Interactive Dialog**: `ImportDXFDialog` provides UI for scale detection, unit selection, origin positioning, and layer management
4. **Export**: `Drawing` serializes to VICUS-compatible XML via TiCPP, which is appended to the VICUS project

### Key Source Files (`externals/DXFImportPlugin/src/`)
- **`DXFImportPlugin.h/cpp`** — Plugin entry point, implements the interface
- **`Drawing.h/cpp`** (~3300 LOC) — Central data model with all entity types, transformation matrices, spatial field indexing (10m grid cells), triangulation, and XML serialization
- **`ImportDXFDialog.h/cpp`** (~1500 LOC) — Import dialog with `DRW_InterfaceImpl` for DXF parsing, auto scale detection from `$INSUNIT` header, weighted median center calculation
- **`DrawingLayer.h/cpp`** — DXF layer representation (color, line weight, visibility)
- **`Constants.h/cpp`** — Segment counts for arcs/circles (30), line weight defaults
- **`Utilities.h/cpp`** — Unique name generation, XML template helpers
- **`RotationMatrix.h`** — 3D rotation via QQuaternion + GLM

### Vendored Dependencies (`externals/`)
| Library | Purpose |
|---------|---------|
| **libdxfrw** | DXF/DWG reader/writer (callback-based), vendored from LibreCAD (commit in its CMakeLists.txt) with a local UTF-8 file-open patch ("VICUS patch"); its number parsing depends on `LC_NUMERIC`, so reads run under a C-locale guard in `ImportDXFDialog::readDxfFile` |
| **IBK** | Core utilities (message handling, string conversion) |
| **IBKMK** | Math kernel (3D vectors, line/polygon operations) |
| **QtExt** | Qt extensions (custom widgets, language handling) |
| **TiCPP** | TinyXML C++ wrapper for VICUS XML I/O |
| **glm** | OpenGL Mathematics (matrix transforms) |
| **clipper** | Polygon clipping |

Build dependency order: IBK, IBKMK, TiCPP, glm, libdxfrw, QtExt → DXFImportPlugin

### Required Qt5 Modules
Widgets, Xml, Svg, PrintSupport, Network, Concurrent

## Coding Conventions

- Member variables: `m_memberName`
- Constants: `UPPER_CASE` (e.g., `DEFAULT_LINE_WEIGHT`)
- Methods: camelCase
- C++11 standard, STL containers (`std::vector`, `std::map`, `std::set`)
- Error handling via `IBK::Exception` with descriptive messages
- Qt parent-child ownership model for UI objects
- Dirty flags (`m_dirtyLocalPoints`, `m_dirtyGlobalPoints`) for lazy re-computation of geometry

## Testing

No unit test framework. Testing is done via the `DXFTestBed/` application which loads the plugin and exercises the import workflow interactively.

## CI

GitHub Actions builds on Ubuntu 24.04, Windows VC 2022 and macOS (Qt 6.9.3 via aqtinstall, universal arm64/x86_64 `.dylib`). Workflows are in `.github/workflows/`; the platform workflows are reusable (`workflow_call`).

### Releases (CD)
`DXFImportPlugin-Release.yml` runs on pushed tags `v*`: it checks that the tag matches `version` in `externals/DXFImportPlugin/src/metadata.json`, builds all platforms, packages one zip per platform (`DXFImportPlugin/` folder with the binary and `metafile.json`) and publishes a GitHub release. A manual run (workflow_dispatch) builds and packages without publishing.
