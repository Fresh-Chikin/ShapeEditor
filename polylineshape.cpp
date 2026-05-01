#include "polylineshape.h"
#include <QPainter>
#include <QPainterPath>
#include <QLineF>
#include <QtMath>
#include <QJsonArray>
#include <QJsonObject>

PolylineShape::PolylineShape() : PolylineShape(QPointF()) {}

// Вспомогательная функция пересечения прямых
static bool intersectLines(const QPointF &p1, const QPointF &d1,
                           const QPointF &p2, const QPointF &d2,
                           QPointF &result)
{
    qreal det = d1.x() * d2.y() - d1.y() * d2.x();
    if (qFuzzyIsNull(det)) return false;
    QPointF v = p2 - p1;
    qreal t = (v.x() * d2.y() - v.y() * d2.x()) / det;
    result = p1 + t * d1;
    return true;
}

// Определение ориентации многоугольника (true – по часовой стрелке)
static bool isClockwise(const QVector<QPointF> &pts)
{
    qreal sum = 0;
    int n = pts.size();
    for (int i = 0; i < n; ++i) {
        int j = (i + 1) % n;
        sum += (pts[j].x() - pts[i].x()) * (pts[j].y() + pts[i].y());
    }
    return sum < 0;
}

/*PolylineShape::PolylineShape(const QPointF &startPoint)
    : m_closed(false)
{
    m_anchorPoint = startPoint;
    m_points.append(startPoint);
    updateRelativePoints();

    edgeColors.fill(Qt::black, 1);
    edgeWidths.fill(2, 1);
    fill = false;
    fillColor = Qt::white;
    m_name = "Ломаная";
}*/

PolylineShape::PolylineShape(const QPointF &startPoint)
    : m_closed(false)
{
    m_anchorPoint = startPoint;
    m_points.append(startPoint);
    updateRelativePoints();
    edgeColors.fill(Qt::black, 1);
    edgeWidths.fill(2, 1);
    fill = false;
    fillColor = Qt::white;
    m_name = "Ломаная";
}

void PolylineShape::addPoint(const QPointF &point)
{
    prepareGeometryChange();
    m_points.append(point);
    int sides = m_points.size() - 1;
    edgeColors.resize(sides);
    edgeWidths.resize(sides);
    edgeColors[sides-1] = Qt::black;
    edgeWidths[sides-1] = 2;
    updateRelativePoints();
    update();
}

void PolylineShape::closePolyline()
{
    if (m_closed || m_points.size() < 3) return;
    m_closed = true;
    // Не изменяем размеры edgeColors/edgeWidths — они уже соответствуют количеству отрезков (n-1)
    // При рисовании замкнутой ломаной будем дорисовывать недостающий отрезок отдельно
    update();
}

QRectF PolylineShape::boundingRect() const
{
    if (m_points.isEmpty()) return QRectF();

    qreal minX = m_points[0].x();
    qreal minY = m_points[0].y();
    qreal maxX = minX;
    qreal maxY = minY;

    for (const QPointF &p : m_points) {
        if (p.x() < minX) minX = p.x();
        if (p.x() > maxX) maxX = p.x();
        if (p.y() < minY) minY = p.y();
        if (p.y() > maxY) maxY = p.y();
    }

    qreal maxWidth = 0;
    for (int w : edgeWidths) {
        if (w > maxWidth) maxWidth = w;
    }
    qreal extra = maxWidth / 2.0 + 0.5; // запас на сглаживание
    return QRectF(minX - extra, minY - extra,
                  maxX - minX + 2 * extra,
                  maxY - minY + 2 * extra);
}

void PolylineShape::draw(QPainter *painter)
{
    int n = m_points.size();
    if (n < 2) return;

    for (int i = 0; i < n - 1; ++i) {
        QPen pen(edgeColors[i]);
        pen.setWidth(edgeWidths[i]);
        pen.setCapStyle(Qt::RoundCap);
        painter->setPen(pen);
        painter->drawLine(m_points[i], m_points[i+1]);
    }

    if (m_closed && n >= 2) {
        // Рисуем замыкающий отрезок (последняя точка -> первая)
        // Используем цвет и толщину первой стороны (или можно задать отдельно)
        QPen pen(edgeColors[0]);
        pen.setWidth(edgeWidths[0]);
        painter->setPen(pen);
        painter->drawLine(m_points.last(), m_points.first());
    }
}

void PolylineShape::updateRelativePoints()
{
    m_relativePoints.clear();
    for (const QPointF &p : m_points)
        m_relativePoints.append(p - m_anchorPoint);
}

void PolylineShape::save(QTextStream &out) const
{
    out << itemType() << "\n";
    out << m_name << "\n";
    out << m_points.size() << "\n";
    for (const QPointF &p : m_points)
        out << p.x() << " " << p.y() << "\n";
    out << m_anchorPoint.x() << " " << m_anchorPoint.y() << "\n";
    out << (fill ? 1 : 0) << " " << fillColor.name() << "\n";
    out << edgeColors.size() << "\n";
    for (const QColor &c : edgeColors)
        out << c.name() << "\n";
    for (int w : edgeWidths)
        out << w << " ";
    out << "\n";
    out << (m_closed ? 1 : 0) << "\n";
}

