# CMakeLists.pri - Shared CMake configuration for VICUS project
#
# This file contains common settings for all libraries and applications.
# Include this file in each CMakeLists.txt to ensure consistent configuration.

# Prevent multiple inclusions
if(VICUS_CMAKE_COMMON_INCLUDED)
    return()
endif()
set(VICUS_CMAKE_COMMON_INCLUDED TRUE)

# -------------------------------------------------------------
# Qt6 Configuration
# -------------------------------------------------------------

# Macro to find Qt6 packages, fails if any of the components is missing
# Usage: vicus_find_qt_packages(Widgets Xml Svg ...)
macro(vicus_find_qt_packages)
	set(_qt_packages ${ARGN})

	# search first only for component Core
	find_package(Qt6 QUIET COMPONENTS Core)
	if(NOT Qt6_FOUND)
		message(FATAL_ERROR "Qt6 not found. Please install Qt6 development packages.")
	endif()

	find_package(Qt6 QUIET COMPONENTS ${_qt_packages})
	# Verify all requested components are available
	set(_missing_components "")
	foreach(_pkg ${_qt_packages})
		if(NOT TARGET Qt6::${_pkg})
			list(APPEND _missing_components ${_pkg})
		endif()
	endforeach()

	if(_missing_components)
		message(FATAL_ERROR "Qt6 found but missing required components: ${_missing_components}")
	endif()

	message(STATUS "Found Qt6, Version ${Qt6_VERSION}")

	# Set include directory variables (also for Core and Gui, needed for basic Qt headers)
	foreach(_pkg Core Gui ${_qt_packages})
		if(TARGET Qt6::${_pkg})
			get_target_property(_inc Qt6::${_pkg} INTERFACE_INCLUDE_DIRECTORIES)
			set(Qt6${_pkg}_INCLUDE_DIRS ${_inc} CACHE INTERNAL "Qt6 ${_pkg} include dirs")
		endif()
	endforeach()
endmacro()

# -------------------------------------------------------------
# Platform-Specific Compiler Configuration
# -------------------------------------------------------------

# on Unix and Apple we want really detailed warnings
if (UNIX)
	# C++17 standard for Linux builds
	set(CMAKE_CXX_STANDARD 17)
	set(CMAKE_CXX_STANDARD_REQUIRED ON)
	set(CMAKE_CXX_EXTENSIONS OFF)
	# all warnings
	ADD_DEFINITIONS( -Wall )
	# our code does not check for errno values, so we can skip this feature
	ADD_DEFINITIONS( -fno-math-errno )
	# create position independent code (needed for dynamic libs)
	ADD_DEFINITIONS( -fPIC )
endif (UNIX)


