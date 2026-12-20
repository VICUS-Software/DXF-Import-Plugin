# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

DXFImportPlugin is a Qt-based plugin for importing DXF (AutoCAD Drawing Exchange Format) and DWG files into SIM-VICUS, a building and district energy simulation tool. It uses the Qt Plugin System (`Q_PLUGIN_METADATA` / `SVImportPluginInterface`). Current version: 1.4.0.

## Build Commands

### Linux / macOS (CMake)
```bash
cd build/cmake
./build.sh                  # RelWithDebInfo (default), all CPU cores
./build.sh release 4        # Release build, 4 CPUs
./build.sh debug            # Debug build
```
The build directory is `bb-<gcc|clang>-<debug|reldeb|release>` (same scheme as SIM-VICUS). The build output (`libDXFImportPlugin.so` on Linux, `libDXFImportPlugin.dylib` on macOS) is copied to `bin/release/`. Extra `-D...` arguments are passed to cmake.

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
0. **Project context**: SIM-VICUS hands the world coordinate origin of the open project into
   `import()` via `projectText` (the plugin declares `"accepts-project-context"` in `metadata.json`).
   If the project has no origin, yet, a georeferenced drawing proposes one and writes it back as
   `<WorldCoordinateOrigin>`.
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
- **`Georeferencing.h/cpp`** — reads the coordinate reference system of a DXF (`.prj` sidecar or
  `AcDbGeoData` object) and computes the placement of the drawing in the UTM system of the project.
  When the file names no system, `ImportDXFDialog::inferCoordinateSystem()` derives one from the data:
  the `$LATITUDE`/`$LONGITUDE` header variables or the UTM zone of the project are applied directly, a
  Gauss-Krueger zone read off the easting or the last confirmed system are only proposed (the datum
  does not follow from the coordinates, and guessing it wrong displaces the drawing by ~100 m)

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

IBK, IBKMK, QtExt, TiCPP, glm and clipper are verbatim copies of the libraries in SIM-VICUS (upstream).
Fix bugs there first and copy the library directories over; `externals/IBK/CMakeLists.pri` (Qt6 lookup via
`vicus_find_qt_packages()`, OpenMP) is shared the same way.

### External Dependencies

| Library | Purpose | How it is found |
|---------|---------|-----------------|
| **Qt 6.9.3** | GUI. The plugin is loaded into the SIM-VICUS process, so it must be built against the *same* Qt. | `build.sh` picks up the aqt install in `~/Qt/6.9.3/gcc_64` (macOS: `~/Qt/6.9.3/macos`; override with `AQT_QT_PREFIX` / `AQT_QT_VERSION`). |
| **GDAL** | Coordinate reference systems for georeferencing (OSR part only) | Linux/macOS: `find_package(GDAL)` / `PKGCONFIG += gdal`, install `libgdal-dev`. Windows: headers are vendored in `externals/gdal/include`, run `build/cmake/download_gdal.bat` for `gdal_i.lib` and the DLLs. **Known gap:** that archive carries no `proj.db`, so PROJ resolves no EPSG code on Windows until it is added — `Georeferencing::ensureProjData()` picks up a `proj/` directory next to the plugin binary once it ships. |

Build dependency order: IBK, IBKMK, TiCPP, glm, libdxfrw, QtExt → DXFImportPlugin

### Required Qt6 Modules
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

GitHub Actions builds on Ubuntu 26.04 (24.04 only on manual dispatch), Windows VC 2022 and macOS (arm64, Qt 6.9.3 via aqtinstall, GDAL via Homebrew). Workflows are in `.github/workflows/`; the platform workflows are reusable (`workflow_call`). On macOS the plugin finds Qt and GDAL inside SIM-VICUS.app (`@executable_path/../Frameworks`), so it must be built against the same Qt and GDAL major version as SIM-VICUS.

### Releases (CD)
`DXFImportPlugin-Release.yml` runs on pushed tags `v*`: it checks that the tag matches `version` in `externals/DXFImportPlugin/src/metadata.json`, builds all platforms, packages one zip per platform (`DXFImportPlugin/` folder with the binary and `metafile.json`) and publishes a GitHub release. A manual run (workflow_dispatch) builds and packages without publishing.
