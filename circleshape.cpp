#include "circleshape.h"
#include <QPainter>

CircleShape::CircleShape(const QPointF &center, qreal radius)
    : m_radius(radius), m_centerOffset(0, 0)
{
    m_anchorPoint = center;

    // Для круга у нас одна "вершина" — центр (используется для маркера)
    m_points.resize(1);
    m_points[0] = center;

    updateRelativePoints();

    edgeColors.fill(Qt::black, 1);
    edgeWidths.fill(2, 1);
    fill = false;
    fillColor = Qt::white;
}

void CircleShape::draw(QPainter *painter)
{
    QPen pen(edgeColors[0]);
    pen.setWidth(edgeWidths[0]);
    painter->setPen(pen);

    QPointF absoluteCenter = m_anchorPoint + m_centerOffset;
    painter->drawEllipse(absoluteCenter, m_radius, m_radius);

    if (fill) {
        painter->setBrush(QBrush(fillColor));
        painter->drawEllipse(absoluteCenter, m_radius, m_radius);
    }
}

void CircleShape::moveVertex(int index, const QPointF &newPos)
{
    if (index != 0) return;
    // Изменяем радиус: расстояние от центра до новой позиции
    QPointF center = m_anchorPoint + m_centerOffset;
    qreal newRadius = QLineF(center, newPos).length();
    if (newRadius > 1) {
        m_radius = newRadius;
        update();
    }
}