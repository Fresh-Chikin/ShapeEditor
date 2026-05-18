#ifndef CUSTOMSHAPE_H
#define CUSTOMSHAPE_H

#include "polygonshape.h"
#include "shapelib_global.h"

// Пользовательская фигура — просто многоугольник с именем
class SHAPELIB_EXPORT CustomShape : public PolygonShape
{
    Q_OBJECT
public:
    CustomShape(const QPointF &center, const QVector<QPointF> &vertices, const QString &name);
ShapeType shapeType() const override { return ST_CUSTOM; }
    QString getName() const { return m_name; }
    void setName(const QString &name) { m_name = name; }

    QString itemType() const override { return "CustomShape"; }
    Shape* clone(const QPointF &newCenter) const override;

private:
    QString m_name;
};

#endif // CUSTOMSHAPE_H