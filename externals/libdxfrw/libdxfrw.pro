TEMPLATE = lib

TARGET = libdxfrw

# this pri must be sourced from all our libraries,
# it contains all functions defined for casual libraries
include( ../IBK/IBK.pri )

LIBS += -lIBK

INCLUDEPATH = \
	../IBK/src

INCLUDEPATH += \
	../IBK/src

HEADERS += \
	src/drw_acis.h \
	src/drw_base.h \
	src/drw_classes.h \
	src/drw_datastorage.h \
	src/drw_entities.h \
	src/drw_header.h \
	src/drw_interface.h \
	src/drw_objects.h \
	src/handle_allocator.h \
	src/libdwgr.h \
	src/libdxfrw.h \
	src/main_doc.h \
	src/intern/drw_cptable932.h \
	src/intern/drw_cptable936.h \
	src/intern/drw_cptable949.h \
	src/intern/drw_cptable950.h \
	src/intern/drw_cptables.h \
	src/intern/drw_dbg.h \
	src/intern/drw_reserve.h \
	src/intern/drw_textcodec.h \
	src/intern/dwg_dxf_output_transaction.h \
	src/intern/dwg_fixed_handles.h \
	src/intern/dwgbuffer.h \
	src/intern/dwgbufferw.h \
	src/intern/dwgobjectframe.h \
	src/intern/dwgreader.h \
	src/intern/dwgreader15.h \
	src/intern/dwgreader18.h \
	src/intern/dwgreader21.h \
	src/intern/dwgreader24.h \
	src/intern/dwgreader27.h \
	src/intern/dwgreader32.h \
	src/intern/dwgreaderR11.h \
	src/intern/dwgreaderR1_40.h \
	src/intern/dwgsafety.h \
	src/intern/dwgutil.h \
	src/intern/dwgwriter.h \
	src/intern/dwgwriter15.h \
	src/intern/dwgwriter18.h \
	src/intern/dwgwriter21.h \
	src/intern/dwgwriter24.h \
	src/intern/dwgwriter27.h \
	src/intern/dwgwriter32.h \
	src/intern/dwgwriterlayoutvalidation.h \
	src/intern/dxfparserlimits.h \
	src/intern/dxfreader.h \
	src/intern/dxfwriter.h \
	src/intern/proxygraphicdecoder.h \
	src/intern/rscodec.h

SOURCES += \
	src/drw_acis.cpp \
	src/drw_base.cpp \
	src/drw_classes.cpp \
	src/drw_datastorage.cpp \
	src/drw_entities.cpp \
	src/drw_header.cpp \
	src/drw_objects.cpp \
	src/libdwgr.cpp \
	src/libdxfrw.cpp \
	src/intern/drw_dbg.cpp \
	src/intern/drw_textcodec.cpp \
	src/intern/dwg_dxf_output_transaction.cpp \
	src/intern/dwgbuffer.cpp \
	src/intern/dwgbufferw.cpp \
	src/intern/dwgobjectframe.cpp \
	src/intern/dwgreader.cpp \
	src/intern/dwgreader15.cpp \
	src/intern/dwgreader18.cpp \
	src/intern/dwgreader21.cpp \
	src/intern/dwgreader24.cpp \
	src/intern/dwgreader27.cpp \
	src/intern/dwgreader32.cpp \
	src/intern/dwgreaderR11.cpp \
	src/intern/dwgreaderR1_40.cpp \
	src/intern/dwgutil.cpp \
	src/intern/dwgwriter15.cpp \
	src/intern/dwgwriter18.cpp \
	src/intern/dwgwriter21.cpp \
	src/intern/dwgwriter24.cpp \
	src/intern/dwgwriter27.cpp \
	src/intern/dwgwriter32.cpp \
	src/intern/dwgwriterlayoutvalidation.cpp \
	src/intern/dxfreader.cpp \
	src/intern/dxfwriter.cpp \
	src/intern/proxygraphicdecoder.cpp \
	src/intern/rscodec.cpp

# libdxfrw (LibreCAD version) requires C++17
CONFIG += c++17

QMAKE_CXXFLAGS += -Wall

