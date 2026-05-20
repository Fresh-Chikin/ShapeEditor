#ifndef POLYLINESHAPE_H
#define POLYLINESHAPE_H

#include "shape.h"

class SHAPELIB_EXPORT PolylineShape : public Shape
{
    Q_OBJECT
public:
    explicit PolylineShape(const QPointF &startPoint);
    PolylineShape();

    QString shapeType() const override { return SHAPE_TYPE_POLYLINE; }
    QJsonObject toJson() const override;
    void fromJson(const QJsonObject &json) override;
    void draw(QPainter *painter) override;
    void addPoint(const QPointF &point);
    void closePolyline();
    bool isClosed() const { return m_closed; }

    ShapeInterface* clone(const QPointF &newCenter) const override;

private:
    bool m_closed = false;
};

#endif // POLYLINESHAPE_H