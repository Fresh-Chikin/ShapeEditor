#ifndef POLYGONSHAPE_H
#define POLYGONSHAPE_H

#include "shape.h"

class SHAPELIB_EXPORT PolygonShape : public Shape
{
    Q_OBJECT
public:
    PolygonShape();
    PolygonShape(const QPointF &center, const QVector<QPointF> &vertices);

    QString shapeType() const override { return SHAPE_TYPE_POLYGON; }
    QJsonObject toJson() const override;
    void fromJson(const QJsonObject &json) override;
    void draw(QPainter *painter) override;
    ShapeInterface* clone(const QPointF &newCenter) const override;
};

#endif // POLYGONSHAPE_H