#include "polygonshape.h"
#include <QPainter>
#include <QPolygonF>
#include <QPainterPath>
#include <QtMath>
#include <QLineF>
#include <QPolygonF>
#include <QLineF>
#include <QtMath>
#include <QTextStream>
#include <QColor>
#include <QDebug>
#include <QJsonArray>
#include <QJsonObject>

void PolygonShape::setPolygon(const QPointF &center, const QVector<QPointF> &localVerts)
{
    // Вызываем базовую реализацию для заполнения m_points и относительных точек
    Shape::setPolygon(center, localVerts);
    // Инициализируем цвета и толщины сторон
    int sides = localVerts.size();
    edgeColors.fill(Qt::black, sides);
    edgeWidths.fill(2, sides);
    // Задаём имя по умолчанию, если ещё не задано
    if (m_name.isEmpty())
        m_name = "Многоугольник";
    update(); // перерисовка
}

qreal PolygonShape::sideLength(int index) const
{
    int n = m_points.size();
    if (n < 2 || index < 0 || index >= n) return 0;
    int next = (index + 1) % n;
    return QLineF(m_points[index], m_points[next]).length();
}

void PolygonShape::save(QTextStream &out) const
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
    out << m_relativePoints.size() << "\n";
    for (const QPointF &p : m_relativePoints)
        out << p.x() << " " << p.y() << "\n";
}

void PolygonShape::load(QTextStream &in)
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

    // Количество относительных точек
    int relCount; in >> relCount; in.readLine();
    m_relativePoints.resize(relCount);
    for (int i = 0; i < relCount; ++i) {
        qreal x, y; in >> x >> y;
        m_relativePoints[i] = QPointF(x, y);
    }
    in.readLine();

    updateRelativePoints();
    update();
}

qreal PolygonShape::vertexAngle(int index) const
{
    int n = m_points.size();
    if (n < 3) return 0;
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
    qreal angle = std::acos(cos) * 180.0 / M_PI; // в градусах
    return angle;
}

void PolygonShape::setSideLength(int index, qreal newLength)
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

void PolygonShape::setVertexAngle(int index, qreal newAngle)
{
    int n = m_points.size();
    if (n < 3 || index < 0 || index >= n) return;
    int prev = (index - 1 + n) % n;
    int next = (index + 1) % n;
    QLineF line1(m_points[prev], m_points[index]);
    QLineF line2(m_points[index], m_points[next]);
    qreal currentAngle = line1.angleTo(line2);
    if (qFuzzyCompare(currentAngle, newAngle)) return;
    // Поворачиваем линию line2 вокруг точки index на разницу углов
    qreal delta = newAngle - currentAngle;
    QLineF rotated = line2;
    rotated.setAngle(rotated.angle() + delta);
    QPointF newNext = rotated.p2();
    prepareGeometryChange();
    m_points[next] = newNext;
    updateRelativePoints();
    update();
}

// Возвращает единичную нормаль, повёрнутую на 90° влево (против часовой стрелки)
static QPointF leftNormal(const QPointF &v)
{
    qreal len = qSqrt(v.x()*v.x() + v.y()*v.y());
    if (qFuzzyIsNull(len)) return QPointF();
    return QPointF(-v.y() / len, v.x() / len);
}

// Находит точку пересечения двух прямых: p1 + t * d1  и  p2 + u * d2
static bool intersectLines(const QPointF &p1, const QPointF &d1,
                           const QPointF &p2, const QPointF &d2,
                           QPointF &result)
{
    qreal det = d1.x() * d2.y() - d1.y() * d2.x();
    if (qFuzzyIsNull(det)) return false; // параллельны

    QPointF v = p2 - p1;
    qreal t = (v.x() * d2.y() - v.y() * d2.x()) / det;
    result = p1 + t * d1;
    return true;
}

