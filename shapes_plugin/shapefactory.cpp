#include "shapefactory.h"
#include "polygonshape.h"
#include "circleshape.h"
#include "customshape.h"
#include "groupshape.h"
#include "polylineshape.h"

Shape* createShape(const QString& type) {
    if (type == "PolygonShape") return new PolygonShape();
    if (type == "CircleShape")   return new CircleShape();
    if (type == "CustomShape")   return new CustomShape(QPointF(), {}, "");
    if (type == "GroupShape")    return new GroupShape();
    if (type == "PolylineShape") return new PolylineShape();
    return nullptr;
}

void destroyShape(Shape* s) {
    delete s;
}