#include "groupshape.h"
#include <QPainter>
#include <QJsonArray>
#include <QJsonObject>
#include <QPainter>
#include <QLineF>
#include <QTextStream>
#include "polylineshape.h"
#include "circleshape.h"
#include "polygonshape.h"
#include <QDebug>

GroupShape::GroupShape(const QPointF &center, const QVector<Shape*> &children, const QString &name)
    : m_children(children), m_name(name)
{
    m_anchorPoint = center;
    fill = false;
    fillColor = Qt::white;
    
}

GroupShape::GroupShape() : GroupShape(QPointF(), QVector<Shape*>(), "") {}

GroupShape::~GroupShape()
{
    qDeleteAll(m_children); // удаляет детей, если они ещё здесь
}
#include <QJsonArray>

QJsonObject GroupShape::toJson() const
{
    QJsonObject obj;
    obj["type"] = itemType();
    obj["name"] = m_name;
    obj["id"] = m_id;
    obj["anchorPoint"] = pointToJson(m_anchorPoint);
    obj["fill"] = fill;
    obj["fillColor"] = fillColor.name();

    QJsonArray childrenArr;
    for (Shape *child : m_children) {
        childrenArr.append(child->toJson());
    }
    obj["children"] = childrenArr;
    return obj;
}

void GroupShape::fromJson(const QJsonObject &obj)
{
    m_name = obj["name"].toString();
    m_id = obj["id"].toInt();
    m_anchorPoint = jsonToPoint(obj["anchorPoint"].toArray());
    fill = obj["fill"].toBool();
    fillColor = QColor(obj["fillColor"].toString());

    QJsonArray childrenArr = obj["children"].toArray();
    for (const QJsonValue &val : childrenArr) {
        QJsonObject childObj = val.toObject();
        QString type = childObj["type"].toString();
        Shape *child = nullptr;
        if (type == "PolygonShape") child = new PolygonShape();
        else if (type == "CircleShape") child = new CircleShape();
        else if (type == "GroupShape") child = new GroupShape();
        else continue;
        child->fromJson(childObj);
        m_children.append(child);
    }
    update();
}

void GroupShape::save(QTextStream &out) const
{
    out << itemType() << "\n";
    out << m_name << "\n";
    out << m_children.size() << "\n";
    for (Shape *child : m_children) {
        child->save(out);
    }
    out << m_anchorPoint.x() << " " << m_anchorPoint.y() << "\n";
    out << (fill ? 1 : 0) << " " << fillColor.name() << "\n";
}

void GroupShape::load(QTextStream &in)
{
    // Имя группы
    m_name = in.readLine(); // имя может содержать пробелы

    // Количество детей
    int childCount; in >> childCount; in.readLine();

    for (int i = 0; i < childCount; ++i) {
        QString childType; in >> childType; in.readLine(); // тип ребёнка
        Shape *child = nullptr;
        if (childType == "PolygonShape") {
            child = new PolygonShape();
        } else if (childType == "CircleShape") {
            child = new CircleShape();
        }  else if (childType == "GroupShape") {
            child = new GroupShape();
        } else {
            qWarning() << "Unknown child type:" << childType;
            continue;
        }
        child->load(in);
        m_children.append(child);
    }

    // Точка привязки группы
    qreal ax, ay; in >> ax >> ay; in.readLine();
    m_anchorPoint = QPointF(ax, ay);

    // Заливка группы
    int fillInt; QString fillColorName; in >> fillInt >> fillColorName; in.readLine();
    fill = (fillInt != 0);
    fillColor = QColor(fillColorName);
}

QRectF GroupShape::boundingRect() const
{
    if (m_children.isEmpty()) return QRectF();
    QRectF rect = m_children.first()->boundingRect();
    for (int i = 1; i < m_children.size(); ++i)
        rect |= m_children[i]->boundingRect();
    return rect;
}

void GroupShape::draw(QPainter *painter)
{
    for (Shape *child : m_children)
        child->draw(painter);
    if (isSelected()) {
        drawResizeHandles(painter);
        drawAnchorHandle(painter);
    }
}

bool GroupShape::hitTest(const QPointF &point) const
{
    return boundingRect().contains(point);
}

bool GroupShape::hitTestAnchor(const QPointF &point) const
{
    QRectF anchorRect(m_anchorPoint.x() - HANDLE_SIZE/2,
                      m_anchorPoint.y() - HANDLE_SIZE/2,
                      HANDLE_SIZE, HANDLE_SIZE);
    return anchorRect.contains(point);
}

