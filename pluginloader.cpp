#include "pluginloader.h"
#include <dlfcn.h>
#include <QDebug>

PluginLoader::PluginLoader()
    : m_handle(nullptr)
    , m_createShapeFunc(nullptr)
    , m_destroyShapeFunc(nullptr)
{
}

PluginLoader::~PluginLoader()
{
    unload();
}

bool PluginLoader::load(const QString &filePath)
{
    unload(); // закрыть предыдущий, если был

    m_handle = dlopen(filePath.toUtf8().constData(), RTLD_LAZY);
    if (!m_handle) {
        qDebug() << "Failed to load library:" << dlerror();
        return false;
    }

    m_createShapeFunc = (Shape*(*)(const QString&, const QPointF&, const QJsonObject&)) dlsym(m_handle, "createShape");
    m_destroyShapeFunc = (void(*)(Shape*)) dlsym(m_handle, "destroyShape");

    if (!m_createShapeFunc || !m_destroyShapeFunc) {
        qDebug() << "Failed to resolve symbols:" << dlerror();
        dlclose(m_handle);
        m_handle = nullptr;
        return false;
    }

    return true;
}

void PluginLoader::unload()
{
    if (m_handle) {
        dlclose(m_handle);
        m_handle = nullptr;
        m_createShapeFunc = nullptr;
        m_destroyShapeFunc = nullptr;
    }
}

Shape* PluginLoader::createShape(const QString &type, const QPointF &center, const QJsonObject &params)
{
    if (!m_createShapeFunc) return nullptr;
    return m_createShapeFunc(type, center, params);
}

void PluginLoader::destroyShape(Shape* shape)
{
    if (m_destroyShapeFunc && shape)
        m_destroyShapeFunc(shape);
}