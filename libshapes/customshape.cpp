#include "customshape.h"

CustomShape::CustomShape(const QPointF &center)
    : PolygonShape(center, QVector<QPointF>()), m_name("Custom") {}

CustomShape::CustomShape(const QPointF &center, const QVector<QPointF> &vertices, const QString &name)
    : PolygonShape(center, vertices), m_name(name) {}

ShapeInterface* CustomShape::clone(const QPointF &newCenter) const
{
    CustomShape *c = new CustomShape(newCenter, m_relativePoints, m_name);
    for (int i = 0; i < edgeColors.size(); ++i) {
        c->setEdgeColor(i, edgeColors[i]);
        c->setEdgeWidth(i, edgeWidths[i]);
    }
    c->setFill(fill);
    c->setFillColor(fillColor);
    return c;
}