#ifndef POLYGONSHAPE_H
#define POLYGONSHAPE_H

#include "shape.h"

class PolygonShape : public Shape
{
public:
    PolygonShape(); // конструктор по умолчанию
    PolygonShape(const QPointF &center, const QVector<QPointF> &vertices);

    // Переопределения методов рисования и геометрии
    void draw(QPainter *painter) override;
    int sideCount() const override { return m_sides; }
    QRectF boundingRect() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

    QPointF center() const override;

    // Переопределения методов для взаимодействия с мышью
    bool hitTest(const QPointF &point) const override;
    int hitTestVertex(const QPointF &point) const override;
    bool hitTestAnchor(const QPointF &point) const override;
    Handle hitTestHandle(const QPointF &point) const override;

    void moveBy(qreal dx, qreal dy) override;
    void moveAnchor(const QPointF &newAnchor) override;
    void moveVertex(int index, const QPointF &newPos) override;
    void scaleBySide(Handle side, const QPointF &from, const QPointF &to, bool keepProportion) override;

    // Доступ к параметрам
    qreal sideLength(int index) const override;
    qreal vertexAngle(int index) const override;
    void setSideLength(int index, qreal newLength) override;
    void setVertexAngle(int index, qreal newAngle) override;
    void setEdgeWidth(int index, int width) override;

    // Сохранение/загрузка
    void save(QTextStream &out) const override;
    void load(QTextStream &in) override;
    QString itemType() const override { return "PolygonShape"; }

    Shape* clone(const QPointF &newCenter) const override;

protected:
    void updateRelativePoints() override;
    void drawResizeHandles(QPainter *painter) const;

private:
    void updateVertices();
    void computeParametersFromVertices();
    void recenter(const QPointF &newAnchor);

    int m_sides;
    QVector<qreal> m_lengths;
    QVector<qreal> m_angles;
    QVector<QPointF> m_vertices;
};

#endif // POLYGONSHAPE_H