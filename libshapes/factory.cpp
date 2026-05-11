#include "shapelib.h"
#include "polygonshape.h"
#include "circleshape.h"
#include "groupshape.h"
#include "polylineshape.h"
#include "customshape.h"

Shape* createShape(const QString &type, const QPointF &center, const QJsonObject &params)
{
    if (type == "PolygonShape") {
    QVector<QPointF> verts;
    QJsonArray pointsArr = params["points"].toArray();
    for (const QJsonValue &val : pointsArr) {
        QJsonArray point = val.toArray();
        if (point.size() >= 2)
            verts.append(QPointF(point[0].toDouble(), point[1].toDouble()));
    }
    if (verts.isEmpty())
        verts = {QPointF(-60,-40), QPointF(60,-40), QPointF(60,40), QPointF(-60,40)};
    return new PolygonShape(center, verts);
}
    else if (type == "CircleShape") {
        qreal w = params.value("width").toDouble(100);
        qreal h = params.value("height").toDouble(60);
        return new CircleShape(center, w, h);
    }
    else if (type == "GroupShape") {
        return new GroupShape(center, {}, "");
    }
    else if (type == "PolylineShape") {
    QVector<QPointF> points;
    QJsonArray pointsArr = params["points"].toArray();
    for (const QJsonValue &val : pointsArr) {
        QJsonArray point = val.toArray();
        if (point.size() >= 2)
            points.append(QPointF(point[0].toDouble(), point[1].toDouble()));
    }
    bool closed = params["closed"].toBool(true);
    PolylineShape* poly = new PolylineShape(points.isEmpty() ? QPointF() : points.first());
    for (int i = 1; i < points.size(); ++i)
        poly->addPoint(points[i]);
    if (closed && points.size() >= 3)
        poly->closePolyline();
    return poly;
} else if (type == "CustomShape") {
    QVector<QPointF> verts;
    QJsonArray pointsArr = params["vertices"].toArray();
    for (const QJsonValue &val : pointsArr) {
        QJsonArray point = val.toArray();
        if (point.size() >= 2)
            verts.append(QPointF(point[0].toDouble(), point[1].toDouble()));
    }
    QString name = params["name"].toString();
    return new CustomShape(center, verts, name);
}
    // Добавьте другие типы, если нужно
    return nullptr;
}

void destroyShape(Shape* shape)
{
    delete shape;
}