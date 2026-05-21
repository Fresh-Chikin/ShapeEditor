#include "customshape.h"

CustomShape::CustomShape(const QPointF &center, const QVector<QPointF> &vertices, const QString &name)
    : PolygonShape(center, vertices)
{
    setName(name);   
}