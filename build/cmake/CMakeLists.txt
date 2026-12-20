# CMakeLists.txt file for DXFImportPlugin and dependent libraries

# Require a fairly recent cmake version
cmake_minimum_required( VERSION 3.16 )

# macOS: the deployment target must be set before project(); Qt 6.9 requires macOS 13 or newer
if (APPLE)
	set( CMAKE_OSX_DEPLOYMENT_TARGET "13.0" CACHE STRING "Minimum macOS version" )
endif (APPLE)

# The project name
project( DXFImportPlugin )

# enable @rpath on MacOS
cmake_policy(SET CMP0042 NEW)

# use new OpenGL libs when having both new and legacy OpenGL libs on Linux
cmake_policy(SET CMP0072 NEW)

# -------------------------------------------------------------
# MACRO definitions
# -------------------------------------------------------------

# Macros to hide/show cached variables.
# These two macros can be used to "hide" or "show" in the
# list of cached variables various variables and/or options
# that depend on other options.
# Note that once a variable is modified, it will preserve its
# value (hidding it merely makes it internal)

MACRO(HIDE_VARIABLE var)
  IF(DEFINED ${var})
    SET(${var} "${${var}}" CACHE INTERNAL "")
  ENDIF(DEFINED ${var})
ENDMACRO(HIDE_VARIABLE)

MACRO(SHOW_VARIABLE var type doc default)
  IF(DEFINED ${var})
    SET(${var} "${${var}}" CACHE "${type}" "${doc}" FORCE)
  ELSE(DEFINED ${var})
    SET(${var} "${default}" CACHE "${type}" "${doc}")
  ENDIF(DEFINED ${var})
ENDMACRO(SHOW_VARIABLE)

# -------------------------------------------------------------
# Initial commands
# -------------------------------------------------------------

# Uncomment this to enable detailed make output
#set( CMAKE_VERBOSE_MAKEFILE ON )

# Hide some more cache variables to keep things tidy
MARK_AS_ADVANCED(CMAKE_BACKWARDS_COMPATIBILITY)
MARK_AS_ADVANCED(EXECUTABLE_OUTPUT_PATH LIBRARY_OUTPUT_PATH)

# Set default build type
if (NOT CMAKE_BUILD_TYPE)
	set( CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING
		"Choose the type of build, options are: None Debug Release RelWithDebInfo MinSizeRel." FORCE)
endif (NOT CMAKE_BUILD_TYPE)

# Qt6 requires C++17
set( CMAKE_CXX_STANDARD 17 )
set( CMAKE_CXX_STANDARD_REQUIRED ON )

if (MSVC)

	# add VC compiler-specific flags (NONMINMAX define and disable "unsafe" warnings)
	# /Zc:__cplusplus is required for Qt6 to detect C++17 correctly
	# /permissive- enforces strict standard conformance needed for Qt 6.9
	set( CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /D\"NOMINMAX\" /wd4996 /Zc:__cplusplus /permissive-" )

else (MSVC)

	# on Unix we want really detailed warnings
	ADD_DEFINITIONS( -Wall -fPIC)
	# when building with gcc/icc add compile flag
	if (APPLE)
		#message( STATUS "Mac compiler ID = ${CMAKE_C_COMPILER_ID}" )
		if ( NOT CMAKE_C_COMPILER_ID MATCHES "GNU")
			set( CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -stdlib=libc++" )
		endif ( NOT CMAKE_C_COMPILER_ID MATCHES "GNU")
		# Qt 6.9's qyieldcpu.h uses the ARM ACLE intrinsic __yield() without including <arm_acle.h>.
		# Force-include it on Apple Silicon so the intrinsic is declared (recent clang turns the
		# implicit declaration into a hard error).
		if ( CMAKE_SYSTEM_PROCESSOR MATCHES "arm64|aarch64" )
			set( CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -include arm_acle.h" )
		endif ()
	endif (APPLE)

endif (MSVC)


# -------------------------------------------------------------
# Support for build flags and Qt6 macros
# -------------------------------------------------------------
include( ../../externals/IBK/CMakeLists.pri )

# -------------------------------------------------------------
# Packages
# -------------------------------------------------------------

# automatically add CMAKE_CURRENT_SOURCE_DIR and CMAKE_CURRENT_BINARY_DIR to the include directories in every processed CMakeLists.txt
set(CMAKE_INCLUDE_CURRENT_DIR ON)

if (DISABLE_QT)
	message(STATUS "Building without Qt")
else (DISABLE_QT)
	# finds Qt6 and sets the Qt6<Component>_INCLUDE_DIRS variables used by the libraries
	vicus_find_qt_packages(Widgets Xml Svg PrintSupport Network Concurrent)

	# we need OpenGL
	find_package( OpenGL REQUIRED )

endif (DISABLE_QT)

if( APPLE )
	find_library(IOKIT NAMES IOKit REQUIRED)
	find_library(COREFOUNDATION NAMES CoreFoundation REQUIRED)
	find_library(SECURITY_FRAMEWORK Security REQUIRED)
	find_library(SYSTEM_CONFIGURATION SystemConfiguration REQUIRED)

	set(APPLE_FRAMEWORKS
		${IOKIT}
		${SECURITY_FRAMEWORK}
		${COREFOUNDATION}
		${SYSTEM_CONFIGURATION}
	)
endif( APPLE )

# -------------------------------------------------------------
# subdirectories and subprojects
# -------------------------------------------------------------

# add subdirectories for all builds
add_subdirectory( ../../externals/IBKMK IBKMK )
add_subdirectory( ../../externals/libdxfrw libdxfrw )
add_subdirectory( ../../externals/TiCPP TiCPP )
add_subdirectory( ../../externals/IBK IBK )
add_subdirectory( ../../externals/glm glm )

if (NOT DISABLE_QT)
	message("*** Building Qt-based libs ***")	
	add_subdirectory( ../../externals/QtExt QtExt )
	add_subdirectory( ../../externals/DXFImportPlugin DXFImportPlugin )

    add_dependencies( DXFImportPlugin IBK IBKMK QtExt libdxfrw TiCPP glm )

endif()



# -------------------------------------------------------------
# applications
# -------------------------------------------------------------

