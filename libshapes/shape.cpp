#include "shape.h"
#include <QStyleOptionGraphicsItem>
#include <QLineF>
#include <cmath>

int Shape::nextId = 1;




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
    return QRectF(minX - HANDLE_SIZE, minY - HANDLE_SIZE,
                  maxX - minX + 2*HANDLE_SIZE, maxY - minY + 2*HANDLE_SIZE);
}

void Shape::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    Q_UNUSED(option); Q_UNUSED(widget);
    draw(painter);
    if (m_selected) {
        drawVirtualBounds(painter);
        drawResizeHandles(painter);
        drawAnchorHandle(painter);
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
        if (handleRect.contains(point)) return i;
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
    for (QPointF &p : m_points) p += QPointF(dx, dy);
    m_anchorPoint += QPointF(dx, dy);
    update();
    emit changed();
}

void Shape::moveAnchor(const QPointF &newAnchor)
{
    prepareGeometryChange();
    m_anchorPoint = newAnchor;
    updateRelativePoints();
    update();
    emit changed();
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
        sumX += p.x(); sumY += p.y();
    }
    return QPointF(sumX / m_points.size(), sumY / m_points.size());
}

void Shape::setSelected(bool sel)
{
    m_selected = sel;
    update();
    emit changed();
}

QPointF Shape::vertex(int index) const
{
    if (index >= 0 && index < m_points.size())
        return m_points[index];
    return QPointF();
}

void Shape::setVertex(int index, const QPointF &pos)
{
    if (index < 0 || index >= m_points.size()) return;
    prepareGeometryChange();
    m_points[index] = pos;
    updateRelativePoints();
    update();
}

void Shape::moveVertex(int index, const QPointF &newPos)
{
    setVertex(index, newPos);
}

qreal Shape::sideLength(int index) const
{
    int n = m_points.size();
    if (n < 2 || index < 0 || index >= n) return 0;
    int next = (index + 1) % n;
    return QLineF(m_points[index], m_points[next]).length();
}

qreal Shape::vertexAngle(int index) const
{
    int n = m_points.size();
    if (n < 3) return 0;
    int prev = (index - 1 + n) % n;
    int next = (index + 1) % n;
    QPointF v1 = m_points[prev] - m_points[index];
    QPointF v2 = m_points[next] - m_points[index];
    qreal len1 = std::hypot(v1.x(), v1.y());
    qreal len2 = std::hypot(v2.x(), v2.y());
    if (len1 < 1e-6 || len2 < 1e-6) return 0;
    qreal dot = QPointF::dotProduct(v1, v2);
    qreal cos = dot / (len1 * len2);
    cos = qBound<qreal>(-1.0, cos, 1.0);
    return std::acos(cos) * 180.0 / M_PI;
}

void Shape::setSideLength(int index, qreal newLength)
{
    int n = m_points.size();
    if (n < 2 || index < 0 || index >= n) return;
    int next = (index + 1) % n;
    QLineF line(m_points[index], m_points[next]);
    qreal current = line.length();
    if (qFuzzyCompare(current, newLength)) return;
    QPointF dir = (m_points[next] - m_points[index]) / current;
    QPointF newNext = m_points[index] + dir * newLength;
    prepareGeometryChange();
    m_points[next] = newNext;
    updateRelativePoints();
    update();
}

void Shape::setVertexAngle(int index, qreal newAngle)
{
    int n = m_points.size();
    if (n < 3 || index < 0 || index >= n) return;
    int prev = (index - 1 + n) % n;
    int next = (index + 1) % n;
    QLineF line1(m_points[prev], m_points[index]);
    QLineF line2(m_points[index], m_points[next]);
    qreal currentAngle = line1.angleTo(line2);
    if (qFuzzyCompare(currentAngle, newAngle)) return;
    qreal delta = newAngle - currentAngle;
    QLineF rotated = line2;
    rotated.setAngle(rotated.angle() + delta);
    QPointF newNext = rotated.p2();
    prepareGeometryChange();
    m_points[next] = newNext;
    updateRelativePoints();
    update();
}

void Shape::setEdgeColor(int index, const QColor &color)
{
    if (index < 0 || index >= edgeColors.size()) return;
    edgeColors[index] = color;
    update();
}

void Shape::setEdgeWidth(int index, int width)
{
    if (index < 0 || index >= edgeWidths.size()) return;
    if (edgeWidths[index] == width) return;
    prepareGeometryChange();
    edgeWidths[index] = width;
    update();
}

void Shape::setFill(bool f)
{
    m_fill = f;
    update();
}

void Shape::setFillColor(const QColor &color)
{
    m_fillColor = color;
    update();
}

void Shape::addChild(ShapeInterface *child) { Q_UNUSED(child); }
void Shape::removeChild(ShapeInterface *child) { Q_UNUSED(child); }
QVector<ShapeInterface*> Shape::takeChildren() { return QVector<ShapeInterface*>(); }
ShapeInterface* Shape::childAt(const QPointF &point) const { Q_UNUSED(point); return nullptr; }
bool Shape::contains(ShapeInterface *shape) const { Q_UNUSED(shape); return false; }
QList<ShapeInterface*> Shape::children() const { return QList<ShapeInterface*>(); }

void Shape::scaleBySide(Handle side, const QPointF &from, const QPointF &to, bool keepProportion)
{
    Q_UNUSED(side); Q_UNUSED(from); Q_UNUSED(to); Q_UNUSED(keepProportion);
}

ShapeInterface::Handle Shape::hitTestHandle(const QPointF &point) const
{
    QRectF rect = boundingRect();
    QPointF tl = rect.topLeft(), tr = rect.topRight();
    QPointF br = rect.bottomRight(), bl = rect.bottomLeft();
    QRectF handleRect(point.x() - HANDLE_SIZE/2, point.y() - HANDLE_SIZE/2, HANDLE_SIZE, HANDLE_SIZE);
    if (handleRect.contains(tl)) return HandleTopLeft;
    if (handleRect.contains(tr)) return HandleTopRight;
    if (handleRect.contains(br)) return HandleBottomRight;
    if (handleRect.contains(bl)) return HandleBottomLeft;
    const int threshold = 5;
    if (qAbs(point.x() - tl.x()) < threshold && point.y() > tl.y() && point.y() < bl.y()) return HandleLeft;
    if (qAbs(point.x() - tr.x()) < threshold && point.y() > tr.y() && point.y() < br.y()) return HandleRight;
    if (qAbs(point.y() - tl.y()) < threshold && point.x() > tl.x() && point.x() < tr.x()) return HandleTop;
    if (qAbs(point.y() - bl.y()) < threshold && point.x() > bl.x() && point.x() < br.x()) return HandleBottom;
    return HandleNone;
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