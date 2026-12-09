#ifndef BASKETCOREEXPORT_H
#define BASKETCOREEXPORT_H

#include <QtCore/qglobal.h>

#if defined(BASKETCORE_LIBRARY)
#  define BASKETCORE_EXPORT Q_DECL_EXPORT
#else
#  define BASKETCORE_EXPORT Q_DECL_IMPORT
#endif

#endif
