#include "shape.h"
#include <QStyleOptionGraphicsItem>
#include <QJsonArray>
#include <QJsonObject>
int Shape::nextId = 1;

Shape::Shape(QGraphicsItem *parent)
    : QGraphicsObject(parent), m_selected(false), m_id(nextId++)
{
    setFlag(QGraphicsItem::ItemIsSelectable, false);
    setFlag(QGraphicsItem::ItemIsMovable, false);
}

Shape::~Shape() {}

QRectF Shape::boundingRect() const
{
    if (m_points.isEmpty()) return QRectF();

    qreal minX = m_points[0].x(), minY = m_points[0].y();
    qreal maxX = minX, maxY = minY;

    for (const QPointF &p : m_points) {
        if (p.x() < minX) minX = p.x();
        if (p.x() > maxX) maxX = p.x();
        if (p.y() < minY) minY = p.y();
        if (p.y() > maxY) maxY = p.y();
    }

    // Добавляем место для маркеров
    return QRectF(minX - HANDLE_SIZE, minY - HANDLE_SIZE,
                  maxX - minX + 2*HANDLE_SIZE, maxY - minY + 2*HANDLE_SIZE);
}

void Shape::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    Q_UNUSED(option);
    Q_UNUSED(widget);

    // Рисуем саму фигуру (реализуется в потомках)
    draw(painter);

    // Если фигура выделена — рисуем дополнительные элементы
    if (m_selected) {
        drawVirtualBounds(painter);   // бледный контур boundingRect
        drawResizeHandles(painter);   // маркеры вершин
        drawAnchorHandle(painter);    // точка привязки
    }
}

void Shape::drawResizeHandles(QPainter *painter)
{
    painter->setBrush(Qt::white);
    painter->setPen(QPen(Qt::black, 1));
    for (const QPointF &p : m_points) {
        painter->drawRect(QRectF(p.x() - HANDLE_SIZE/2, p.y() - HANDLE_SIZE/2,
                                 HANDLE_SIZE, HANDLE_SIZE));
    }
}

void Shape::drawAnchorHandle(QPainter *painter)
{
    painter->setBrush(Qt::red);
    painter->setPen(Qt::NoPen);
    painter->drawEllipse(m_anchorPoint, HANDLE_SIZE/2, HANDLE_SIZE/2);
}

void Shape::drawVirtualBounds(QPainter *painter)
{
    QRectF rect = boundingRect().adjusted(HANDLE_SIZE, HANDLE_SIZE,
                                          -HANDLE_SIZE, -HANDLE_SIZE);
    painter->setPen(QPen(Qt::gray, 1, Qt::DashLine));
    painter->setBrush(Qt::NoBrush);
    painter->drawRect(rect);
}

bool Shape::hitTest(const QPointF &point) const
{
    return boundingRect().contains(point);
}

int Shape::hitTestVertex(const QPointF &point) const
{
    for (int i = 0; i < m_points.size(); ++i) {
        QRectF handleRect(m_points[i].x() - HANDLE_SIZE/2,
                          m_points[i].y() - HANDLE_SIZE/2,
                          HANDLE_SIZE, HANDLE_SIZE);
        if (handleRect.contains(point))
            return i;
    }
    return -1;
}

bool Shape::hitTestAnchor(const QPointF &point) const
{
    QRectF anchorRect(m_anchorPoint.x() - HANDLE_SIZE/2,
                      m_anchorPoint.y() - HANDLE_SIZE/2,
                      HANDLE_SIZE, HANDLE_SIZE);
    return anchorRect.contains(point);
}

void Shape::moveBy(qreal dx, qreal dy)
{
    prepareGeometryChange();
    for (QPointF &p : m_points)
        p += QPointF(dx, dy);
    m_anchorPoint += QPointF(dx, dy);
    update();
}



void Shape::moveVertex(int index, const QPointF &newPos)
{
    if (index < 0 || index >= m_points.size()) return;
    prepareGeometryChange();
    m_points[index] = newPos;
    updateRelativePoints();
    update();
}

