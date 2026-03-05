#include "groupshape.h"
#include <QPainter>

GroupShape::GroupShape(const QPointF &center, const QVector<Shape*> &children, const QString &name)
    : m_children(children), m_name(name)
{
    m_anchorPoint = center;
    fill = false;
    fillColor = Qt::white;
}

GroupShape::~GroupShape()
{
    qDeleteAll(m_children); // удаляет детей, если они ещё здесь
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
    QPointF delta = newAnchor - m_anchorPoint;
    moveBy(delta.x(), delta.y());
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