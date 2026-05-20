#include "shapesplugin.h"
#include "circleshape.h"
#include "polygonshape.h"
#include "groupshape.h"
#include "polylineshape.h"
#include "customshape.h"

ShapeInterface* ShapesPlugin::createShape(const QString &type,
                                          const QPointF &center,
                                          const QJsonObject &data)
{
    ShapeInterface *shape = nullptr;
    if (type == SHAPE_TYPE_CIRCLE) {
        shape = new CircleShape(center);
    } else if (type == SHAPE_TYPE_POLYGON) {
        shape = new PolygonShape(center, QVector<QPointF>()); // конструктор без вершин
        // можно дополнить из data
    } else if (type == SHAPE_TYPE_GROUP) {
        shape = new GroupShape();
        shape->setAnchorPoint(center);
    } else if (type == SHAPE_TYPE_POLYLINE) {
        shape = new PolylineShape(center);
    } else if (type == SHAPE_TYPE_CUSTOM) {
        shape = new CustomShape(center);
    } else {
        return nullptr;
    }
    if (!data.isEmpty())
        shape->fromJson(data);
    return shape;
}

QStringList ShapesPlugin::supportedTypes() const
{
    return { SHAPE_TYPE_CIRCLE, SHAPE_TYPE_POLYGON, SHAPE_TYPE_GROUP,
             SHAPE_TYPE_POLYLINE, SHAPE_TYPE_CUSTOM };
}