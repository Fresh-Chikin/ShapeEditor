#include "circleshape.h"
#include <QPainter>
#include <QtMath>
#include <QJsonArray>

CircleShape::CircleShape() : CircleShape(QPointF(), 100, 60) {}

CircleShape::CircleShape(const QPointF &center, qreal width, qreal height)
    : m_width(width), m_height(height), m_rotationAngle(0), m_centerOffset(0,0)
{
    m_anchorPoint = center;
    fill = false;
    fillColor = Qt::white;
    edgeColors = {Qt::black};
    edgeWidths = {2};
    m_name = "Эллипс";
    updateFocusesFromGeometry();
    updateRelativePoints();
}

void CircleShape::draw(QPainter *painter)
{
    painter->save();
    QPointF center = m_anchorPoint + m_centerOffset;
    painter->translate(center);
    painter->rotate(m_rotationAngle);
    QPen pen(edgeColors[0]);
    pen.setWidth(edgeWidths[0]);
    painter->setPen(pen);
    painter->setBrush(fill ? QBrush(fillColor) : Qt::NoBrush);
    painter->drawEllipse(QPointF(0,0), m_width/2, m_height/2);
    painter->restore();
}

void CircleShape::moveVertex(int index, const QPointF &newPos)
{
    QPointF center = m_anchorPoint + m_centerOffset;
    qreal rx = m_width/2, ry = m_height/2;
    QRectF rect(center.x() - rx, center.y() - ry, m_width, m_height);
    QPointF newCenter;
    switch (index) {
    case 0: // top-left
        newCenter = QPointF((rect.right() + newPos.x())/2, (rect.bottom() + newPos.y())/2);
        setWidth(rect.right() - newPos.x());
        setHeight(rect.bottom() - newPos.y());
        break;
    case 1: // top-right
        newCenter = QPointF((rect.left() + newPos.x())/2, (rect.bottom() + newPos.y())/2);
        setWidth(newPos.x() - rect.left());
        setHeight(rect.bottom() - newPos.y());
        break;
    case 2: // bottom-right
        newCenter = QPointF((rect.left() + newPos.x())/2, (rect.top() + newPos.y())/2);
        setWidth(newPos.x() - rect.left());
        setHeight(newPos.y() - rect.top());
        break;
    case 3: // bottom-left
        newCenter = QPointF((rect.right() + newPos.x())/2, (rect.top() + newPos.y())/2);
        setWidth(rect.right() - newPos.x());
        setHeight(newPos.y() - rect.top());
        break;
    default: return;
    }
    QPointF delta = newCenter - (m_anchorPoint + m_centerOffset);
    m_anchorPoint += delta;
    updateRelativePoints();
    update();
}

QJsonObject CircleShape::toJson() const
{
    QJsonObject obj;
    obj["type"] = shapeType();
    obj["name"] = m_name;
    obj["id"] = m_id;
    obj["width"] = m_width;
    obj["height"] = m_height;
    obj["rotationAngle"] = m_rotationAngle;
    obj["centerOffset"] = pointToJson(m_centerOffset);
    obj["anchorPoint"] = pointToJson(m_anchorPoint);
    obj["fill"] = fill;
    obj["fillColor"] = fillColor.name();
    obj["edgeColors"] = QJsonArray{edgeColors[0].name()};
    obj["edgeWidths"] = QJsonArray{edgeWidths[0]};
    obj["relativeFocus1"] = pointToJson(m_relativeFocus1);
    return obj;
}

void CircleShape::fromJson(const QJsonObject &obj)
{
    m_name = obj["name"].toString();
    m_id = obj["id"].toInt();
    m_width = obj["width"].toDouble();
    m_height = obj["height"].toDouble();
    m_rotationAngle = obj["rotationAngle"].toDouble();
    m_centerOffset = jsonToPoint(obj["centerOffset"].toArray());
    m_anchorPoint = jsonToPoint(obj["anchorPoint"].toArray());
    fill = obj["fill"].toBool();
    fillColor = QColor(obj["fillColor"].toString());
    edgeColors[0] = QColor(obj["edgeColors"].toArray()[0].toString());
    edgeWidths[0] = obj["edgeWidths"].toArray()[0].toInt();
    m_relativeFocus1 = jsonToPoint(obj["relativeFocus1"].toArray());
    updateFocusesFromGeometry();
    updateRelativePoints();
    update();
}

ShapeInterface* CircleShape::clone(const QPointF &newCenter) const
{
    CircleShape *c = new CircleShape(newCenter, m_width, m_height);
    c->setEdgeColor(0, edgeColors[0]);
    c->setEdgeWidth(0, edgeWidths[0]);
    c->setFill(fill);
    c->setFillColor(fillColor);
    c->m_centerOffset = m_centerOffset;
    c->setRotationAngle(m_rotationAngle);
    c->setRelativeWorldFocus1(m_relativeFocus1);
    return c;
}

void CircleShape::setWidth(double w) { m_width = w; updateFocusesFromGeometry(); update(); }
void CircleShape::setHeight(double h) { m_height = h; updateFocusesFromGeometry(); update(); }
void CircleShape::setRotationAngle(double angle) { m_rotationAngle = angle; updateFocusesFromGeometry(); update(); }
void CircleShape::setLineWidth(int width) { edgeWidths[0] = width; update(); }
void CircleShape::setRelativeWorldFocus1(const QPointF &focus) { m_relativeFocus1 = focus; updateFocusesFromGeometry(); update(); }

void CircleShape::updateFocusesFromGeometry()
{
    // Для эллипса вычисляем фокусы (упрощённо)
    qreal a = m_width/2, b = m_height/2;
    qreal c = qSqrt(qAbs(a*a - b*b));
    m_relativeFocus1 = QPointF(c, 0);
    m_relativeFocus2 = QPointF(-c, 0);
    qreal rad = m_rotationAngle * M_PI / 180.0;
    qreal cosA = cos(rad), sinA = sin(rad);
    QPointF center = m_anchorPoint + m_centerOffset;
    m_focus1 = center + QPointF(c*cosA, c*sinA);
    m_focus2 = center + QPointF(-c*cosA, -c*sinA);
}