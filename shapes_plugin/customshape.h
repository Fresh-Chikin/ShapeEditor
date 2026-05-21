#ifndef CUSTOMSHAPE_H
#define CUSTOMSHAPE_H

#include "polygonshape.h"

// Пользовательская фигура — просто многоугольник с именем
class CustomShape : public PolygonShape
{
public:
    CustomShape(const QPointF &center, const QVector<QPointF> &vertices, const QString &name);

    

private:
    
};

#endif // CUSTOMSHAPE_H