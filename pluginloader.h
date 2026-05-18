#ifndef PLUGINLOADER_H
#define PLUGINLOADER_H

#include <QString>
#include <QPointF>
#include <QJsonObject>
#include "shape.h"   // нужен только абстрактный класс

class Shape;

class PluginLoader
{
public:
    PluginLoader();
    ~PluginLoader();

    bool load(const QString &filePath);
    void unload();
    bool isLoaded() const { return m_handle != nullptr; }

    // Фабричные функции
    Shape* createShape(const QString &type, const QPointF &center, const QJsonObject &params);
    void destroyShape(Shape* shape);

private:
    void* m_handle;
    Shape* (*m_createShapeFunc)(const QString&, const QPointF&, const QJsonObject&);
    void (*m_destroyShapeFunc)(Shape*);
};

#endif // PLUGINLOADER_H