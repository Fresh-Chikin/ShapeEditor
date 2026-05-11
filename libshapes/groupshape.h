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
    GroupShape(const QPointF &center, const QVector<Shape*> &children, const QString &name);
    ~GroupShape();
    GroupShape();
QJsonObject toJson() const override;
void fromJson(const QJsonObject &json) override;
void addShape(Shape *shape); // добавляет фигуру в группу (фигура удаляется со сцены)
void removeShape(Shape *shape); // удаляет фигуру из группы (фигура возвращается на сцену)
bool contains(Shape *shape) const { return m_children.contains(shape); }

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
    const QVector<Shape*>& children() const { return m_children; }
    QVector<Shape*> takeChildren(); // забирает детей, очищая список

void removeChild(Shape *shape);
void addChild(Shape *shape);
void updateAnchorAfterCompositionChange();

   Handle hitTestHandle(const QPointF &point) const override;
void scaleBySide(Handle side, const QPointF &from, const QPointF &to, bool keepProportion) override;

void save(QTextStream &out) const override;
void load(QTextStream &in) override;
QString itemType() const override { return "GroupShape"; }
void setName(const QString &name) { m_name = name; }
QString getName() const { return m_name; }

private:
    QVector<Shape*> m_children;
    QString m_name;
};

#endif // GROUPSHAPE_H