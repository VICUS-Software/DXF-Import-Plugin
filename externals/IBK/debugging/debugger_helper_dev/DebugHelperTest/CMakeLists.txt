# Minimal console application to test the Qt Creator debugging helpers
# for IBK types (see ../IBK/debugging/personaltypes.py).
#
# Open this CMakeLists.txt in Qt Creator, build in Debug mode, set a
# breakpoint at the lines marked with "BREAKPOINT" in main.cpp and inspect
# the variables in the Locals view.

cmake_minimum_required( VERSION 3.16 )

project( DebugHelperTest CXX )

set( CMAKE_CXX_STANDARD 17 )
set( CMAKE_CXX_STANDARD_REQUIRED ON )

if( NOT CMAKE_BUILD_TYPE )
	set( CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE )
endif()

# no optimization, full debug info - variables must not be optimized out
set( CMAKE_CXX_FLAGS_DEBUG "-O0 -g3" )

# Location of the IBK library sources
set( IBK_DIR "${PROJECT_SOURCE_DIR}/../IBK" CACHE PATH "Path to IBK library root directory" )

# When ON, IBK_DEBUG is defined for library AND application, which (together with
# IBK_ENABLE_UNIT_NAME in IBK_configuration.h) adds the member IBK::Unit::m_name.
# Switch OFF to test the debug helper code path that calls IBK::Unit::name() in
# the inferior instead.
# NOTE: The define changes the memory layout of IBK::Unit, hence it must be the same
#       for library and application. Re-build everything after toggling!
option( DEBUGHELPER_WITH_UNIT_NAME "Define IBK_DEBUG so that IBK::Unit carries the m_name member." ON )

if( DEBUGHELPER_WITH_UNIT_NAME )
#	add_compile_definitions( IBK_DEBUG )
endif()

# IBK library - compiled directly from sources (instead of add_subdirectory) so that
# the IBK source tree is not modified (IBK's CMakeLists.txt re-generates IBK_configuration.h).
file( GLOB IBK_LIB_SRCS ${IBK_DIR}/src/*.cpp )
add_library( IBK STATIC ${IBK_LIB_SRCS} )
target_include_directories( IBK PUBLIC ${IBK_DIR}/src )
target_compile_options( IBK PRIVATE -Wno-unknown-pragmas )

add_executable( DebugHelperTest main.cpp )
target_link_libraries( DebugHelperTest IBK )
