#include "circleshape.h"
#include <QPainter>
#include <QPainterPath>
#include <QLineF>
#include "shape.h"

CircleShape::CircleShape(const QPointF &center, qreal radius)
    : m_radius(radius), m_centerOffset(0, 0)
{
    m_anchorPoint = center;
    m_points.resize(1); // одна точка - центр
    m_points[0] = center;
    updateRelativePoints();

    edgeColors.fill(Qt::black, 1);
    edgeWidths.fill(2, 1);
    fill = false;
    fillColor = Qt::white;
}

QRectF CircleShape::boundingRect() const
{
    QPointF center = m_anchorPoint + m_centerOffset;
    return QRectF(center.x() - m_radius, center.y() - m_radius,
                  2 * m_radius, 2 * m_radius);
}

void CircleShape::draw(QPainter *painter)
{
    QPointF center = m_anchorPoint + m_centerOffset;
    QPen pen(edgeColors[0]);
    pen.setWidth(edgeWidths[0]);
    painter->setPen(pen);
    painter->setBrush(fill ? QBrush(fillColor) : Qt::NoBrush);
    painter->drawEllipse(center, m_radius, m_radius);
}

bool CircleShape::hitTest(const QPointF &point) const
{
    QPointF center = m_anchorPoint + m_centerOffset;
    qreal dist = QLineF(center, point).length();
    return dist <= m_radius + 2; // допуск для удобства выделения
}

int CircleShape::hitTestVertex(const QPointF &point) const
{
    QPointF center = m_anchorPoint + m_centerOffset;
    qreal dist = QLineF(center, point).length();
    if (dist <= HANDLE_SIZE)
        return 0; // одна "вершина" - центр
    return -1;
}

bool CircleShape::hitTestAnchor(const QPointF &point) const
{
    QRectF anchorRect(m_anchorPoint.x() - HANDLE_SIZE/2,
                      m_anchorPoint.y() - HANDLE_SIZE/2,
                      HANDLE_SIZE, HANDLE_SIZE);
    return anchorRect.contains(point);
}

void CircleShape::moveBy(qreal dx, qreal dy)
{
    prepareGeometryChange();
    m_anchorPoint += QPointF(dx, dy);
    m_points[0] += QPointF(dx, dy); // центр тоже смещается
    update();
}

void CircleShape::moveAnchor(const QPointF &newAnchor)
{
    QPointF oldAnchor = m_anchorPoint;
    QPointF center = oldAnchor + m_centerOffset; // абсолютный центр (не меняется)
    prepareGeometryChange();
    m_anchorPoint = newAnchor;
    m_centerOffset = center - newAnchor; // новое смещение
    m_points[0] = center; // центр остаётся на месте
    updateRelativePoints();
    update();
}

void CircleShape::moveVertex(int index, const QPointF &newPos)
{
    if (index != 0) return;
    QPointF center = m_anchorPoint + m_centerOffset;
    qreal newRadius = QLineF(center, newPos).length();
    if (newRadius > 1) {
        setRadius(newRadius);
    }
}

void CircleShape::setRadius(qreal r)
{
    prepareGeometryChange();
    m_radius = r;
    update();
}

void CircleShape::updateRelativePoints()
{
    m_relativePoints.clear();
    m_relativePoints.append(m_centerOffset);
}

void CircleShape::scaleBySide(Handle /*side*/, const QPointF &from, const QPointF &to, bool /*keepProportion*/)
{
    QPointF center = m_anchorPoint + m_centerOffset;
    qreal startDist = QLineF(center, from).length();
    qreal newDist = QLineF(center, to).length();
    if (startDist > 0) {
        qreal factor = newDist / startDist;
        setRadius(m_radius * factor);
    }
}

Shape* CircleShape::clone(const QPointF &newCenter) const
{
    CircleShape *c = new CircleShape(newCenter, m_radius);
    c->edgeColors = edgeColors;
    c->edgeWidths = edgeWidths;
    c->fill = fill;
    c->fillColor = fillColor;
    c->m_centerOffset = m_centerOffset;
    return c;
}