PolygonShape::PolygonShape(const QPointF &center, const QVector<QPointF> &vertices)
{
    m_anchorPoint = center;

    // Преобразуем локальные координаты в абсолютные
    m_points.resize(vertices.size());
    for (int i = 0; i < vertices.size(); ++i) {
        m_points[i] = center + vertices[i];
    }

    updateRelativePoints();

    // Инициализация цветов и толщин по умолчанию
    edgeColors.fill(Qt::black, vertices.size());
    edgeWidths.fill(2, vertices.size());
    fill = false;
    fillColor = Qt::white;
    m_name = "Многоугольник";
}

PolygonShape::PolygonShape() : PolygonShape(QPointF(), QVector<QPointF>()) {}

/*
void PolygonShape::draw(QPainter *painter)
{
    int n = m_points.size();
    if (n < 3) return; // нужен хотя бы треугольник

    // Сначала заливка (если включена)
    if (fill) {
        QPainterPath path;
        path.addPolygon(QPolygonF(m_points));
        painter->fillPath(path, QBrush(fillColor));
    }

    // Векторы для хранения внешних и внутренних угловых точек
    QVector<QPointF> outer(n);
    QVector<QPointF> inner(n);

    // Вычислим для каждой вершины точки пересечения смежных сторон, смещённых на половину толщины
    for (int i = 0; i < n; ++i) {
        int prev = (i - 1 + n) % n;
        int next = (i + 1) % n;

        QPointF p = m_points[i];
        QPointF pPrev = m_points[prev];
        QPointF pNext = m_points[next];

        // Векторы сторон, входящей в i и исходящей из i
        QPointF vIn = p - pPrev;
        QPointF vOut = pNext - p;

        qreal lenIn = QLineF(pPrev, p).length();
        qreal lenOut = QLineF(p, pNext).length();

        if (lenIn < 1e-6 || lenOut < 1e-6) {
            // Вырожденный случай – используем просто смещение по нормали
            outer[i] = p;
            inner[i] = p;
            continue;
        }

        // Единичные векторы направлений
        QPointF dirIn = vIn / lenIn;
        QPointF dirOut = vOut / lenOut;

        // Левые нормали (поворот на 90° против часовой стрелки)
        QPointF normIn(-dirIn.y(), dirIn.x());
        QPointF normOut(-dirOut.y(), dirOut.x());

        // Толщины сторон (индекс стороны – это вершина, из которой она выходит)
        qreal wIn = edgeWidths[prev]; // сторона от prev к i
        qreal wOut = edgeWidths[i];   // сторона от i к next

        // Смещённые точки на внешней и внутренней сторонах
        QPointF outerIn = p + normIn * (wIn / 2);
        QPointF outerOut = p + normOut * (wOut / 2);
        QPointF innerIn = p - normIn * (wIn / 2);
        QPointF innerOut = p - normOut * (wOut / 2);

        // Находим пересечение линий, проходящих через outerIn вдоль dirIn и через outerOut вдоль dirOut
        QPointF intersectOuter;
        QLineF lineOuterIn(outerIn, outerIn + dirIn);
        QLineF lineOuterOut(outerOut, outerOut + dirOut);
        if (lineOuterIn.intersect(lineOuterOut, &intersectOuter) == QLineF::NoIntersection) {
            // Параллельны – берём среднюю точку
            intersectOuter = (outerIn + outerOut) / 2;
        }
        outer[i] = intersectOuter;

        // Аналогично для внутренних
        QPointF intersectInner;
        QLineF lineInnerIn(innerIn, innerIn + dirIn);
        QLineF lineInnerOut(innerOut, innerOut + dirOut);
        if (lineInnerIn.intersect(lineInnerOut, &intersectInner) == QLineF::NoIntersection) {
            intersectInner = (innerIn + innerOut) / 2;
        }
        inner[i] = intersectInner;
    }

    // Теперь рисуем каждый сегмент как четырёхугольник
    for (int i = 0; i < n; ++i) {
        int next = (i + 1) % n;
        QPolygonF poly;
        poly << outer[i] << outer[next] << inner[next] << inner[i];

        painter->setBrush(QBrush(edgeColors[i]));
        painter->setPen(Qt::NoPen);
        painter->drawPolygon(poly);
    }
}
*/
void PolygonShape::scaleBySide(Handle side, const QPointF &from, const QPointF &to, bool keepProportion)
{
    Q_UNUSED(from); // начальная точка не используется в текущей реализации

    QRectF rect = boundingRect();
    QPointF center = rect.center();

    qreal sx = 1.0, sy = 1.0;
    switch (side) {
    case HandleTop:
        sy = (rect.bottom() - to.y()) / rect.height();
        if (keepProportion) sx = sy;
        break;
    case HandleBottom:
        sy = (to.y() - rect.top()) / rect.height();
        if (keepProportion) sx = sy;
        break;
    case HandleLeft:
        sx = (rect.right() - to.x()) / rect.width();
        if (keepProportion) sy = sx;
        break;
    case HandleRight:
        sx = (to.x() - rect.left()) / rect.width();
        if (keepProportion) sy = sx;
        break;
    default:
        return;
    }

    prepareGeometryChange();
    for (QPointF &p : m_points) {
        p = center + QPointF((p.x() - center.x()) * sx, (p.y() - center.y()) * sy);
    }
    m_anchorPoint = center + QPointF((m_anchorPoint.x() - center.x()) * sx,
                                     (m_anchorPoint.y() - center.y()) * sy);
    updateRelativePoints();
    update();
}
/*
QRectF PolygonShape::boundingRect() const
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

    // максимальная толщина среди всех сторон
    qreal maxPenWidth = 17;
    for (int w : edgeWidths) {
        if (w > maxPenWidth) maxPenWidth = w;
    }
    qreal extra = maxPenWidth / 2.0 + 0.5; // запас на сглаживание

    return QRectF(minX - extra, minY - extra,
                  maxX - minX + 2 * extra,
                  maxY - minY + 2 * extra);
}
*/


