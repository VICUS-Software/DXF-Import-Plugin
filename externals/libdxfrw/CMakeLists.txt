# libdxfrw, vendored from LibreCAD (https://github.com/LibreCAD/LibreCAD, libraries/libdxfrw),
# commit 998e61dc0b994d3ecf3b5e6b529123c556dc3494 (2026-10-31).
# Local patches (search for "VICUS patch"):
#  - src/libdxfrw.cpp, src/libdwgr.cpp: open files with IBK::open_ifstream (UTF-8 file names)
#  - src/libdxfrw.cpp/.h: unparsable objects in the OBJECTS section are skipped instead of
#    failing the import (count available via dxfRW::skippedObjectCount())
#  - src/intern/dxfreader.cpp: handles with more than 8 hex digits are accepted (lower 32 bit kept)
#  - src/drw_objects.cpp/.h: LAYER_INDEX accepts the DXF group order 8/360/90;
#    SORTENTSTABLE entry limit raised from 100000 to 10000000
#  - src/intern/dwgreader.cpp: geometric container growth (DWG block reading was quadratic)

cmake_minimum_required(VERSION 3.10)
project(libdxfrw)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# add include directories
include_directories(
	${PROJECT_SOURCE_DIR}/../IBK/src
)

# Set the C++ compiler flags
#set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Woverloaded-virtual")

# Define the header and source files
file(GLOB LIBDXFRW_PUBLIC_HEADERS "src/*.h")
file(GLOB LIBDXFRW_PRIVATE_HEADERS "src/intern/*.h")
file(GLOB LIBDXFRW_SOURCES "src/*.cpp" "src/intern/*.cpp")

# Define the library and its properties
add_library(${PROJECT_NAME} STATIC 
			${LIBDXFRW_SOURCES} 
			${LIBDXFRW_PUBLIC_HEADERS} 
			${LIBDXFRW_PRIVATE_HEADERS})
