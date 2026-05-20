/****************************************************************************
** Meta object code from reading C++ file 'shapesplugin.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.13)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../../shapesplugin.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#include <QtCore/qplugin.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'shapesplugin.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.13. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_ShapesPlugin_t {
    QByteArrayData data[1];
    char stringdata0[13];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_ShapesPlugin_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_ShapesPlugin_t qt_meta_stringdata_ShapesPlugin = {
    {
QT_MOC_LITERAL(0, 0, 12) // "ShapesPlugin"

    },
    "ShapesPlugin"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_ShapesPlugin[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       0,    0, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       0,       // signalCount

       0        // eod
};

void ShapesPlugin::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    (void)_o;
    (void)_id;
    (void)_c;
    (void)_a;
}

QT_INIT_METAOBJECT const QMetaObject ShapesPlugin::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_ShapesPlugin.data,
    qt_meta_data_ShapesPlugin,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *ShapesPlugin::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *ShapesPlugin::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_ShapesPlugin.stringdata0))
        return static_cast<void*>(this);
    if (!strcmp(_clname, "ShapeFactoryInterface"))
        return static_cast< ShapeFactoryInterface*>(this);
    if (!strcmp(_clname, "com.yourcompany.ShapeFactoryInterface/1.0"))
        return static_cast< ShapeFactoryInterface*>(this);
    return QObject::qt_metacast(_clname);
}

int ShapesPlugin::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    return _id;
}

QT_PLUGIN_METADATA_SECTION
static constexpr unsigned char qt_pluginMetaData[] = {
    'Q', 'T', 'M', 'E', 'T', 'A', 'D', 'A', 'T', 'A', ' ', '!',
    // metadata version, Qt version, architectural requirements
    0, QT_VERSION_MAJOR, QT_VERSION_MINOR, qPluginArchRequirements(),
    0xbf, 
    // "IID"
    0x02,  0x78,  0x29,  'c',  'o',  'm',  '.',  'y', 
    'o',  'u',  'r',  'c',  'o',  'm',  'p',  'a', 
    'n',  'y',  '.',  'S',  'h',  'a',  'p',  'e', 
    'F',  'a',  'c',  't',  'o',  'r',  'y',  'I', 
    'n',  't',  'e',  'r',  'f',  'a',  'c',  'e', 
    '/',  '1',  '.',  '0', 
    // "className"
    0x03,  0x6c,  'S',  'h',  'a',  'p',  'e',  's', 
    'P',  'l',  'u',  'g',  'i',  'n', 
    // "MetaData"
    0x04,  0xa2,  0x64,  'n',  'a',  'm',  'e',  0x74, 
    'S',  'h',  'a',  'p',  'e',  ' ',  'E',  'd', 
    'i',  't',  'o',  'r',  ' ',  'L',  'i',  'b', 
    'r',  'a',  'r',  'y',  0x67,  'v',  'e',  'r', 
    's',  'i',  'o',  'n',  0x63,  '1',  '.',  '0', 
    0xff, 
};
QT_MOC_EXPORT_PLUGIN(ShapesPlugin, ShapesPlugin)

QT_WARNING_POP
QT_END_MOC_NAMESPACE
