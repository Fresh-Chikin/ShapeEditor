#include "polylineshape.h"
#include <QPainter>
#include <QPainterPath>

PolylineShape::PolylineShape(const QPointF &startPoint)
    : m_closed(false)
{
    m_anchorPoint = startPoint;
    m_points.append(startPoint);
    updateRelativePoints();
    edgeColors.fill(Qt::black, 1);
    edgeWidths.fill(2, 1);
}

void PolylineShape::addPoint(const QPointF &point)
{
    prepareGeometryChange();
    m_points.append(point);
    int sides = m_points.size() - 1;
    edgeColors.resize(sides);
    edgeWidths.resize(sides);
    edgeColors[sides-1] = Qt::black;
    edgeWidths[sides-1] = 2;
    updateRelativePoints();
    update();
}

void PolylineShape::closePolyline()
{
    if (m_closed || m_points.size() < 3) return;
    m_closed = true;
    int sides = m_points.size(); // теперь сторон = вершин
    edgeColors.resize(sides);
    edgeWidths.resize(sides);
    edgeColors[sides-1] = Qt::black;
    edgeWidths[sides-1] = 2;
    update();
}

void PolylineShape::draw(QPainter *painter)
{
    int n = m_points.size();
    if (n < 2) return;

    // Рисуем отрезки
    for (int i = 0; i < n-1; ++i) {
        QPen pen(edgeColors[i]);
        pen.setWidth(edgeWidths[i]);
        pen.setCapStyle(Qt::RoundCap);
        painter->setPen(pen);
        painter->drawLine(m_points[i], m_points[i+1]);
    }
    if (m_closed && n > 2) {
        QPen pen(edgeColors.last());
        pen.setWidth(edgeWidths.last());
        painter->setPen(pen);
        painter->drawLine(m_points.last(), m_points.first());
    }

    if (fill && m_closed && n > 2) {
        QPainterPath path;
        path.addPolygon(QPolygonF(m_points));
        painter->fillPath(path, QBrush(fillColor));
    }
}

void PolylineShape::updateRelativePoints()
{
    m_relativePoints.clear();
    for (const QPointF &p : m_points)
        m_relativePoints.append(p - m_anchorPoint);
}