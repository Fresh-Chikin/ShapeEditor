#ifndef SHAPE_H
#define SHAPE_H

#include "shape_interface.h"
#include "shapelib_global.h"
#include <QVector>
#include <QTextStream>
#include <QJsonArray>
#include <QPainter>
#include <cmath>

class SHAPELIB_EXPORT Shape : public ShapeInterface
{
    Q_OBJECT
    Q_INTERFACES(ShapeInterface)
public:
    explicit Shape(QGraphicsItem *parent = nullptr);
    ~Shape() override;

    // Чисто виртуальные методы (должны быть переопределены в наследниках)
    virtual QString shapeType() const = 0;
    virtual QJsonObject toJson() const = 0;
    virtual void fromJson(const QJsonObject &json) = 0;
    virtual void draw(QPainter *painter) = 0;
    virtual ShapeInterface* clone(const QPointF &newCenter) const = 0;

    // Реализация всех остальных методов интерфейса
    int id() const override { return m_id; }
    void setId(int id) override { m_id = id; }
    QString getName() const override { return m_name; }
    void setName(const QString &name) override { m_name = name; }

    QRectF boundingRect() const override;
    QPointF center() const override;
    void moveBy(qreal dx, qreal dy) override;
    void moveAnchor(const QPointF &newAnchor) override;
    QPointF anchorPoint() const override { return m_anchorPoint; }
    void setAnchorPoint(const QPointF &pos) override { moveAnchor(pos); }

    void setSelected(bool sel) override;
    bool isSelected() const override { return m_selected; }

    int vertexCount() const override { return m_points.size(); }
    QPointF vertex(int index) const override;
    void setVertex(int index, const QPointF &pos) override;
    int hitTestVertex(const QPointF &point) const override;
    void moveVertex(int index, const QPointF &newPos) override;

    int sideCount() const override { return m_points.size(); }
    qreal sideLength(int index) const override;
    qreal vertexAngle(int index) const override;
    void setSideLength(int index, qreal newLength) override;
    void setVertexAngle(int index, qreal newAngle) override;

    QColor edgeColor(int index) const override { return edgeColors.value(index); }
    void setEdgeColor(int index, const QColor &color) override;
    int edgeWidth(int index) const override { return edgeWidths.value(index); }
    void setEdgeWidth(int index, int width) override;

    bool fill() const override { return m_fill; }
    void setFill(bool f) override;
    QColor fillColor() const override { return m_fillColor; }
    void setFillColor(const QColor &color) override;

    double width() const override { return 0; }
    double height() const override { return 0; }
    void setWidth(double w) override { Q_UNUSED(w); }
    void setHeight(double h) override { Q_UNUSED(h); }
    double rotationAngle() const override { return 0; }
    void setRotationAngle(double angle) override { Q_UNUSED(angle); }
    void setLineWidth(int width) override { Q_UNUSED(width); }
    QPointF relativeWorldFocus1() const override { return QPointF(); }
    void setRelativeWorldFocus1(const QPointF &focus) override { Q_UNUSED(focus); }

    void addChild(ShapeInterface *child) override;
    void removeChild(ShapeInterface *child) override;
    QVector<ShapeInterface*> takeChildren() override;
    ShapeInterface* childAt(const QPointF &point) const override;
    bool contains(ShapeInterface *shape) const override;
    QList<ShapeInterface*> children() const override;

    ShapeInterface* clone() const override { return clone(center()); }

    void updateRelativePoints() override;
    void scaleBySide(Handle side, const QPointF &from, const QPointF &to, bool keepProportion) override;
    bool hitTest(const QPointF &point) const override;
    Handle hitTestHandle(const QPointF &point) const override;
    bool hitTestAnchor(const QPointF &point) const override;
    const QVector<QPointF>& points() const override { return m_points; }
    const QVector<QPointF>& relativePoints() const override { return m_relativePoints; }

    // Статические вспомогательные методы
    static QJsonArray pointToJson(const QPointF &p);
    static QPointF jsonToPoint(const QJsonArray &arr);
    static QJsonArray colorToJson(const QColor &c);
    static QColor jsonToColor(const QJsonValue &v);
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

    QVector<QColor> edgeColors;
    QVector<int> edgeWidths;
    bool m_fill;
    QColor m_fillColor;

    static const int HANDLE_SIZE = 8;
};

#endif // SHAPE_H