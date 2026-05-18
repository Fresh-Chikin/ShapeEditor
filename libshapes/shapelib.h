#ifndef SHAPELIB_H
#define SHAPELIB_H

#include "shape.h"
#include <QString>
#include <QPointF>
#include <QJsonObject>

#ifdef __cplusplus



extern "C" {
#endif

SHAPELIB_EXPORT Shape* createShape(const QString &type, const QPointF &center, const QJsonObject &params);
SHAPELIB_EXPORT void destroyShape(Shape* shape);
SHAPELIB_EXPORT void setCreateShapeFunc(Shape* (*func)(const QString&, const QPointF&, const QJsonObject&));
#ifdef __cplusplus
}
#endif

#endif // SHAPELIB_H