Shape* PolygonShape::clone(const QPointF &newCenter) const
{
    PolygonShape *p = new PolygonShape(newCenter, m_relativePoints);
    p->edgeColors = edgeColors;          // копируем цвета сторон
    p->edgeWidths = edgeWidths;          // копируем толщины
    p->fill = fill;                      // копируем заливку
    p->fillColor = fillColor;            // копируем цвет заливки
    return p;
}

void PolygonShape::setEdgeWidth(int index, int width)
{
    if (index < 0 || index >= edgeWidths.size()) return;
    if (edgeWidths[index] == width) return;
    prepareGeometryChange();  // Уведомляем сцену об изменении геометрии
    edgeWidths[index] = width;
    update();
}


//////////////////////////////////////

QRectF PolygonShape::boundingRect() const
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

    const qreal extra = 9; // минимальный запас на сглаживание
    return QRectF(minX - extra, minY - extra,
                  maxX - minX + 2 * extra,
                  maxY - minY + 2 * extra);
}

void PolygonShape::draw(QPainter *painter)
{
    int n = m_points.size();
    if (n < 2) return;

    // Заливка всей фигуры (если включена)
    if (fill) {
        QPainterPath path;
        path.addPolygon(QPolygonF(m_points));
        painter->fillPath(path, QBrush(fillColor));
    }

    // Вычисляем внутренние точки для каждой вершины
    QVector<QPointF> innerPoints(n);

    for (int i = 0; i < n; ++i) {
        int prev = (i - 1 + n) % n;
        int next = (i + 1) % n;

        QPointF A = m_points[i];
        QPointF B = m_points[prev]; // предыдущая вершина
        QPointF C = m_points[next]; // следующая вершина

        // Направления сторон (от начала к концу)
        QPointF dirPrev = A - B;
        QPointF dirCurr = C - A;

        qreal lenPrev = std::sqrt(dirPrev.x()*dirPrev.x() + dirPrev.y()*dirPrev.y());
        qreal lenCurr = std::sqrt(dirCurr.x()*dirCurr.x() + dirCurr.y()*dirCurr.y());

        if (lenPrev > 0) dirPrev /= lenPrev;
        if (lenCurr > 0) dirCurr /= lenCurr;

        // Левая нормаль (поворот на +90°), направленная внутрь при обходе против часовой стрелки
        QPointF normPrev(-dirPrev.y(), dirPrev.x());  // левая нормаль
        QPointF normCurr(-dirCurr.y(), dirCurr.x());

        qreal halfPrev = edgeWidths[prev] / 2.0;
        qreal halfCurr = edgeWidths[i] / 2.0;

        // Точки, смещённые внутрь вдоль нормалей
        QPointF innerPrev = A + normPrev * halfPrev;
        QPointF innerCurr = A + normCurr * halfCurr;

        // Находим пересечение линий, идущих через эти точки вдоль направлений сторон
        QPointF intersect;
        if (intersectLines(innerPrev, dirPrev, innerCurr, dirCurr, intersect)) {
            innerPoints[i] = intersect;
        } else {
            // Если стороны параллельны (редкий случай) – берём среднее
            innerPoints[i] = (innerPrev + innerCurr) / 2.0;
        }
    }

    // Рисуем каждую сторону как четырёхугольник
    for (int i = 0; i < n; ++i) {
        int next = (i + 1) % n;
        QPolygonF quad;
        quad << m_points[i] << m_points[next] << innerPoints[next] << innerPoints[i];

        painter->setBrush(QBrush(edgeColors[i]));
        painter->setPen(Qt::NoPen);
        painter->drawPolygon(quad);
    }
}