void GroupShape::moveBy(qreal dx, qreal dy)
{
    prepareGeometryChange();
    for (Shape *child : m_children)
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

void GroupShape::updateRelativePoints()
{
    // не требуется
}

Shape* GroupShape::childAt(const QPointF &point) const
{
    for (Shape *child : m_children) {
        if (child->hitTest(point))
            return child;
    }
    return nullptr;
}

QVector<Shape*> GroupShape::takeChildren()
{
    QVector<Shape*> ret = m_children;
    m_children.clear();
    return ret;
}

Shape* GroupShape::clone(const QPointF &newCenter) const
{
    QVector<Shape*> clonedChildren;
    for (Shape *child : m_children) {
        // Вычисляем смещение дочерней фигуры относительно центра группы
        QPointF offset = child->anchorPoint() - m_anchorPoint;
        clonedChildren.append(child->clone(newCenter + offset));
    }
    GroupShape *g = new GroupShape(newCenter, clonedChildren, m_name);
    g->fill = fill;
    g->fillColor = fillColor;
    return g;
}


Shape::Handle GroupShape::hitTestHandle(const QPointF &point) const
{
    QRectF rect = boundingRect();
    qreal handleSize = HANDLE_SIZE; // предположим, что HANDLE_SIZE определён в Shape

    // Проверка углов
    if (QRectF(rect.topLeft() - QPointF(handleSize/2, handleSize/2), QSizeF(handleSize, handleSize)).contains(point))
        return HandleTopLeft;
    if (QRectF(rect.topRight() - QPointF(handleSize/2, handleSize/2), QSizeF(handleSize, handleSize)).contains(point))
        return HandleTopRight;
    if (QRectF(rect.bottomRight() - QPointF(handleSize/2, handleSize/2), QSizeF(handleSize, handleSize)).contains(point))
        return HandleBottomRight;
    if (QRectF(rect.bottomLeft() - QPointF(handleSize/2, handleSize/2), QSizeF(handleSize, handleSize)).contains(point))
        return HandleBottomLeft;

    // Проверка сторон (можно добавить позже)
    return HandleNone;
}

void GroupShape::scaleBySide(Handle side, const QPointF &from, const QPointF &to, bool keepProportion)
{
    QRectF rect = boundingRect();
    QPointF center = rect.center();

    qreal sx = 1.0, sy = 1.0;
    switch (side) {
    case HandleTopLeft:
        sx = (rect.right() - to.x()) / rect.width();
        sy = (rect.bottom() - to.y()) / rect.height();
        break;
    case HandleTopRight:
        sx = (to.x() - rect.left()) / rect.width();
        sy = (rect.bottom() - to.y()) / rect.height();
        break;
    case HandleBottomRight:
        sx = (to.x() - rect.left()) / rect.width();
        sy = (to.y() - rect.top()) / rect.height();
        break;
    case HandleBottomLeft:
        sx = (rect.right() - to.x()) / rect.width();
        sy = (to.y() - rect.top()) / rect.height();
        break;
    default:
        return;
    }

    if (keepProportion) {
        qreal f = qMin(sx, sy);
        sx = f; sy = f;
    }

    prepareGeometryChange();
    for (Shape *child : m_children) {
        QPointF childCenter = child->boundingRect().center();
        QPointF newPos = center + QPointF((childCenter.x() - center.x()) * sx,
                                          (childCenter.y() - center.y()) * sy);
        child->moveBy(newPos.x() - childCenter.x(), newPos.y() - childCenter.y());
        // Если нужно также масштабировать сами дочерние фигуры, можно вызвать child->scaleBySide(...)
        // но для простоты пока оставим только перемещение.
    }
    m_anchorPoint = center + QPointF((m_anchorPoint.x() - center.x()) * sx,
                                     (m_anchorPoint.y() - center.y()) * sy);
    update();
}

void GroupShape::addShape(Shape *shape)
{
    if (m_children.contains(shape)) return;
    prepareGeometryChange();
    m_children.append(shape);
    // Предполагается, что фигура уже удалена со сцены до вызова этого метода
    update();
}

void GroupShape::removeShape(Shape *shape)
{
    int idx = m_children.indexOf(shape);
    if (idx == -1) return;
    prepareGeometryChange();
    m_children.remove(idx);
    update();
}

void GroupShape::addChild(Shape *shape)
{
    if (!shape || m_children.contains(shape)) return;
    prepareGeometryChange();
    m_children.append(shape);
    updateAnchorAfterCompositionChange();
    update();
}

void GroupShape::removeChild(Shape *shape)
{
    int index = m_children.indexOf(shape);
    if (index == -1) return;
    prepareGeometryChange();
    m_children.remove(index);
    updateAnchorAfterCompositionChange();
    update();
}



void GroupShape::updateAnchorAfterCompositionChange()
{
    QRectF rect = boundingRect();
    if (!rect.contains(m_anchorPoint)) {
        m_anchorPoint = rect.center();
        // Обновление относительных точек не требуется, т.к. дети не зависят от якоря группы
    }
}