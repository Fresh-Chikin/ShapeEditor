#include "polylineshape.h"
#include <QPainter>
#include <QJsonArray>

PolylineShape::PolylineShape(const QPointF &startPoint)
{
    m_anchorPoint = startPoint;
    m_points.append(startPoint);
    updateRelativePoints();
    edgeColors = {Qt::black};
    edgeWidths = {2};
    m_fill = false;
    m_fillColor = Qt::white;
    m_name = "Ломаная";
}

PolylineShape::PolylineShape() : PolylineShape(QPointF()) {}

void PolylineShape::addPoint(const QPointF &point)
{
    prepareGeometryChange();
    m_points.append(point);
    edgeColors.append(Qt::black);
    edgeWidths.append(2);
    updateRelativePoints();
    update();
}

void PolylineShape::closePolyline()
{
    if (m_closed || m_points.size() < 3) return;
    m_closed = true;
    update();
}

void PolylineShape::draw(QPainter *painter)
{
    if (m_points.size() < 2) return;
    QPen pen(edgeColors[0]);
    pen.setWidth(edgeWidths[0]);
    painter->setPen(pen);
    for (int i = 0; i < m_points.size() - 1; ++i)
        painter->drawLine(m_points[i], m_points[i+1]);
    if (m_closed && m_points.size() >= 3)
        painter->drawLine(m_points.last(), m_points.first());
}



QJsonObject PolylineShape::toJson() const
{
    QJsonObject obj;
    obj["type"] = shapeType();
    obj["name"] = m_name;
    obj["id"] = m_id;
    obj["closed"] = m_closed;
    QJsonArray pointsArr;
    for (const QPointF &p : m_points)
        pointsArr.append(pointToJson(p));
    obj["points"] = pointsArr;
    obj["anchorPoint"] = pointToJson(m_anchorPoint);
    obj["edgeColors"] = QJsonArray{edgeColors[0].name()};
    obj["edgeWidths"] = QJsonArray{edgeWidths[0]};
    return obj;
}

void PolylineShape::fromJson(const QJsonObject &obj)
{
    m_name = obj["name"].toString();
    m_id = obj["id"].toInt();
    m_closed = obj["closed"].toBool();
    QJsonArray pointsArr = obj["points"].toArray();
    m_points.clear();
    for (const QJsonValue &v : pointsArr)
        m_points.append(jsonToPoint(v.toArray()));
    m_anchorPoint = jsonToPoint(obj["anchorPoint"].toArray());
    edgeColors[0] = QColor(obj["edgeColors"].toArray()[0].toString());
    edgeWidths[0] = obj["edgeWidths"].toArray()[0].toInt();
    updateRelativePoints();
    update();
}

ShapeInterface* PolylineShape::clone(const QPointF &newCenter) const
{
    PolylineShape *p = new PolylineShape(newCenter);
    for (int i = 1; i < m_points.size(); ++i)
        p->addPoint(m_points[i] - m_anchorPoint + newCenter);
    p->setEdgeColor(0, edgeColors[0]);
    p->setEdgeWidth(0, edgeWidths[0]);
    p->setFill(fill);
    p->setFillColor(m_fillColor);
    if (m_closed) p->closePolyline();
    return p;
}