#ifndef CIRCLESHAPE_H
#define CIRCLESHAPE_H

#include "shape.h"

class CircleShape : public Shape
{
public:
    CircleShape(const QPointF &center, qreal radius);

    void draw(QPainter *painter) override;
    int sideCount() const override { return 1; } // одна "сторона" — окружность

    void setRadius(qreal r) { m_radius = r; update(); }
    qreal radius() const { return m_radius; }

    // Для круга точка привязки может быть не в центре, поэтому храним смещение
    QPointF centerOffset() const { return m_centerOffset; }

protected:
    void moveVertex(int index, const QPointF &newPos) override; // изменение радиуса через вершину

private:
    qreal m_radius;
    QPointF m_centerOffset; // смещение центра относительно точки привязки
};

#endif // CIRCLESHAPE_H