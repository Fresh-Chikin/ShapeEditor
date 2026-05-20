#ifndef CUSTOMSHAPE_H
#define CUSTOMSHAPE_H

#include "polygonshape.h"

class SHAPELIB_EXPORT CustomShape : public PolygonShape
{
    Q_OBJECT
public:
    CustomShape(const QPointF &center);
    CustomShape(const QPointF &center, const QVector<QPointF> &vertices, const QString &name);

    QString shapeType() const override { return SHAPE_TYPE_CUSTOM; }
    QString getName() const override { return m_name; }
    void setName(const QString &name) override { m_name = name; }
    ShapeInterface* clone(const QPointF &newCenter) const override;

private:
    QString m_name;
};

#endif // CUSTOMSHAPE_H