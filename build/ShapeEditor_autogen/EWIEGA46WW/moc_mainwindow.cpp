/****************************************************************************
** Meta object code from reading C++ file 'mainwindow.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.13)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../../mainwindow.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'mainwindow.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.13. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_MainWindow_t {
    QByteArrayData data[20];
    char stringdata0[318];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_MainWindow_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_MainWindow_t qt_meta_stringdata_MainWindow = {
    {
QT_MOC_LITERAL(0, 0, 10), // "MainWindow"
QT_MOC_LITERAL(1, 11, 19), // "createShapeFromMenu"
QT_MOC_LITERAL(2, 31, 0), // ""
QT_MOC_LITERAL(3, 32, 14), // "showProperties"
QT_MOC_LITERAL(4, 47, 21), // "updatePropertiesPanel"
QT_MOC_LITERAL(5, 69, 19), // "deleteSelectedShape"
QT_MOC_LITERAL(6, 89, 16), // "applyAnchorPoint"
QT_MOC_LITERAL(7, 106, 19), // "mergeSelectedShapes"
QT_MOC_LITERAL(8, 126, 14), // "addShapeToMenu"
QT_MOC_LITERAL(9, 141, 6), // "Shape*"
QT_MOC_LITERAL(10, 148, 5), // "shape"
QT_MOC_LITERAL(11, 154, 20), // "createRegularPolygon"
QT_MOC_LITERAL(12, 175, 12), // "bringToFront"
QT_MOC_LITERAL(13, 188, 10), // "sendToBack"
QT_MOC_LITERAL(14, 199, 12), // "bringForward"
QT_MOC_LITERAL(15, 212, 12), // "sendBackward"
QT_MOC_LITERAL(16, 225, 19), // "groupSelectedShapes"
QT_MOC_LITERAL(17, 245, 24), // "createGroupFromSelection"
QT_MOC_LITERAL(18, 270, 20), // "ungroupSelectedShape"
QT_MOC_LITERAL(19, 291, 26) // "createNewGroupFromSelected"

    },
    "MainWindow\0createShapeFromMenu\0\0"
    "showProperties\0updatePropertiesPanel\0"
    "deleteSelectedShape\0applyAnchorPoint\0"
    "mergeSelectedShapes\0addShapeToMenu\0"
    "Shape*\0shape\0createRegularPolygon\0"
    "bringToFront\0sendToBack\0bringForward\0"
    "sendBackward\0groupSelectedShapes\0"
    "createGroupFromSelection\0ungroupSelectedShape\0"
    "createNewGroupFromSelected"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_MainWindow[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      16,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       0,       // signalCount

 // slots: name, argc, parameters, tag, flags
       1,    0,   94,    2, 0x08 /* Private */,
       3,    0,   95,    2, 0x08 /* Private */,
       4,    0,   96,    2, 0x08 /* Private */,
       5,    0,   97,    2, 0x08 /* Private */,
       6,    0,   98,    2, 0x08 /* Private */,
       7,    0,   99,    2, 0x08 /* Private */,
       8,    1,  100,    2, 0x08 /* Private */,
      11,    0,  103,    2, 0x08 /* Private */,
      12,    0,  104,    2, 0x08 /* Private */,
      13,    0,  105,    2, 0x08 /* Private */,
      14,    0,  106,    2, 0x08 /* Private */,
      15,    0,  107,    2, 0x08 /* Private */,
      16,    0,  108,    2, 0x08 /* Private */,
      17,    0,  109,    2, 0x08 /* Private */,
      18,    0,  110,    2, 0x08 /* Private */,
      19,    0,  111,    2, 0x08 /* Private */,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 9,   10,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void MainWindow::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<MainWindow *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->createShapeFromMenu(); break;
        case 1: _t->showProperties(); break;
        case 2: _t->updatePropertiesPanel(); break;
        case 3: _t->deleteSelectedShape(); break;
        case 4: _t->applyAnchorPoint(); break;
        case 5: _t->mergeSelectedShapes(); break;
        case 6: _t->addShapeToMenu((*reinterpret_cast< Shape*(*)>(_a[1]))); break;
        case 7: _t->createRegularPolygon(); break;
        case 8: _t->bringToFront(); break;
        case 9: _t->sendToBack(); break;
        case 10: _t->bringForward(); break;
        case 11: _t->sendBackward(); break;
        case 12: _t->groupSelectedShapes(); break;
        case 13: _t->createGroupFromSelection(); break;
        case 14: _t->ungroupSelectedShape(); break;
        case 15: _t->createNewGroupFromSelected(); break;
        default: ;
        }
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        switch (_id) {
        default: *reinterpret_cast<int*>(_a[0]) = -1; break;
        case 6:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 0:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< Shape* >(); break;
            }
            break;
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject MainWindow::staticMetaObject = { {
    QMetaObject::SuperData::link<QMainWindow::staticMetaObject>(),
    qt_meta_stringdata_MainWindow.data,
    qt_meta_data_MainWindow,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *MainWindow::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *MainWindow::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_MainWindow.stringdata0))
        return static_cast<void*>(this);
    return QMainWindow::qt_metacast(_clname);
}

int MainWindow::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QMainWindow::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 16)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 16;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 16)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 16;
    }
    return _id;
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
