#ifndef SHAPE_H
#define SHAPE_H

#include "shape_interface.h"
#include "shapelib_global.h"
#include <QVector>
#include <QTextStream>
#include <QJsonArray>
#include <QPainter>

class SHAPELIB_EXPORT Shape : public ShapeInterface
{
    Q_OBJECT
    Q_INTERFACES(ShapeInterface)
public:
    using Handle = ShapeInterface::Handle;   // используем тип из интерфейса

    explicit Shape(QGraphicsItem *parent = nullptr);
    ~Shape() override;

    // Реализация shapeType() из интерфейса (возвращает строку)
    QString shapeType() const override = 0;   // чисто виртуальный, каждый наследник должен реализовать

    // --- JSON ---
    QJsonObject toJson() const override = 0;
    void fromJson(const QJsonObject &json) override = 0;
    static QJsonArray pointToJson(const QPointF &p);
    static QPointF jsonToPoint(const QJsonArray &arr);
    static QJsonArray colorToJson(const QColor &c);
    static QColor jsonToColor(const QJsonValue &v);

    // --- Идентификатор и имя ---
    int id() const { return m_id; }
    void setId(int id) { m_id = id; }
    virtual QString getName() const { return m_name; }
    virtual void setName(const QString &name) { m_name = name; }

    // --- Чисто виртуальные методы (некоторые уже из интерфейса) ---
    virtual void draw(QPainter *painter) override = 0;
    virtual int sideCount() const = 0;
    virtual Shape* clone(const QPointF &newCenter) const = 0;

    // --- Параметры сторон (опционально) ---
    virtual qreal sideLength(int index) const { Q_UNUSED(index); return 0; }
    virtual qreal vertexAngle(int index) const { Q_UNUSED(index); return 0; }
    virtual void setSideLength(int index, qreal newLength) { Q_UNUSED(index); Q_UNUSED(newLength); }
    virtual void setVertexAngle(int index, qreal newAngle) { Q_UNUSED(index); Q_UNUSED(newAngle); }
    virtual void setEdgeWidth(int index, int width) { Q_UNUSED(index); Q_UNUSED(width); }

    // --- Проверки попадания ---
    virtual bool hitTest(const QPointF &point) const;
    int hitTestVertex(const QPointF &point) const override;
    virtual bool hitTestAnchor(const QPointF &point) const;
    virtual Handle hitTestHandle(const QPointF &point) const;

    // --- Операции с фигурой ---
    void moveBy(qreal dx, qreal dy) override;
    virtual void moveAnchor(const QPointF &newAnchor);
    void moveVertex(int index, const QPointF &newPos) override;
    virtual void updateRelativePoints();
    virtual void scaleBySide(Handle side, const QPointF &from, const QPointF &to, bool keepProportion);

    // --- Геометрия ---
    QRectF boundingRect() const override;
    QPointF center() const override;

    // --- Свойства ---
    QVector<QColor> edgeColors;
    QVector<int> edgeWidths;
    bool fill;
    QColor fillColor;

    // --- Доступ к точкам ---
    const QVector<QPointF>& points() const { return m_points; }
    const QVector<QPointF>& relativePoints() const { return m_relativePoints; }

    // --- Выделение ---
    void setSelected(bool sel) override;
    bool isSelected() const override { return m_selected; }
    QPointF anchorPoint() const override { return m_anchorPoint; }
    void setAnchorPoint(const QPointF &pos) override { moveAnchor(pos); }

    // --- Специфичные методы для эллипса ---
    virtual void setWidth(double w) { Q_UNUSED(w); }
    virtual void setHeight(double h) { Q_UNUSED(h); }
    virtual double width() const { return 0; }
    virtual double height() const { return 0; }
    virtual void setRotationAngle(double angle) { Q_UNUSED(angle); }
    virtual double rotationAngle() const { return 0; }
    virtual void setLineWidth(int width) { Q_UNUSED(width); }
    virtual QPointF relativeWorldFocus1() const { return QPointF(); }
    virtual void setRelativeWorldFocus1(const QPointF &focus) { Q_UNUSED(focus); }

    // --- Специфичные методы для группы ---
    virtual void addChild(ShapeInterface *child) override { Q_UNUSED(child); }
    virtual void removeChild(ShapeInterface *child) override { Q_UNUSED(child); }
    virtual QVector<ShapeInterface*> takeChildren() override { return QVector<ShapeInterface*>(); }
    virtual ShapeInterface* childAt(const QPointF &point) const override { Q_UNUSED(point); return nullptr; }
    virtual bool contains(ShapeInterface *shape) const override { Q_UNUSED(shape); return false; }
    virtual QList<ShapeInterface*> children() const override { return QList<ShapeInterface*>(); }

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