######################################################################
# egs_brachy_GUI — qmake project file (Qt 5 and Qt 6)
######################################################################

QT += widgets
QT += charts
LIBS += -lz
TEMPLATE = app
TARGET = ../eb_gui
INCLUDEPATH += .

CONFIG += c++17
# Prefer a plain executable (../eb_gui) over an .app bundle on macOS
CONFIG -= app_bundle

DEFINES += QT_DEPRECATED_WARNINGS
# With Qt 6, fail the build on APIs deprecated before Qt 6.0 (Qt 5 builds
# still need some of them, see qtcompat.h)
greaterThan(QT_MAJOR_VERSION, 5): DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000

# Input
HEADERS += data.h \
           qtcompat.h \
           interface.h \
           data/DICOM.h \
           data/dose.h \
           data/egsphant.h \
           data/input.h \
           GUI/appInterface.h \
           GUI/doseInterface.h \
           GUI/ebInterface.h \
           GUI/phantInterface.h \
           GUI/sourceInterface.h \
           libraries/gzstream.h
SOURCES += data.cpp \
           interface.cpp \
           main.cpp \
           data/database.cpp \
           data/DICOM.cpp \
           data/dose.cpp \
           data/egsphant.cpp \
           data/input.cpp \
           GUI/appInterface.cpp \
           GUI/doseInterface.cpp \
           GUI/ebInterface.cpp \
           GUI/phantInterface.cpp \
           GUI/sourceInterface.cpp \
           libraries/gzstream.cpp
