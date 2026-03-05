#ifndef CIRCLESHAPE_H
#define CIRCLESHAPE_H

#include "shape.h"

class CircleShape : public Shape
{
    Q_OBJECT
public:
    CircleShape(const QPointF &center, qreal radius);

    // Переопределения виртуальных методов
    void draw(QPainter *painter) override;
    int sideCount() const override { return 1; }
    QRectF boundingRect() const override;
    bool hitTest(const QPointF &point) const override;
    int hitTestVertex(const QPointF &point) const override;
    bool hitTestAnchor(const QPointF &point) const override;
    void moveBy(qreal dx, qreal dy) override;
    void moveAnchor(const QPointF &newAnchor) override;
    void moveVertex(int index, const QPointF &newPos) override;
    void updateRelativePoints() override;

    void scaleBySide(Handle side, const QPointF &from, const QPointF &to, bool keepProportion) override;

Shape* clone(const QPointF &newCenter) const override;

    // Специфические методы
    qreal radius() const { return m_radius; }
    void setRadius(qreal r);
    QPointF centerOffset() const { return m_centerOffset; }

private:
    qreal m_radius;
    QPointF m_centerOffset; // смещение центра относительно точки привязки
};

#endif // CIRCLESHAPE_H