#include <QApplication>
#include <dlfcn.h>
#include <QDebug>
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv
    );

    
    void *handle = dlopen("./libShapeLib.so", RTLD_LAZY);
    if (handle) {
        qDebug() << "Library loaded successfully";
        const char* (*versionFunc)() = (const char* (*)()) dlsym(handle, "pluginVersion");
        if (versionFunc) {
            qDebug() << "Plugin version:" << versionFunc();
        }
    } else {
        qDebug() << "Failed to load library:" << dlerror();
    }

    MainWindow w;
    w.show();
    return a.exec();
}