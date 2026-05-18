#ifndef CIRCLESHAPE_H
#define CIRCLESHAPE_H

#include "shape.h"
#include "shapelib_global.h"

class SHAPELIB_EXPORT CircleShape : public Shape
{
    Q_OBJECT
public:
    CircleShape(); // по умолчанию ширина 100, высота 60
    CircleShape(const QPointF &center, qreal width, qreal height);

ShapeType shapeType() const override { return ST_CIRCLE; }

    // Переопределения JSON
    QJsonObject toJson() const override;
    void fromJson(const QJsonObject &json) override;

    // Переопределения виртуальных методов из Shape (для эллипса)
    qreal width() const override { return m_width; }
    qreal height() const override { return m_height; }
    void setWidth(qreal w) override;
    void setHeight(qreal h) override;

    qreal rotationAngle() const override { return m_rotationAngle; }
    void setRotationAngle(qreal angle) override;

    void setLineWidth(int width) override;

    QPointF relativeWorldFocus1() const override;
    void setRelativeWorldFocus1(const QPointF &rel) override;

    // Остальные переопределения
    void draw(QPainter *painter) override;
    int sideCount() const override { return 1; }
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
    Shape* clone(const QPointF &newCenter) const override;
    QPointF center() const override;

    // Специфичные для круга/эллипса (не виртуальные, но нужны для внутренних операций)
    void updateLocalFocusVector(); // пересчитывает c и устанавливает m_relativeFocus1 = (c, 0)
    void setFocus1(const QPointF &focus);
    void setFocus2(const QPointF &focus);
    bool isHorizontal() const;
    QPointF focus1() const { return m_focus1; }
    QPointF focus2() const { return m_focus2; }
    QPointF centerOffset() const { return m_centerOffset; }
    qreal radius() const { return m_radius; }
    void setRadius(qreal r);

    
    QString itemType() const override { return "CircleShape"; }

    void updateFromFocuses(); // пересчёт ширины, высоты и угла по фокусам
    void updateRelativeFocusesFromAbsolute(); // обратное преобразование
    void updateFocusesFromGeometry(); // пересчёт фокусов по ширине, высоте и углу

    QPointF relativeFocus1() const { return m_relativeFocus1; }
    QPointF relativeFocus2() const { return m_relativeFocus2; }
    void setRelativeFocus1(const QPointF &focus);
    void setRelativeFocus2(const QPointF &focus);
    void updateRelativeFocusesFromGeometry();

    QPointF worldFocus1() const;
    QPointF worldFocus2() const;
    void setWorldFocus1(const QPointF &pos);
    void setWorldFocus2(const QPointF &pos);
    QPointF relativeWorldFocus2() const;

private:
    qreal m_radius; // возможно, не используется? У вас есть m_width/m_height.
    qreal m_width;
    qreal m_height;
    QPointF m_centerOffset;
    qreal m_rotationAngle;
    QPointF m_focus1;
    QPointF m_focus2;
    QPointF m_relativeFocus1;
    QPointF m_relativeFocus2;
};

#endif // CIRCLESHAPE_H