#!/bin/bash


# Build script for building the DXFImportPlugin and all dependend libraries (Linux and macOS)

# Command line options:
#   [reldeb|release|debug]		build type
#   [2 [1..n]]					cpu count
#   [verbose]					enable cmake to call verbose makefiles
#   [-DVAR=VALUE]				passed through to cmake
#   []

CMAKELISTSDIR=$(pwd)
BUILDDIR="bb"

# detect platform
if [[ "$(uname)" == "Darwin" ]]; then
	IS_MAC=1
	PLUGIN_FILE="libDXFImportPlugin.dylib"
	BUILD_DIR_SUFFIX="clang"
	MAKE_CPUCOUNT="$(sysctl -n hw.ncpu)"
else
	IS_MAC=0
	PLUGIN_FILE="libDXFImportPlugin.so"
	BUILD_DIR_SUFFIX="gcc"
	MAKE_CPUCOUNT="8"
fi

# set defaults
CMAKE_BUILD_TYPE=" -DCMAKE_BUILD_TYPE:STRING=RelWithDebInfo"
COMPILER=""
SKIP_TESTS="false"
DISABLE_GUI=0

# Qt installed via aqtinstall (see ~/install-qt-6.9.3.sh).
# Override AQT_QT_VERSION / AQT_QT_PREFIX in the environment to point at a different install.
AQT_QT_VERSION="${AQT_QT_VERSION:-6.9.3}"
if [ $IS_MAC -eq 1 ]; then
	AQT_QT_PREFIX="${AQT_QT_PREFIX:-$HOME/Qt/${AQT_QT_VERSION}/macos}"
else
	AQT_QT_PREFIX="${AQT_QT_PREFIX:-$HOME/Qt/${AQT_QT_VERSION}/gcc_64}"
fi

if [ -d "$AQT_QT_PREFIX" ]; then
	echo "Using aqt Qt at $AQT_QT_PREFIX"
	export PATH="$AQT_QT_PREFIX/bin:$PATH"
	export CMAKE_PREFIX_PATH="$AQT_QT_PREFIX${CMAKE_PREFIX_PATH:+:$CMAKE_PREFIX_PATH}"
	export QT_PLUGIN_PATH="$AQT_QT_PREFIX/plugins"
	export QML2_IMPORT_PATH="$AQT_QT_PREFIX/qml"
	if [ $IS_MAC -eq 0 ]; then
		export LD_LIBRARY_PATH="$AQT_QT_PREFIX/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
		# bake aqt-Qt into the binary's RPATH so it does not silently fall back to system Qt (Fedora ships 6.11)
		CMAKE_OPTIONS="$CMAKE_OPTIONS -DCMAKE_BUILD_RPATH=$AQT_QT_PREFIX/lib -DCMAKE_INSTALL_RPATH=$AQT_QT_PREFIX/lib -DCMAKE_BUILD_WITH_INSTALL_RPATH=ON"
	fi
	# on macOS the plugin resolves the Qt frameworks through the host application (SIM-VICUS.app),
	# see the APPLE section in CMakeLists.txt
else
	echo "WARN: $AQT_QT_PREFIX not found, falling back to legacy/system Qt paths"
	# legacy fallback (mac brew + old aqt locations)
	export PATH=~/Qt/5.15.2/gcc_64/bin:~/Qt/5.15.2/clang_64/bin:~/Qt/5.11.3/gcc_64/bin:~/Qt/5.11.3/clang_64/bin:$PATH
	if [ $IS_MAC -eq 1 ] && command -v brew >/dev/null 2>&1 && [ -d "$(brew --prefix)/opt/qt" ]; then
		export CMAKE_PREFIX_PATH="$(brew --prefix)/opt/qt${CMAKE_PREFIX_PATH:+:$CMAKE_PREFIX_PATH}"
	fi
fi

# parse parameters, except gprof and threadchecker
for var in "$@"
do

    # pass cmake cache definitions through, e.g. -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
    if [[ $var = -D* ]];
    then
		CMAKE_OPTIONS="$CMAKE_OPTIONS $var"
		continue
    fi

    if [[ $var = *[[:digit:]]* ]];
    then
		MAKE_CPUCOUNT=$var
		echo "Using $MAKE_CPUCOUNT CPUs for compilation"
    fi

    if [[ $var = "debug"  ]];
    then
		CMAKE_BUILD_TYPE=" -DCMAKE_BUILD_TYPE:STRING=Debug"
		echo "Debug build..."
    fi

    if [[ $var = "release"  ]];
    then
		CMAKE_BUILD_TYPE=" -DCMAKE_BUILD_TYPE:STRING=Release"
		echo "Release build..."
    fi

    if [[ $var = "reldeb"  ]];
    then
		CMAKE_BUILD_TYPE=" -DCMAKE_BUILD_TYPE:STRING=RelWithDebInfo"
		echo "RelWithDebInfo build..."
    fi

    if [[ $var = "gcc"  && $COMPILER = "" ]];
    then
		COMPILER="gcc"
		BUILD_DIR_SUFFIX="gcc"
		echo "GCC compiler build..."
		CMAKE_COMPILER_OPTIONS=""
	  fi

    if [[ $var = "verbose"  ]];
  	then
		CMAKE_OPTIONS="$CMAKE_OPTIONS -DCMAKE_VERBOSE_MAKEFILE:BOOL=ON"
	  fi

done

# create build dir if not exists
BUILDDIR=$BUILDDIR-$BUILD_DIR_SUFFIX
if [ ! -d $BUILDDIR ]; then
    mkdir -p $BUILDDIR
fi

cd $BUILDDIR && cmake $CMAKE_OPTIONS $CMAKE_BUILD_TYPE $CMAKE_COMPILER_OPTIONS $CMAKELISTSDIR && make -j$MAKE_CPUCOUNT || exit 1

cd $CMAKELISTSDIR &&
mkdir -p ../../bin/release &&
echo "*** Copying $PLUGIN_FILE to bin/release ***" &&
if [ -e $BUILDDIR/DXFImportPlugin/$PLUGIN_FILE ]
then
	rm -rf ../../bin/release/$PLUGIN_FILE
	cp $BUILDDIR/DXFImportPlugin/$PLUGIN_FILE ../../bin/release/$PLUGIN_FILE &&
	echo "All files copied successfully."
else
	echo "ERROR: $BUILDDIR/DXFImportPlugin/$PLUGIN_FILE not found" >&2
	exit 1
fi
