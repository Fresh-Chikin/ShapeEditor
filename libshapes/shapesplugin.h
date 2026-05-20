#ifndef SHAPESPLUGIN_H
#define SHAPESPLUGIN_H

#include <QObject>
#include <QtPlugin>
#include "shape_interface.h"

class ShapesPlugin : public QObject, public ShapeFactoryInterface
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID ShapeFactoryInterface_iid FILE "shapes.json")
    Q_INTERFACES(ShapeFactoryInterface)

public:
    ShapeInterface* createShape(const QString &type,
                                const QPointF &center,
                                const QJsonObject &data = QJsonObject()) override;
    QStringList supportedTypes() const override;
};

#endif // SHAPESPLUGIN_H