/*
################################################################################
#
#  egs_brachy_GUI qtcompat.h
#
#  Small shims so that the same sources build against both Qt 5 and Qt 6.
#
################################################################################
*/

#ifndef QTCOMPAT_H
#define QTCOMPAT_H

#include <QtGlobal>
#include <QString>

// QString::SkipEmptyParts was replaced by Qt::SkipEmptyParts in Qt 5.14 and
// removed in Qt 6
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
    #define EB_SKIP_EMPTY_PARTS Qt::SkipEmptyParts
#else
    #define EB_SKIP_EMPTY_PARTS QString::SkipEmptyParts
#endif

// QSignalMapper::mapped(int) was renamed to mappedInt(int) in Qt 5.15 and the
// old overload was removed in Qt 6
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
    #define EB_SIGNAL_MAPPED_INT SIGNAL(mappedInt(int))
#else
    #define EB_SIGNAL_MAPPED_INT SIGNAL(mapped(int))
#endif

#endif