#
# combined thread checker, openmp, icc and gcc support for linux
#
IF ( UNIX )

	IF ( NOT APPLE )

		# *** Linux ***

		IF ( CMAKE_COMPILER_IS_GNUCC OR CMAKE_COMPILER_IS_GNUCXX )

			IF ( USE_OMP )

				find_package(OpenMP REQUIRED)
				SET (CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${OpenMP_C_FLAGS}")
				SET (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${OpenMP_CXX_FLAGS}")

				#ADD_DEFINITIONS( -fopenmp -fPIC )
			ELSE ( USE_OMP )

				MESSAGE( STATUS "No OpenMP support - ignoring unknown pragmas")
				ADD_DEFINITIONS( -Wno-unknown-pragmas )

			ENDIF ( USE_OMP )

		ELSE ( CMAKE_COMPILER_IS_GNUCC OR CMAKE_COMPILER_IS_GNUCXX )

			MESSAGE( STATUS "ICC FOUND" )

			IF ( USE_THREAD_CHECKER )

				# thread checker replaces complete cxx and c flags
				MESSAGE( STATUS "THREADCHECKER AND OPENMP SET" )
				find_package(OpenMP REQUIRED)
				SET( CMAKE_CXX_FLAGS "-g -O0" )
				SET( CMAKE_C_FLAGS "-g -O0" )
				SET (CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${OpenMP_C_FLAGS}")
				SET (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${OpenMP_CXX_FLAGS}")

			ELSEIF ( USE_THREAD_CHECKER )

				find_package(OpenMP REQUIRED)
				SET (CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${OpenMP_C_FLAGS}")
				SET (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${OpenMP_CXX_FLAGS}")

				#		  ADD_DEFINITIONS( -openmp )
			ENDIF ( USE_THREAD_CHECKER )

		ENDIF ( CMAKE_COMPILER_IS_GNUCC OR CMAKE_COMPILER_IS_GNUCXX )

	ELSE ( NOT APPLE )

		# *** Mac ***

		IF ( USE_OMP )
			# Apple clang has no built-in OpenMP runtime: it only accepts '-Xpreprocessor -fopenmp'
			# and needs libomp (e.g. 'brew install libomp', keg-only). Override LIBOMP_PREFIX for other locations.
			IF ( NOT LIBOMP_PREFIX )
				find_program(BREW_EXECUTABLE brew)
				IF ( BREW_EXECUTABLE )
					execute_process(COMMAND ${BREW_EXECUTABLE} --prefix libomp
						OUTPUT_VARIABLE LIBOMP_PREFIX OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
				ENDIF ( BREW_EXECUTABLE )
			ENDIF ( NOT LIBOMP_PREFIX )
			IF ( NOT EXISTS "${LIBOMP_PREFIX}/include/omp.h" )
				MESSAGE( FATAL_ERROR "OpenMP on Mac requires libomp (install with 'brew install libomp' or set LIBOMP_PREFIX)." )
			ENDIF ( NOT EXISTS "${LIBOMP_PREFIX}/include/omp.h" )

			set(OpenMP_C_FLAGS "-Xpreprocessor -fopenmp -I${LIBOMP_PREFIX}/include")
			set(OpenMP_C_LIB_NAMES "omp")
			set(OpenMP_CXX_FLAGS "-Xpreprocessor -fopenmp -I${LIBOMP_PREFIX}/include")
			set(OpenMP_CXX_LIB_NAMES "omp")
			set(OpenMP_omp_LIBRARY "${LIBOMP_PREFIX}/lib/libomp.dylib")

			MESSAGE( STATUS "Checking for OpenMP support on Mac (libomp in ${LIBOMP_PREFIX})")
			find_package(OpenMP REQUIRED)

			SET (CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${OpenMP_C_FLAGS}")
			SET (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${OpenMP_CXX_FLAGS}")
			# compile flags alone do not link the runtime with Apple clang
			SET (CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} ${OpenMP_omp_LIBRARY}")
			SET (CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} ${OpenMP_omp_LIBRARY}")

		ELSE ( USE_OMP )

			MESSAGE( STATUS "No OpenMP support - ignoring unknown pragmas")
			ADD_DEFINITIONS( -Wno-unknown-pragmas )

		ENDIF ( USE_OMP )


	ENDIF ( NOT APPLE )

ELSE ( UNIX  )

	# *** Windows ***

	IF ( CMAKE_COMPILER_IS_GNUCC OR CMAKE_COMPILER_IS_GNUCXX )
		# MinGW compiler
		MESSAGE( STATUS "GCC FOUND")

		IF ( USE_OMP )

			find_package(OpenMP REQUIRED)
			SET (CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${OpenMP_C_FLAGS}")
			SET (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${OpenMP_CXX_FLAGS}")

			#ADD_DEFINITIONS( -fopenmp )
		ELSE ( USE_OMP )

			ADD_DEFINITIONS( -Wno-unknown-pragmas )

		ENDIF ( USE_OMP )

	ENDIF ( CMAKE_COMPILER_IS_GNUCC OR CMAKE_COMPILER_IS_GNUCXX )

	IF (MSVC)
		# VisualStudio compiler
		IF ( USE_OMP )
			find_package(OpenMP REQUIRED)
			SET (CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${OpenMP_C_FLAGS}")
			SET (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${OpenMP_CXX_FLAGS}")

		ELSE ( USE_OMP )

			MESSAGE( STATUS "No OpenMP support - ignoring unknown pragmas")
			#ADD_DEFINITIONS( -Wno-unknown-pragmas )

		ENDIF ( USE_OMP )

	ENDIF (MSVC)
ENDIF( UNIX )
