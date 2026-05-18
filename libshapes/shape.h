#ifndef SHAPE_H
#define SHAPE_H

#include <QGraphicsObject>
#include <QPainter>
#include <QVector>
#include <QTextStream>
#include <QJsonObject>
#include <QJsonArray>
#include "shapelib_global.h"

enum ShapeType {
    ST_UNDEFINED,
    ST_POLYGON,
    ST_CIRCLE,
    ST_GROUP,
    ST_POLYLINE,
    ST_CUSTOM
};

class SHAPELIB_EXPORT Shape : public QGraphicsObject
{
    Q_OBJECT
public:
    enum Handle { 
        HandleNone, 
        HandleTopLeft, HandleTopRight, HandleBottomRight, HandleBottomLeft,
        HandleTop, HandleRight, HandleBottom, HandleLeft,
        HandleVertex
    };

    explicit Shape(QGraphicsItem *parent = nullptr);
    virtual ~Shape();

    // --- Идентификация типа ---
    virtual ShapeType shapeType() const = 0;

    // --- Сериализация JSON ---
    virtual QJsonObject toJson() const = 0;
    virtual void fromJson(const QJsonObject &json) = 0;
    static QJsonArray pointToJson(const QPointF &p);
    static QPointF jsonToPoint(const QJsonArray &arr);
    static QJsonArray colorToJson(const QColor &c);
    static QColor jsonToColor(const QJsonValue &v);

    // --- Идентификатор и имя ---
    int id() const { return m_id; }
    void setId(int id) { m_id = id; }
    virtual QString getName() const { return m_name; }
    virtual void setName(const QString &name) { m_name = name; }

    // --- Чисто виртуальные методы ---
    virtual void draw(QPainter *painter) = 0;
    virtual int sideCount() const = 0;
    virtual QString itemType() const = 0;
    virtual Shape* clone(const QPointF &newCenter) const = 0;

    // --- Параметры сторон (реализации по умолчанию) ---
    virtual qreal sideLength(int index) const { Q_UNUSED(index); return 0; }
    virtual qreal vertexAngle(int index) const { Q_UNUSED(index); return 0; }
    virtual void setSideLength(int index, qreal newLength) { Q_UNUSED(index); Q_UNUSED(newLength); }
    virtual void setVertexAngle(int index, qreal newAngle) { Q_UNUSED(index); Q_UNUSED(newAngle); }
    virtual void setEdgeWidth(int index, int width) { Q_UNUSED(index); Q_UNUSED(width); }

    // --- Проверки попадания ---
    virtual bool hitTest(const QPointF &point) const;
    virtual int hitTestVertex(const QPointF &point) const;
    virtual bool hitTestAnchor(const QPointF &point) const;
    virtual Handle hitTestHandle(const QPointF &point) const;

    // --- Операции с фигурой ---
    virtual void moveBy(qreal dx, qreal dy);
    virtual void moveAnchor(const QPointF &newAnchor);
    virtual void moveVertex(int index, const QPointF &newPos);
    virtual void updateRelativePoints();
    virtual void scaleBySide(Handle side, const QPointF &from, const QPointF &to, bool keepProportion);

    // --- Геометрия ---
    virtual QRectF boundingRect() const override;
    virtual QPointF center() const;

    // --- Свойства (цвета, толщины, заливка) ---
    QVector<QColor> edgeColors;
    QVector<int> edgeWidths;
    bool fill;
    QColor fillColor;

    // --- Доступ к точкам ---
    const QVector<QPointF>& points() const { return m_points; }
    const QVector<QPointF>& relativePoints() const { return m_relativePoints; }

    // --- Выделение ---
    void setSelected(bool sel);
    bool isSelected() const { return m_selected; }
    QPointF anchorPoint() const { return m_anchorPoint; }

    // --- Специфичные методы для эллипса (будут переопределены в CircleShape) ---
    virtual void setWidth(double w) { Q_UNUSED(w); }
    virtual void setHeight(double h) { Q_UNUSED(h); }
    virtual double width() const { return 0; }
    virtual double height() const { return 0; }
    virtual void setRotationAngle(double angle) { Q_UNUSED(angle); }
    virtual double rotationAngle() const { return 0; }
    virtual void setLineWidth(int width) { Q_UNUSED(width); }
    virtual QPointF relativeWorldFocus1() const { return QPointF(); }
    virtual void setRelativeWorldFocus1(const QPointF &focus) { Q_UNUSED(focus); }

    // --- Специфичные методы для группы (будут переопределены в GroupShape) ---
    virtual void addChild(Shape *child) { Q_UNUSED(child); }
    virtual void removeChild(Shape *child) { Q_UNUSED(child); }
    virtual QVector<Shape*> takeChildren() { return QVector<Shape*>(); }
    virtual Shape* childAt(const QPointF &point) const { Q_UNUSED(point); return nullptr; }
    virtual bool contains(Shape *shape) const { Q_UNUSED(shape); return false; }

    // --- Статические вспомогательные методы ---
    static void skipComments(QTextStream &in);
    static QString readNonEmptyLine(QTextStream &in);

protected:
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;
    void drawResizeHandles(QPainter *painter);
    void drawAnchorHandle(QPainter *painter);
    void drawVirtualBounds(QPainter *painter);

    static int nextId;
    int m_id;
    QPointF m_anchorPoint;
    QVector<QPointF> m_points;
    QVector<QPointF> m_relativePoints;
    bool m_selected;
    QString m_name;

    static const int HANDLE_SIZE = 8;
};

#endif // SHAPE_H