# CMakeLists.txt file for QtExt library
#
# Note: This CMakeLists.txt file is not for stand-alone builds.
#       Requires toplevel CMakeLists.txt file.

project( QtExt )

# include directories
include_directories(
	${PROJECT_SOURCE_DIR}/src			# needed so that ui-generated header files find our own headers
	${PROJECT_SOURCE_DIR}/../IBK/src
	${Qt6Core_INCLUDE_DIRS}
	${Qt6Gui_INCLUDE_DIRS}
	${Qt6Widgets_INCLUDE_DIRS}
	${Qt6PrintSupport_INCLUDE_DIRS}
	${Qt6Network_INCLUDE_DIRS}
	${Qt6Svg_INCLUDE_DIRS}
)


# collect a list of all source files
file( GLOB LIB_SRCS ${PROJECT_SOURCE_DIR}/src/*.cpp )

# collect a list of all header files (to be used in MOC compiler)
file( GLOB LIB_HDRS ${PROJECT_SOURCE_DIR}/src/*.h )

# collect a list of all form files
file( GLOB LIB_UIS  ${PROJECT_SOURCE_DIR}/src/*.ui )

# set resource files
set( LIB_QRCS       ${PROJECT_SOURCE_DIR}/resources/QtExt.qrc )

# run rcc, uic and moc compilers automatically as needed
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# add build target for library
add_library( ${PROJECT_NAME} STATIC
	${LIB_SRCS}
	${LIB_HDRS}
	${LIB_UIS}
	${LIB_QRCS}
)

# precompiled headers
target_precompile_headers(${PROJECT_NAME} PUBLIC ${PROJECT_SOURCE_DIR}/src/QtExt_headers.h)

