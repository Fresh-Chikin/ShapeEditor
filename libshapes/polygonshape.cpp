#include "polygonshape.h"
#include <QPainter>
#include <QPolygonF>
#include <QJsonArray>

PolygonShape::PolygonShape() : PolygonShape(QPointF(), QVector<QPointF>()) {}

PolygonShape::PolygonShape(const QPointF &center, const QVector<QPointF> &vertices)
{
    m_anchorPoint = center;
    m_points.resize(vertices.size());
    for (int i = 0; i < vertices.size(); ++i)
        m_points[i] = center + vertices[i];
    updateRelativePoints();
    edgeColors.fill(Qt::black, vertices.size());
    edgeWidths.fill(2, vertices.size());
    fill = false;
    fillColor = Qt::white;
    m_name = "Многоугольник";
}

void PolygonShape::draw(QPainter *painter)
{
    if (m_points.size() < 3) return;
    if (fill) {
        QPainterPath path;
        path.addPolygon(QPolygonF(m_points));
        painter->fillPath(path, QBrush(fillColor));
    }
    QPen pen(Qt::black);
    pen.setWidth(2);
    painter->setPen(pen);
    painter->drawPolygon(QPolygonF(m_points));
}

QJsonObject PolygonShape::toJson() const
{
    QJsonObject obj;
    obj["type"] = shapeType();
    obj["name"] = m_name;
    obj["id"] = m_id;
    QJsonArray pointsArr;
    for (const QPointF &p : m_points)
        pointsArr.append(pointToJson(p));
    obj["points"] = pointsArr;
    obj["anchorPoint"] = pointToJson(m_anchorPoint);
    obj["fill"] = fill;
    obj["fillColor"] = fillColor.name();
    QJsonArray colorsArr;
    for (const QColor &c : edgeColors)
        colorsArr.append(c.name());
    obj["edgeColors"] = colorsArr;
    QJsonArray widthsArr;
    for (int w : edgeWidths)
        widthsArr.append(w);
    obj["edgeWidths"] = widthsArr;
    return obj;
}

void PolygonShape::fromJson(const QJsonObject &obj)
{
    m_name = obj["name"].toString();
    m_id = obj["id"].toInt();
    QJsonArray pointsArr = obj["points"].toArray();
    m_points.clear();
    for (const QJsonValue &v : pointsArr)
        m_points.append(jsonToPoint(v.toArray()));
    m_anchorPoint = jsonToPoint(obj["anchorPoint"].toArray());
    fill = obj["fill"].toBool();
    fillColor = QColor(obj["fillColor"].toString());
    edgeColors.clear();
    QJsonArray colorsArr = obj["edgeColors"].toArray();
    for (const QJsonValue &v : colorsArr)
        edgeColors.append(QColor(v.toString()));
    edgeWidths.clear();
    QJsonArray widthsArr = obj["edgeWidths"].toArray();
    for (const QJsonValue &v : widthsArr)
        edgeWidths.append(v.toInt());
    updateRelativePoints();
    update();
}

ShapeInterface* PolygonShape::clone(const QPointF &newCenter) const
{
    PolygonShape *p = new PolygonShape(newCenter, m_relativePoints);
    for (int i = 0; i < edgeColors.size(); ++i) {
        p->setEdgeColor(i, edgeColors[i]);
        p->setEdgeWidth(i, edgeWidths[i]);
    }
    p->setFill(fill);
    p->setFillColor(fillColor);
    return p;
}