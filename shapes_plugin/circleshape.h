#ifndef CIRCLESHAPE_H
#define CIRCLESHAPE_H

#include "shape.h"

class CircleShape : public Shape
{
    Q_OBJECT
public:
    CircleShape();
    CircleShape(const QPointF &center, qreal width, qreal height);

    QJsonObject toJson() const override;
    void fromJson(const QJsonObject &json) override;

    qreal rotationAngle() const { return m_rotationAngle; }
    void setRotationAngle(qreal angle);
    void updateLocalFocusVector();
    void setFocus1(const QPointF &focus);
    void setFocus2(const QPointF &focus);
    bool isHorizontal() const;

    QPointF focus1() const { return m_focus1; }
    QPointF focus2() const { return m_focus2; }

    qreal width() const { return m_width; }
    qreal height() const { return m_height; }
    void setWidth(qreal w);
    void setHeight(qreal h);
    void setEdgeWidth(int index, int width) override;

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

    void updateFromFocuses();
    void updateRelativeFocusesFromAbsolute();
    void updateFocusesFromGeometry();

    QPointF relativeFocus1() const { return m_relativeFocus1; }
    QPointF relativeFocus2() const { return m_relativeFocus2; }
    void setRelativeFocus1(const QPointF &focus);
    void setRelativeFocus2(const QPointF &focus);

    void updateRelativeFocusesFromGeometry();
    void updateFromRelativeFocus();

    QPointF worldFocus1() const;
    QPointF worldFocus2() const;
    void setWorldFocus1(const QPointF &pos);
    void setWorldFocus2(const QPointF &pos);
    QPointF relativeWorldFocus1() const ;
    QPointF relativeWorldFocus2() const ;
    void setRelativeWorldFocus1(const QPointF &rel) ;
    void setRelativeWorldFocus2(const QPointF &rel) ;

    // === Реализация интерфейса Shape для эллипса ===
    bool isEllipse() const override { return true; }
    qreal ellipseWidth() const override { return m_width; }
    void setEllipseWidth(qreal w) override { setWidth(w); }
    qreal ellipseHeight() const override { return m_height; }
    void setEllipseHeight(qreal h) override { setHeight(h); }
    qreal ellipseRotation() const override { return m_rotationAngle; }
    void setEllipseRotation(qreal angle) override { setRotationAngle(angle); }
    QPointF ellipseRelativeFocus1() const override { return m_relativeFocus1; }
    void setEllipseRelativeFocus1(const QPointF &f) override { setRelativeFocus1(f); }
    QVector<QPointF> approximatePolygon(int numPoints) const override;

private:
    qreal m_radius;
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