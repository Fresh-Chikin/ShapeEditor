#ifndef POLYLINESHAPE_H
#define POLYLINESHAPE_H

#include "shape.h"

class PolylineShape : public Shape
{
public:
    PolylineShape(const QPointF &startPoint);
    void addPoint(const QPointF &point);
    void closePolyline(); // замыкает (добавляет отрезок от последней к первой)

    void draw(QPainter *painter) override;
    int sideCount() const override { return m_closed ? m_points.size() : m_points.size() - 1; }
    bool isClosed() const { return m_closed; }

protected:
    void updateRelativePoints() override;

private:
    bool m_closed;
};

#endif // POLYLINESHAPE_H