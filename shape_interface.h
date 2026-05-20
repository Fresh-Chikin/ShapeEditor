#ifndef SHAPE_INTERFACE_H
#define SHAPE_INTERFACE_H

#include <QObject>
#include <QGraphicsObject>
#include <QPointF>
#include <QJsonObject>
#include <QJsonArray>
#include <QStringList>
#include <QtPlugin>
#include <QPainter>
#include <QVector>
#include <QColor>

const QString SHAPE_TYPE_POLYGON  = "polygon";
const QString SHAPE_TYPE_CIRCLE   = "circle";
const QString SHAPE_TYPE_GROUP    = "group";
const QString SHAPE_TYPE_POLYLINE = "polyline";
const QString SHAPE_TYPE_CUSTOM   = "custom";

class ShapeInterface : public QGraphicsObject
{
    Q_OBJECT
public:
    enum Handle {
        HandleNone,
        HandleTopLeft, HandleTopRight, HandleBottomRight, HandleBottomLeft,
        HandleTop, HandleRight, HandleBottom, HandleLeft,
        HandleVertex
    };

    virtual ~ShapeInterface() {}

    // --- Идентификация ---
    virtual QString shapeType() const = 0;
    virtual int id() const = 0;
    virtual void setId(int id) = 0;
    virtual QString getName() const = 0;
    virtual void setName(const QString &name) = 0;

    // --- JSON ---
    virtual QJsonObject toJson() const = 0;
    virtual void fromJson(const QJsonObject &json) = 0;

    // --- Рисование ---
    virtual void draw(QPainter *painter) = 0;

    // --- Геометрия ---
    virtual QRectF boundingRect() const override = 0;
    virtual QPointF center() const = 0;
    virtual void moveBy(qreal dx, qreal dy) = 0;
    virtual void moveAnchor(const QPointF &newAnchor) = 0;
    virtual QPointF anchorPoint() const = 0;
    virtual void setAnchorPoint(const QPointF &pos) = 0;

    // --- Выделение ---
    virtual void setSelected(bool selected) = 0;
    virtual bool isSelected() const = 0;

    // --- Вершины ---
    virtual int vertexCount() const = 0;
    virtual QPointF vertex(int index) const = 0;
    virtual void setVertex(int index, const QPointF &pos) = 0;
    virtual int hitTestVertex(const QPointF &point) const = 0;
    virtual void moveVertex(int index, const QPointF &newPos) = 0;

    // --- Стороны и углы ---
    virtual int sideCount() const = 0;
    virtual qreal sideLength(int index) const = 0;
    virtual qreal vertexAngle(int index) const = 0;
    virtual void setSideLength(int index, qreal newLength) = 0;
    virtual void setVertexAngle(int index, qreal newAngle) = 0;

    // --- Цвета и толщины сторон ---
    virtual QColor edgeColor(int index) const = 0;
    virtual void setEdgeColor(int index, const QColor &color) = 0;
    virtual int edgeWidth(int index) const = 0;
    virtual void setEdgeWidth(int index, int width) = 0;

    // --- Заливка ---
    virtual bool fill() const = 0;
    virtual void setFill(bool f) = 0;
    virtual QColor fillColor() const = 0;
    virtual void setFillColor(const QColor &color) = 0;

    // --- Специфика эллипса ---
    virtual double width() const = 0;
    virtual double height() const = 0;
    virtual void setWidth(double w) = 0;
    virtual void setHeight(double h) = 0;
    virtual double rotationAngle() const = 0;
    virtual void setRotationAngle(double angle) = 0;
    virtual void setLineWidth(int width) = 0;
    virtual QPointF relativeWorldFocus1() const = 0;
    virtual void setRelativeWorldFocus1(const QPointF &focus) = 0;

    // --- Специфика группы ---
    virtual void addChild(ShapeInterface *child) = 0;
    virtual void removeChild(ShapeInterface *child) = 0;
    virtual QVector<ShapeInterface*> takeChildren() = 0;
    virtual ShapeInterface* childAt(const QPointF &point) const = 0;
    virtual bool contains(ShapeInterface *shape) const = 0;
    virtual QList<ShapeInterface*> children() const = 0;

    // --- Клонирование ---
    virtual ShapeInterface* clone() const = 0;
    virtual ShapeInterface* clone(const QPointF &newCenter) const = 0;

    // --- Дополнительные методы ---
    virtual void updateRelativePoints() = 0;
    virtual void scaleBySide(Handle side, const QPointF &from, const QPointF &to, bool keepProportion) = 0;
    virtual bool hitTest(const QPointF &point) const = 0;
    virtual Handle hitTestHandle(const QPointF &point) const = 0;
    virtual bool hitTestAnchor(const QPointF &point) const = 0;
    virtual const QVector<QPointF>& points() const = 0;
    virtual const QVector<QPointF>& relativePoints() const = 0;

signals:
    void changed();
};

class ShapeFactoryInterface
{
public:
    virtual ~ShapeFactoryInterface() {}
    virtual ShapeInterface* createShape(const QString &type,
                                        const QPointF &center,
                                        const QJsonObject &data = QJsonObject()) = 0;
    virtual QStringList supportedTypes() const = 0;
};

#define ShapeFactoryInterface_iid "com.yourcompany.ShapeFactoryInterface/1.0"
Q_DECLARE_INTERFACE(ShapeFactoryInterface, ShapeFactoryInterface_iid)

#endif // SHAPE_INTERFACE_H