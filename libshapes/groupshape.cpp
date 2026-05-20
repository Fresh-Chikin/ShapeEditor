#include "groupshape.h"
#include <QPainter>
#include <QJsonArray>

GroupShape::GroupShape() : GroupShape(QPointF(), QVector<ShapeInterface*>(), "") {}

GroupShape::GroupShape(const QPointF &center, const QVector<ShapeInterface*> &children, const QString &name)
    : m_children(children), m_name(name)
{
    m_anchorPoint = center;
    m_selected = false;
    m_id = 0; // будет переустановлен при добавлении на сцену
}

GroupShape::~GroupShape()
{
    qDeleteAll(m_children);
}

void GroupShape::draw(QPainter *painter)
{
    for (ShapeInterface *child : m_children)
        child->draw(painter);
    if (isSelected()) {
        drawResizeHandles(painter);
        drawAnchorHandle(painter);
    }
}

QRectF GroupShape::boundingRect() const
{
    if (m_children.isEmpty()) return QRectF();
    QRectF rect = m_children.first()->boundingRect();
    for (int i = 1; i < m_children.size(); ++i)
        rect |= m_children[i]->boundingRect();
    return rect;
}

void GroupShape::moveBy(qreal dx, qreal dy)
{
    prepareGeometryChange();
    for (ShapeInterface *child : m_children)
        child->moveBy(dx, dy);
    m_anchorPoint += QPointF(dx, dy);
    update();
}

void GroupShape::moveAnchor(const QPointF &newAnchor)
{
    prepareGeometryChange();
    m_anchorPoint = newAnchor;
    update();
}

void GroupShape::addChild(ShapeInterface *child)
{
    if (!child || m_children.contains(child)) return;
    prepareGeometryChange();
    m_children.append(child);
    update();
}

void GroupShape::removeChild(ShapeInterface *child)
{
    if (!m_children.removeOne(child)) return;
    prepareGeometryChange();
    update();
}

QVector<ShapeInterface*> GroupShape::takeChildren()
{
    QVector<ShapeInterface*> result = m_children;
    m_children.clear();
    return result;
}

ShapeInterface* GroupShape::childAt(const QPointF &point) const
{
    for (ShapeInterface *child : m_children)
        if (child->hitTest(point)) return child;
    return nullptr;
}

bool GroupShape::contains(ShapeInterface *shape) const
{
    return m_children.contains(shape);
}

QList<ShapeInterface*> GroupShape::children() const
{
    return m_children.toList();
}

ShapeInterface* GroupShape::clone(const QPointF &newCenter) const
{
    QVector<ShapeInterface*> clonedChildren;
    for (ShapeInterface *child : m_children) {
        QPointF offset = child->anchorPoint() - anchorPoint();
        clonedChildren.append(child->clone(newCenter + offset));
    }
    GroupShape *g = new GroupShape(newCenter, clonedChildren, m_name);
    return g;
}

bool GroupShape::hitTest(const QPointF &point) const
{
    return boundingRect().contains(point);
}

ShapeInterface::Handle GroupShape::hitTestHandle(const QPointF &point) const
{
    QRectF rect = boundingRect();
    qreal hs = HANDLE_SIZE;
    if (QRectF(rect.topLeft() - QPointF(hs/2, hs/2), QSizeF(hs, hs)).contains(point))
        return HandleTopLeft;
    if (QRectF(rect.topRight() - QPointF(hs/2, hs/2), QSizeF(hs, hs)).contains(point))
        return HandleTopRight;
    if (QRectF(rect.bottomRight() - QPointF(hs/2, hs/2), QSizeF(hs, hs)).contains(point))
        return HandleBottomRight;
    if (QRectF(rect.bottomLeft() - QPointF(hs/2, hs/2), QSizeF(hs, hs)).contains(point))
        return HandleBottomLeft;
    return HandleNone;
}

bool GroupShape::hitTestAnchor(const QPointF &point) const
{
    QRectF anchorRect(m_anchorPoint.x() - HANDLE_SIZE/2,
                      m_anchorPoint.y() - HANDLE_SIZE/2,
                      HANDLE_SIZE, HANDLE_SIZE);
    return anchorRect.contains(point);
}

QJsonObject GroupShape::toJson() const
{
    QJsonObject obj;
    obj["type"] = shapeType();
    obj["name"] = m_name;
    obj["id"] = m_id;
    obj["anchorPoint"] = pointToJson(m_anchorPoint);
    QJsonArray childrenArr;
    for (ShapeInterface *child : m_children)
        childrenArr.append(child->toJson());
    obj["children"] = childrenArr;
    return obj;
}

void GroupShape::fromJson(const QJsonObject &obj)
{
    m_name = obj["name"].toString();
    m_id = obj["id"].toInt();
    m_anchorPoint = jsonToPoint(obj["anchorPoint"].toArray());
}