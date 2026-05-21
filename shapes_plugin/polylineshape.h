#ifndef POLYLINESHAPE_H
#define POLYLINESHAPE_H

#include "shape.h"

class PolylineShape : public Shape
{
    Q_OBJECT
public:


    explicit PolylineShape(const QPointF &startPoint);
    PolylineShape();

    bool isPolyline() const override { return true; }
void addPoint(const QPointF &point) override;
void closePolyline() override;
QJsonObject toJson() const override;
void fromJson(const QJsonObject &json) override;
    void draw(QPainter *painter) override;
    int sideCount() const override { return m_closed ? m_points.size() : m_points.size() - 1; }
    bool isClosed() const { return m_closed; }
    const QVector<QPointF>& points() const { return m_points; }

    QRectF boundingRect() const override;
    
QString itemType() const override { return "PolylineShape"; }

   
// Длины сторон и углы
qreal sideLength(int index) const override;
qreal vertexAngle(int index) const override;
void setSideLength(int index, qreal newLength) override;
void setVertexAngle(int index, qreal newAngle) override;
void setEdgeWidth(int index, int width) override;

// Клонирование и сохранение/загрузка (если ещё нет)
Shape* clone(const QPointF &newCenter) const override;
void save(QTextStream &out) const override;
void load(QTextStream &in) override;
    

protected:
    void updateRelativePoints() override;

private:
    bool m_closed;
};

#endif // POLYLINESHAPE_H