void Shape::updateRelativePoints()
{
    m_relativePoints.clear();
    for (const QPointF &p : m_points)
        m_relativePoints.append(p - m_anchorPoint);
}

QPointF Shape::center() const
{
    if (m_points.isEmpty()) return QPointF();
    qreal sumX = 0, sumY = 0;
    for (const QPointF &p : m_points) {
        sumX += p.x();
        sumY += p.y();
    }
    return QPointF(sumX / m_points.size(), sumY / m_points.size());
}

void Shape::setSelected(bool sel)
{
    m_selected = sel;
    update();
}
void Shape::moveAnchor(const QPointF &newAnchor)
{
    prepareGeometryChange();
    m_anchorPoint = newAnchor;
    updateRelativePoints(); // пересчитываем относительные координаты
    update();
}

Shape::Handle Shape::hitTestHandle(const QPointF &point) const
{
    QRectF rect = boundingRect();
    QPointF tl = rect.topLeft();
    QPointF tr = rect.topRight();
    QPointF br = rect.bottomRight();
    QPointF bl = rect.bottomLeft();

    // Проверяем углы (как раньше)
    QRectF handleRect(point.x() - HANDLE_SIZE/2, point.y() - HANDLE_SIZE/2,
                      HANDLE_SIZE, HANDLE_SIZE);
    if (handleRect.contains(tl)) return HandleTopLeft;
    if (handleRect.contains(tr)) return HandleTopRight;
    if (handleRect.contains(br)) return HandleBottomRight;
    if (handleRect.contains(bl)) return HandleBottomLeft;

    // Проверяем стороны (приблизительно по границе)
    const int threshold = 5; // пикселей
    if (qAbs(point.x() - tl.x()) < threshold && point.y() > tl.y() && point.y() < bl.y())
        return HandleLeft;
    if (qAbs(point.x() - tr.x()) < threshold && point.y() > tr.y() && point.y() < br.y())
        return HandleRight;
    if (qAbs(point.y() - tl.y()) < threshold && point.x() > tl.x() && point.x() < tr.x())
        return HandleTop;
    if (qAbs(point.y() - bl.y()) < threshold && point.x() > bl.x() && point.x() < br.x())
        return HandleBottom;

    return HandleNone;
}

void Shape::scaleBySide(Handle side, const QPointF &from, const QPointF &to, bool keepProportion)
{
    Q_UNUSED(side);
    Q_UNUSED(from);
    Q_UNUSED(to);
    Q_UNUSED(keepProportion);
    // Базовая версия ничего не делает
}

void Shape::setEdgeWidth(int /*index*/, int /*width*/)
{
    // Ничего не делаем по умолчанию
}

void Shape::skipComments(QTextStream &in)
{
    while (true) {
        qint64 pos = in.pos();
        QString line = in.readLine();
        if (line.isNull()) break;
        if (!line.startsWith('#')) {
            in.seek(pos);
            break;
        }
    }
}

QString Shape::readNonEmptyLine(QTextStream &in)
{
    while (!in.atEnd()) {
        QString line = in.readLine();
        if (line.isNull()) continue;
        line = line.trimmed();
        if (line.isEmpty()) continue;
        if (line.startsWith('#')) continue;
        return line;
    }
    return QString();
}

QJsonArray Shape::pointToJson(const QPointF &p)
{
    return QJsonArray({p.x(), p.y()});
}

QPointF Shape::jsonToPoint(const QJsonArray &arr)
{
    if (arr.size() >= 2)
        return QPointF(arr[0].toDouble(), arr[1].toDouble());
    return QPointF();
}

QJsonArray Shape::colorToJson(const QColor &c)
{
    return QJsonArray({c.red(), c.green(), c.blue(), c.alpha()});
}

QColor Shape::jsonToColor(const QJsonValue &v)
{
    QJsonArray arr = v.toArray();
    if (arr.size() >= 3)
        return QColor(arr[0].toInt(), arr[1].toInt(), arr[2].toInt(),
                      arr.size() >= 4 ? arr[3].toInt() : 255);
    else if (v.isString())
        return QColor(v.toString());
    return Qt::black;
}