void PolylineShape::load(QTextStream &in)
{
    // Имя
    in >> m_name; in.readLine();

    // Количество точек
    int n; in >> n; in.readLine();
    m_points.resize(n);
    for (int i = 0; i < n; ++i) {
        qreal x, y; in >> x >> y;
        m_points[i] = QPointF(x, y);
    }
    in.readLine();

    // Точка привязки
    qreal ax, ay; in >> ax >> ay; in.readLine();
    m_anchorPoint = QPointF(ax, ay);

    // Заливка
    int fillInt; QString fillColorName; in >> fillInt >> fillColorName; in.readLine();
    fill = (fillInt != 0);
    fillColor = QColor(fillColorName);

    // Количество цветов сторон
    int colCount; in >> colCount; in.readLine();
    edgeColors.resize(colCount);
    for (int i = 0; i < colCount; ++i) {
        QString colName; in >> colName;
        edgeColors[i] = QColor(colName);
    }
    in.readLine();

    // Толщины сторон
    edgeWidths.resize(colCount);
    for (int i = 0; i < colCount; ++i) {
        in >> edgeWidths[i];
    }
    in.readLine();

    // Замкнутость
    int closedInt; in >> closedInt; in.readLine();
    m_closed = (closedInt != 0);

    updateRelativePoints();
    update();
}

qreal PolylineShape::sideLength(int index) const
{
    int n = m_points.size();
    if (n < 2 || index < 0 || index >= n) return 0;
    int next = (index + 1) % n; // для замкнутой ломаной
    return QLineF(m_points[index], m_points[next]).length();
}

qreal PolylineShape::vertexAngle(int index) const
{
    int n = m_points.size();
    if (n < 3 || index < 0 || index >= n) return 0;
    int prev = (index - 1 + n) % n;
    int next = (index + 1) % n;
    QPointF v1 = m_points[prev] - m_points[index];
    QPointF v2 = m_points[next] - m_points[index];
    qreal dot = QPointF::dotProduct(v1, v2);
    qreal len1 = std::sqrt(v1.x()*v1.x() + v1.y()*v1.y());
    qreal len2 = std::sqrt(v2.x()*v2.x() + v2.y()*v2.y());
    if (len1 == 0 || len2 == 0) return 0;
    qreal cos = dot / (len1 * len2);
    cos = qBound<qreal>(-1.0, cos, 1.0);
    return std::acos(cos) * 180.0 / M_PI;
}

void PolylineShape::setSideLength(int index, qreal newLength)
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

void PolylineShape::setVertexAngle(int index, qreal newAngle)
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

void PolylineShape::setEdgeWidth(int index, int width)
{
    if (index < 0 || index >= edgeWidths.size()) return;
    if (edgeWidths[index] == width) return;
    // Внешний контур не меняется, поэтому prepareGeometryChange не нужен
    edgeWidths[index] = width;
    update();
}

Shape* PolylineShape::clone(const QPointF &newCenter) const
{
    PolylineShape *p = new PolylineShape(newCenter);
    QPointF offset = newCenter - m_anchorPoint;
    p->m_points.clear();
    for (const QPointF &pt : m_points) {
        p->m_points.append(pt + offset);
    }
    p->m_closed = m_closed;
    p->edgeColors = edgeColors;
    p->edgeWidths = edgeWidths;
    p->fill = fill;
    p->fillColor = fillColor;
    p->updateRelativePoints();
    return p;
}



QJsonObject PolylineShape::toJson() const
{
    QJsonObject obj;
    obj["type"] = itemType();
    obj["name"] = m_name;
    obj["id"] = m_id;
    obj["closed"] = m_closed;     // если есть флаг замкнутости

    // Точки (вершины)
    QJsonArray pointsArr;
    for (const QPointF &p : m_points)
        pointsArr.append(Shape::pointToJson(p));
    obj["points"] = pointsArr;

    // Относительные точки
    QJsonArray relArr;
    for (const QPointF &p : m_relativePoints)
        relArr.append(Shape::pointToJson(p));
    obj["relativePoints"] = relArr;

    // Якорь
    obj["anchorPoint"] = Shape::pointToJson(m_anchorPoint);

    // Заливка (если есть)
    obj["fill"] = fill;
    obj["fillColor"] = fillColor.name();

    // Цвета отрезков
    QJsonArray colorsArr;
    for (const QColor &c : edgeColors)
        colorsArr.append(c.name());
    obj["edgeColors"] = colorsArr;

    // Толщины отрезков
    QJsonArray widthsArr;
    for (int w : edgeWidths)
        widthsArr.append(w);
    obj["edgeWidths"] = widthsArr;

    return obj;
}

void PolylineShape::fromJson(const QJsonObject &obj)
{
    m_name = obj["name"].toString();
    m_id = obj["id"].toInt();
    m_closed = obj["closed"].toBool();

    // Точки
    QJsonArray pointsArr = obj["points"].toArray();
    m_points.clear();
    for (const QJsonValue &v : pointsArr)
        m_points.append(Shape::jsonToPoint(v.toArray()));

    // Относительные точки
    QJsonArray relArr = obj["relativePoints"].toArray();
    m_relativePoints.clear();
    for (const QJsonValue &v : relArr)
        m_relativePoints.append(Shape::jsonToPoint(v.toArray()));

    // Якорь
    m_anchorPoint = Shape::jsonToPoint(obj["anchorPoint"].toArray());

    // Заливка
    fill = obj["fill"].toBool();
    fillColor = QColor(obj["fillColor"].toString());

    // Цвета отрезков
    edgeColors.clear();
    QJsonArray colorsArr = obj["edgeColors"].toArray();
    for (const QJsonValue &v : colorsArr)
        edgeColors.append(QColor(v.toString()));

    // Толщины отрезков
    edgeWidths.clear();
    QJsonArray widthsArr = obj["edgeWidths"].toArray();
    for (const QJsonValue &v : widthsArr)
        edgeWidths.append(v.toInt());

    updateRelativePoints();
    update();
}