QJsonObject PolygonShape::toJson() const
{
    QJsonObject obj;
    obj["type"] = itemType();
    obj["name"] = m_name;
    obj["id"] = m_id;

    // Точки
    QJsonArray pointsArr;
    for (const QPointF &p : m_points)
        pointsArr.append(pointToJson(p));
    obj["points"] = pointsArr;

    // Относительные точки
    QJsonArray relArr;
    for (const QPointF &p : m_relativePoints)
        relArr.append(pointToJson(p));
    obj["relativePoints"] = relArr;

    // Якорь
    obj["anchorPoint"] = pointToJson(m_anchorPoint);

    // Заливка
    obj["fill"] = fill;
    obj["fillColor"] = fillColor.name();

    // Цвета сторон
    QJsonArray colorsArr;
    for (const QColor &c : edgeColors)
        colorsArr.append(c.name());
    obj["edgeColors"] = colorsArr;

    // Толщины сторон
    QJsonArray widthsArr;
    for (int w : edgeWidths)
        widthsArr.append(w);
    obj["edgeWidths"] = widthsArr;

    return obj;
}

void PolygonShape::fromJson(const QJsonObject &obj)
{
    m_name = obj["name"].toString();
    m_id = obj["id"].toInt();

    // Точки
    QJsonArray pointsArr = obj["points"].toArray();
    m_points.clear();
    for (const QJsonValue &v : pointsArr)
        m_points.append(jsonToPoint(v.toArray()));

    // Относительные точки
    QJsonArray relArr = obj["relativePoints"].toArray();
    m_relativePoints.clear();
    for (const QJsonValue &v : relArr)
        m_relativePoints.append(jsonToPoint(v.toArray()));

    // Якорь
    m_anchorPoint = jsonToPoint(obj["anchorPoint"].toArray());

    // Заливка
    fill = obj["fill"].toBool();
    fillColor = QColor(obj["fillColor"].toString());

    // Цвета сторон
    edgeColors.clear();
    QJsonArray colorsArr = obj["edgeColors"].toArray();
    for (const QJsonValue &v : colorsArr)
        edgeColors.append(QColor(v.toString()));

    // Толщины сторон
    edgeWidths.clear();
    QJsonArray widthsArr = obj["edgeWidths"].toArray();
    for (const QJsonValue &v : widthsArr)
        edgeWidths.append(v.toInt());

    updateRelativePoints();
    update();
}