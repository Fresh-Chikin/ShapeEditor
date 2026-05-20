#ifndef CIRCLESHAPE_H
#define CIRCLESHAPE_H

#include "shape.h"

class SHAPELIB_EXPORT CircleShape : public Shape
{
    Q_OBJECT
public:
    CircleShape();
    CircleShape(const QPointF &center, qreal width = 100, qreal height = 60);

    QString shapeType() const override { return SHAPE_TYPE_CIRCLE; }
    QJsonObject toJson() const override;
    void fromJson(const QJsonObject &json) override;
    void draw(QPainter *painter) override;
    void moveVertex(int index, const QPointF &newPos) override;
    ShapeInterface* clone(const QPointF &newCenter) const override;

    // Специфика эллипса
    double width() const override { return m_width; }
    double height() const override { return m_height; }
    void setWidth(double w) override;
    void setHeight(double h) override;
    double rotationAngle() const override { return m_rotationAngle; }
    void setRotationAngle(double angle) override;
    void setLineWidth(int width) override;
    QPointF relativeWorldFocus1() const override { return m_relativeFocus1; }
    void setRelativeWorldFocus1(const QPointF &focus) override;

private:
    qreal m_width, m_height;
    qreal m_rotationAngle;
    QPointF m_centerOffset;
    QPointF m_relativeFocus1, m_relativeFocus2;
    QPointF m_focus1, m_focus2;
    void updateFocusesFromGeometry();
};

#endif // CIRCLESHAPE_H