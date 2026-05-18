#ifndef POLYLINESHAPE_H
#define POLYLINESHAPE_H

#include "shape.h"
#include "shapelib_global.h"

class SHAPELIB_EXPORT PolylineShape : public Shape
{
    Q_OBJECT
public:
    explicit PolylineShape(const QPointF &startPoint);
    PolylineShape();
    ShapeType shapeType() const override { return ST_POLYLINE; }
    void addPoint(const QPointF &point);
    void closePolyline();

    QJsonObject toJson() const override;
    void fromJson(const QJsonObject &json) override;
    void draw(QPainter *painter) override;
    int sideCount() const override { return m_closed ? m_points.size() : m_points.size() - 1; }
    bool isClosed() const { return m_closed; }
    const QVector<QPointF>& points() const { return m_points; }

    QRectF boundingRect() const override;
    QString itemType() const override { return "PolylineShape"; }

    qreal sideLength(int index) const override;
    qreal vertexAngle(int index) const override;
    void setSideLength(int index, qreal newLength) override;
    void setVertexAngle(int index, qreal newAngle) override;
    void setEdgeWidth(int index, int width) override;

    Shape* clone(const QPointF &newCenter) const override;

    // Старые методы save/load – не переопределяют, можно убрать или оставить без override
    void save(QTextStream &out) const;
    void load(QTextStream &in);

protected:
    void updateRelativePoints() override;

private:
    bool m_closed;
};

#endif // POLYLINESHAPE_H