#ifndef GROUPSHAPE_H
#define GROUPSHAPE_H

#include "shape.h"
#include <QVector>

class GroupShape : public Shape
{
    Q_OBJECT
public:
    GroupShape(const QPointF &center, const QVector<Shape*> &children, const QString &name);
    ~GroupShape();

    void draw(QPainter *painter) override;
    int sideCount() const override { return 0; }
    QRectF boundingRect() const override;

    bool hitTest(const QPointF &point) const override;
    int hitTestVertex(const QPointF &point) const override { return -1; }
    bool hitTestAnchor(const QPointF &point) const override;
    

    void moveBy(qreal dx, qreal dy) override;
    void moveAnchor(const QPointF &newAnchor) override;
    void updateRelativePoints() override;

    Shape* clone(const QPointF &newCenter) const override;
    Shape* childAt(const QPointF &point) const;
    QString getName() const { return m_name; }
    const QVector<Shape*>& children() const { return m_children; }
    QVector<Shape*> takeChildren(); // забирает детей, очищая список

   Handle hitTestHandle(const QPointF &point) const override;
void scaleBySide(Handle side, const QPointF &from, const QPointF &to, bool keepProportion) override;

private:
    QVector<Shape*> m_children;
    QString m_name;
};

#endif // GROUPSHAPE_H