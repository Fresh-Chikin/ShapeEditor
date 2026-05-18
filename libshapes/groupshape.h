#ifndef GROUPSHAPE_H
#define GROUPSHAPE_H

#include "shape.h"
#include <QVector>
#include <QTextStream>
#include "shapelib_global.h"

class SHAPELIB_EXPORT GroupShape : public Shape
{
    Q_OBJECT
public:
    GroupShape();
    GroupShape(const QPointF &center, const QVector<Shape*> &children, const QString &name);
    ~GroupShape();

    QJsonObject toJson() const override;
    void fromJson(const QJsonObject &json) override;

    void draw(QPainter *painter) override;
    int sideCount() const override { return 0; }
    QRectF boundingRect() const override;

    bool hitTest(const QPointF &point) const override;
    int hitTestVertex(const QPointF &point) const override { return -1; }
    bool hitTestAnchor(const QPointF &point) const override;
    Handle hitTestHandle(const QPointF &point) const override;

    void moveBy(qreal dx, qreal dy) override;
    void moveAnchor(const QPointF &newAnchor) override;
    void updateRelativePoints() override;
    void scaleBySide(Handle side, const QPointF &from, const QPointF &to, bool keepProportion) override;

    Shape* clone(const QPointF &newCenter) const override;
    Shape* childAt(const QPointF &point) const override;
    void addChild(Shape *shape) override;
    void removeChild(Shape *shape) override;
    QVector<Shape*> takeChildren() override;
    bool contains(Shape *shape) const override;

    const QVector<Shape*>& children() const { return m_children; }
    void updateAnchorAfterCompositionChange();

    QString itemType() const override { return "GroupShape"; }
    void setName(const QString &name) override { m_name = name; }
    QString getName() const override { return m_name; }

    ShapeType shapeType() const override { return ST_GROUP; }

    void removeShape(Shape *shape);
    void addShape(Shape *shape);

private:
    QVector<Shape*> m_children;
    QString m_name;
};

#endif // GROUPSHAPE_H