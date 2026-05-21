#ifndef POLYGONSHAPE_H
#define POLYGONSHAPE_H
#include <QJsonArray>
#include <QJsonObject>
#include "shape.h"

// Класс для любого многоугольника (задаётся списком вершин)
class PolygonShape : public Shape
{
public:
    // Конструктор принимает центр и список вершин (в локальных координатах)
    PolygonShape(const QPointF &center, const QVector<QPointF> &vertices);
  
    PolygonShape();
    
   void setPolygon(const QPointF &center, const QVector<QPointF> &localVerts) override;
QRectF boundingRect() const override;
qreal sideLength(int index) const override;
qreal vertexAngle(int index) const override;
void setSideLength(int index, qreal newLength) override;
void setVertexAngle(int index, qreal newAngle) override;
void scaleBySide(Handle side, const QPointF &from, const QPointF &to, bool keepProportion) override;
void setEdgeWidth(int index, int width) override;
QJsonObject toJson() const override;
void fromJson(const QJsonObject &json) override;
void save(QTextStream &out) const override;
void load(QTextStream &in) override;
QString itemType() const override { return "PolygonShape"; }

Shape* clone(const QPointF &newCenter) const override;

    void draw(QPainter *painter) override;
    int sideCount() const override { return m_points.size(); }
};

#endif // POLYGONSHAPE_H