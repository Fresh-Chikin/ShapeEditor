#ifndef CUSTOMSHAPE_H
#define CUSTOMSHAPE_H

#include "polygonshape.h"

// Пользовательская фигура — просто многоугольник с именем
class SHAPELIB_EXPORT CustomShape : public PolygonShape
{
public:
    CustomShape(const QPointF &center, const QVector<QPointF> &vertices, const QString &name);

    QString getName() const { return m_name; }

    QString m_name;
    void setName(const QString &name) { m_name = name; }

private:
    
};

#endif // CUSTOMSHAPE_H