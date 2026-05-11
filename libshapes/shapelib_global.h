#ifndef SHAPELIB_GLOBAL_H
#define SHAPELIB_GLOBAL_H

#include <QtCore/qglobal.h>

#if defined(SHAPELIB_LIBRARY)
#  define SHAPELIB_EXPORT Q_DECL_EXPORT
#else
#  define SHAPELIB_EXPORT Q_DECL_IMPORT
#endif

#endif // SHAPELIB_GLOBAL_H