#ifndef SHAPELIB_H
#define SHAPELIB_H

#include "shape.h"
#include <QString>
#include <QPointF>
#include <QJsonObject>

// Фабричные функции для создания и удаления фигур
#ifdef __cplusplus
extern "C" {
#endif

SHAPELIB_EXPORT Shape* createShape(const QString &type, const QPointF &center, const QJsonObject &params = QJsonObject());
SHAPELIB_EXPORT void destroyShape(Shape* shape);

#ifdef __cplusplus
}
#endif

#endif // SHAPELIB_H