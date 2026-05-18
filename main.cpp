#include <QApplication>
#include <dlfcn.h>
#include <QDebug>
#include "mainwindow.h"

// Определяем типы указателей на фабричные функции
typedef Shape* (*CreateShapeFunc)(const QString&, const QPointF&, const QJsonObject&);
typedef void (*DestroyShapeFunc)(Shape*);

// Глобальные переменные для хранения указателей (чтобы были доступны в mainwindow.cpp)
CreateShapeFunc g_createShape = nullptr;
DestroyShapeFunc g_destroyShape = nullptr;

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    void *handle = dlopen("./libShapeLib.so", RTLD_LAZY);
    if (!handle) {
        qDebug() << "Failed to load library:" << dlerror();
        return -1;
    }

    g_createShape = (CreateShapeFunc) dlsym(handle, "createShape");
    g_destroyShape = (DestroyShapeFunc) dlsym(handle, "destroyShape");
    auto setCreateShapeFunc = (void(*)(CreateShapeFunc)) dlsym(handle, "setCreateShapeFunc");
    if (setCreateShapeFunc) setCreateShapeFunc(g_createShape);

    if (!g_createShape || !g_destroyShape) {
        qDebug() << "Failed to get symbols";
        dlclose(handle);
        return -1;
    }

    MainWindow w;
    w.show();
    return a.exec();
}