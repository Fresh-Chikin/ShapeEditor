#ifndef POLYLINESHAPE_H
#define POLYLINESHAPE_H

#include "shape.h"

class PolylineShape : public Shape
{
    Q_OBJECT
public:
    explicit PolylineShape(const QPointF &startPoint);
    void addPoint(const QPointF &point);
    void closePolyline(); // замыкает ломаную

    void draw(QPainter *painter) override;
    int sideCount() const override { return m_closed ? m_points.size() : m_points.size() - 1; }
    bool isClosed() const { return m_closed; }
    const QVector<QPointF>& points() const { return m_points; }

    void save(QTextStream &out) const override;
void load(QTextStream &in) override;
QString itemType() const override { return "PolylineShape"; }

    qreal vertexAngle(int index) const override;

    Shape* clone(const QPointF &newCenter) const override;

protected:
    void updateRelativePoints() override;

private:
    bool m_closed;
};

#endif // POLYLINESHAPE_H