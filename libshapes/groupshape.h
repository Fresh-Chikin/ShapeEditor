#ifndef GROUPSHAPE_H
#define GROUPSHAPE_H

#include "shape.h"

class SHAPELIB_EXPORT GroupShape : public Shape
{
    Q_OBJECT
public:
    GroupShape();
    GroupShape(const QPointF &center, const QVector<ShapeInterface*> &children, const QString &name);
    ~GroupShape();

    QString shapeType() const override { return SHAPE_TYPE_GROUP; }
    QJsonObject toJson() const override;
    void fromJson(const QJsonObject &json) override;
    void draw(QPainter *painter) override;
    QRectF boundingRect() const override;
    void moveBy(qreal dx, qreal dy) override;
    void moveAnchor(const QPointF &newAnchor) override;
    void addChild(ShapeInterface *child) override;
    void removeChild(ShapeInterface *child) override;
    QVector<ShapeInterface*> takeChildren() override;
    ShapeInterface* childAt(const QPointF &point) const override;
    bool contains(ShapeInterface *shape) const override;
    QList<ShapeInterface*> children() const override;
    ShapeInterface* clone(const QPointF &newCenter) const override;

    // Заглушки для методов, не используемых в группе
    void draw(QPainter *painter) override; // уже есть
    void moveVertex(int, const QPointF&) override {}
    void setVertex(int, const QPointF&) override {}
    int hitTestVertex(const QPointF&) const override { return -1; }
    void setEdgeWidth(int, int) override {}
    QColor edgeColor(int) const override { return Qt::black; }
    void setEdgeColor(int, const QColor&) override {}
    int edgeWidth(int) const override { return 0; }
    bool fill() const override { return false; }
    void setFill(bool) override {}
    QColor fillColor() const override { return Qt::white; }
    void setFillColor(const QColor&) override {}
    int vertexCount() const override { return 0; }
    QPointF vertex(int) const override { return QPointF(); }
    int sideCount() const override { return 0; }
    qreal sideLength(int) const override { return 0; }
    qreal vertexAngle(int) const override { return 0; }
    void setSideLength(int, qreal) override {}
    void setVertexAngle(int, qreal) override {}
    double width() const override { return 0; }
    double height() const override { return 0; }
    void setWidth(double) override {}
    void setHeight(double) override {}
    double rotationAngle() const override { return 0; }
    void setRotationAngle(double) override {}
    void setLineWidth(int) override {}
    QPointF relativeWorldFocus1() const override { return QPointF(); }
    void setRelativeWorldFocus1(const QPointF&) override {}
    void updateRelativePoints() override {}
    void scaleBySide(Handle, const QPointF&, const QPointF&, bool) override {}
    bool hitTest(const QPointF&) const override;
    Handle hitTestHandle(const QPointF&) const override;
    bool hitTestAnchor(const QPointF&) const override;
    const QVector<QPointF>& points() const override { return m_points; }
    const QVector<QPointF>& relativePoints() const override { return m_relativePoints; }

private:
    QVector<ShapeInterface*> m_children;
    QString m_name;
    QVector<QPointF> m_points;  // фиктивные, чтобы удовлетворить интерфейс
    QVector<QPointF> m_relativePoints;
};

#endif // GROUPSHAPE_H