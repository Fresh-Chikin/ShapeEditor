#ifndef CIRCLESHAPE_H
#define CIRCLESHAPE_H
#include "shapelib_global.h"
#include "shape.h"

class SHAPELIB_EXPORT CircleShape : public Shape
{
    Q_OBJECT
public:
    CircleShape(); // по умолчанию ширина 100, высота 60
    CircleShape(const QPointF &center, qreal width, qreal height);

QJsonObject toJson() const override;
void fromJson(const QJsonObject &json) override;

qreal rotationAngle() const { return m_rotationAngle; }
void setRotationAngle(qreal angle);
void updateLocalFocusVector(); // пересчитывает c и устанавливает m_relativeFocus1 = (c, 0)
    void setFocus1(const QPointF &focus);
    void setFocus2(const QPointF &focus);
    bool isHorizontal() const;
    
    QPointF focus1() const { return m_focus1; }
    QPointF focus2() const { return m_focus2; }
    

    qreal width() const { return m_width; }
    qreal height() const { return m_height; }
    void setWidth(qreal w);
    void setHeight(qreal h);

    QPointF center() const override;
    QPointF centerOffset() const { return m_centerOffset; }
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

    qreal radius() const { return m_radius; }
    void setRadius(qreal r);
    void setLineWidth(int width);

    void save(QTextStream &out) const override;
void load(QTextStream &in) override;
QString itemType() const override { return "CircleShape"; }

void updateFromFocuses(); // пересчёт ширины, высоты и угла по фокусам
void updateRelativeFocusesFromAbsolute(); // обратное преобразование (при изменении размеров или угла)

    void updateFocusesFromGeometry(); // пересчёт фокусов по ширине, высоте и углу

// Работа с фокусами (относительные координаты)
    QPointF relativeFocus1() const { return m_relativeFocus1; }
    QPointF relativeFocus2() const { return m_relativeFocus2; }
    void setRelativeFocus1(const QPointF &focus);
    void setRelativeFocus2(const QPointF &focus);

    void updateRelativeFocusesFromGeometry();
    void updateFromRelativeFocus();

    QPointF worldFocus1() const;
QPointF worldFocus2() const;
void setWorldFocus1(const QPointF &pos);
void setWorldFocus2(const QPointF &pos); // просто вызывает setWorldFocus1(-pos)
QPointF relativeWorldFocus1() const;
QPointF relativeWorldFocus2() const;
void setRelativeWorldFocus1(const QPointF &rel);
void setRelativeWorldFocus2(const QPointF &rel);

private:
    qreal m_radius;
    
    qreal m_width;
    qreal m_height;
    QPointF m_centerOffset; // смещение центра относительно точки привязки

    qreal m_rotationAngle; // угол поворота в градусах
    QPointF m_focus1;
    QPointF m_focus2;

        
    
    QPointF m_relativeFocus1;     // фокус 1 относительно точки привязки
    QPointF m_relativeFocus2; 
};

#endif // CIRCLESHAPE_H