#ifndef POLYGONSHAPE_H
#define POLYGONSHAPE_H

#include "shape.h"
#include "shapelib_global.h"
#include <QJsonObject>
#include <QJsonArray>

class SHAPELIB_EXPORT PolygonShape : public Shape
{
public:
    PolygonShape();
    PolygonShape(const QPointF &center, const QVector<QPointF> &vertices);

ShapeType shapeType() const override { return ST_POLYGON; }

    void draw(QPainter *painter) override;
    int sideCount() const override { return m_points.size(); }
    QRectF boundingRect() const override;

    qreal sideLength(int index) const override;
    qreal vertexAngle(int index) const override;
    void setSideLength(int index, qreal newLength) override;
    void setVertexAngle(int index, qreal newAngle) override;
    void setEdgeWidth(int index, int width) override;
    void scaleBySide(Handle side, const QPointF &from, const QPointF &to, bool keepProportion) override;

    QJsonObject toJson() const override;
    void fromJson(const QJsonObject &json) override;
    QString itemType() const override { return "PolygonShape"; }
    Shape* clone(const QPointF &newCenter) const override;

    // Для ломаной (замкнутой)
    void addPoint(const QPointF &point);
    void closePolyline();
    bool isClosed() const { return m_closed; }

private:
    bool m_closed = true;
};

#endif // POLYGONSHAPE_H