#ifndef SHAPE_H
#define SHAPE_H
#define ABSTRACT

#include <QGraphicsObject>
#include <QPainter>
#include <QVector>
#include <QTextStream>
#include "shapelib_global.h"



// Базовый абстрактный класс фигуры
 class SHAPELIB_EXPORT Shape : public QGraphicsObject
{
    Q_OBJECT
public:

enum Handle { 
    HandleNone, 
    HandleTopLeft, HandleTopRight, HandleBottomRight, HandleBottomLeft,
    HandleTop, HandleRight, HandleBottom, HandleLeft,   // стороны
    HandleVertex  // существующие вершины (для многоугольников)
};

    explicit Shape(QGraphicsItem *parent = nullptr);
    virtual ~Shape();

// Вместо старых save/load (можно оставить для совместимости, но не использовать)
virtual QJsonObject toJson() const = 0;
virtual void fromJson(const QJsonObject &json) = 0;

// Вспомогательные статические методы для преобразования точек
static QJsonArray pointToJson(const QPointF &p);
static QPointF jsonToPoint(const QJsonArray &arr);
static QJsonArray colorToJson(const QColor &c);
static QColor jsonToColor(const QJsonValue &v);

    int id() const { return m_id; }
    void setId(int id) { m_id = id; }

static void skipComments(QTextStream &in);
static QString readNonEmptyLine(QTextStream &in);

    virtual QString getName() const { return m_name; }
    virtual void setName(const QString &name) { m_name = name; }
    
    // Чисто виртуальные методы, которые должны реализовать потомки
    virtual void draw(QPainter *painter) = 0;          // рисование самой фигуры
    virtual int sideCount() const = 0;     
                // количество 
    virtual qreal sideLength(int index) const { return 0; }
virtual qreal vertexAngle(int index) const { return 0; }
virtual void setSideLength(int index, qreal newLength) { Q_UNUSED(index); Q_UNUSED(newLength); }
virtual void setVertexAngle(int index, qreal newAngle) { Q_UNUSED(index); Q_UNUSED(newAngle); }            

    // Проверки на попадание в различные области
    virtual bool hitTest(const QPointF &point) const;  // попадание внутрь фигуры
    virtual int hitTestVertex(const QPointF &point) const; // попадание в вершину (индекс или -1)
    virtual bool hitTestAnchor(const QPointF &point) const; // попадание в точку привязки
    virtual Handle hitTestHandle(const QPointF &point) const;

    // Операции с фигурой
    virtual void moveBy(qreal dx, qreal dy);
    virtual void moveAnchor(const QPointF &newAnchor); // переместить якорь
    virtual void moveVertex(int index, const QPointF &newPos); // переместить вершину
    virtual void updateRelativePoints(); // пересчёт относительных координат
    virtual void scaleBySide(Handle side, const QPointF &from, const QPointF &to, bool keepProportion);

   virtual  QRectF boundingRect() const override;
   virtual Shape* clone(const QPointF &newCenter) const = 0;

    virtual void save(QTextStream &out) const = 0;
    virtual void load(QTextStream &in) = 0;
    virtual QString itemType() const = 0;   // возвращает строковый тип фигуры

    virtual void setEdgeWidth(int index, int width);

    // Геттеры/сеттеры
    void setSelected(bool sel);
    bool isSelected() const { return m_selected; }
    QPointF anchorPoint() const { return m_anchorPoint; }
    virtual QPointF center() const; // центр масс (среднее вершин)

    // Свойства сторон (цвет и толщина)
    QVector<QColor> edgeColors;
    QVector<int> edgeWidths;

    // Заливка
    bool fill;
    QColor fillColor;

    // Доступ к точкам
    const QVector<QPointF>& points() const { return m_points; }
    const QVector<QPointF>& relativePoints() const { return m_relativePoints; }

protected:

    static int nextId; 
    int m_id;

    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

    void drawResizeHandles(QPainter *painter);   // рисует квадратики на вершинах
    void drawAnchorHandle(QPainter *painter);    // рисует красную точку-якорь
    void drawVirtualBounds(QPainter *painter);   // рисует бледный контур виртуальной фигуры (bounding rect)

    QPointF m_anchorPoint;           // точка привязки (абсолютные координаты)
    QVector<QPointF> m_points;        // абсолютные координаты вершин
    QVector<QPointF> m_relativePoints;// координаты вершин относительно точки привязки
    bool m_selected;
     QString m_name; 

    static const int HANDLE_SIZE = 8; // размер маркеров вершин
};

#endif // SHAPE_H