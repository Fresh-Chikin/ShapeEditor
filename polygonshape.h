#ifndef POLYGONSHAPE_H
#define POLYGONSHAPE_H

#include "shape.h"
#include <QVector>

class PolygonShape : public Shape
{
    Q_OBJECT
public:
    // Конструкторы
    PolygonShape(); // пустой (для загрузки)
    PolygonShape(const QPointF &center, const QVector<QPointF> &vertices); // для замкнутых фигур
    explicit PolygonShape(const QPointF &startPoint); // для начала рисования ломаной

    void addPoint(const QPointF &point);   // для рисования ломаной
    void closePolyline();                  // замыкает фигуру

    // Переопределения
    void draw(QPainter *painter) override;
    int sideCount() const override { return m_closed ? m_points.size() : m_points.size() - 1; }
    bool isClosed() const { return m_closed; }
    const QVector<QPointF>& points() const { return m_points; }

    QRectF boundingRect() const override;
    bool hitTest(const QPointF &point) const override;
    int hitTestVertex(const QPointF &point) const override;
    bool hitTestAnchor(const QPointF &point) const override;
    Handle hitTestHandle(const QPointF &point) const override;
    void moveBy(qreal dx, qreal dy) override;
    void moveAnchor(const QPointF &newAnchor) override;
    void moveVertex(int index, const QPointF &newPos) override;
    void scaleBySide(Handle side, const QPointF &from, const QPointF &to, bool keepProportion) override;
    void updateRelativePoints() override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

    // Параметры сторон (для замкнутых фигур)
    qreal sideLength(int index) const;
    qreal vertexAngle(int index) const;
    void setSideLength(int index, qreal newLength);
    void setVertexAngle(int index, qreal newAngle);
    void setEdgeWidth(int index, int width) override;

    // Сохранение/загрузка
    void save(QTextStream &out) const override;
    void load(QTextStream &in) override;
    QString itemType() const override { return "PolygonShape"; }

    Shape* clone(const QPointF &newCenter) const override;
    QPointF center() const override;

private:
    void updateVertices(); // не используется, но оставим для совместимости
    void computeParametersFromVertices(); // не используется
    void drawResizeHandles(QPainter *painter) const;

    bool m_closed;
    QVector<QPointF> m_points;   // вершины (абсолютные)
    // Для совместимости с панелью свойств (длины, углы) храним параметры, но они вычисляются по m_points
    QVector<qreal> m_lengths;    // кэш длин сторон
    QVector<qreal> m_angles;     // кэш углов
};

#endif // POLYGONSHAPE_H