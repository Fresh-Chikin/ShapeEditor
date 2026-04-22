#include "polygonshape.h"
#include <QPainter>
#include <QPainterPath>
#include <QLineF>
#include <QtMath>
#include <QTextStream>
#include <QDebug>

// ========== Конструкторы ==========
PolygonShape::PolygonShape()
    : m_closed(true)
{
    qDebug() << "PolygonShape constructor called";
    m_points = {QPointF(0,0), QPointF(100,0), QPointF(100,100), QPointF(0,100)};
    m_anchorPoint = QPointF(50,50);
    updateRelativePoints();
    edgeColors.fill(Qt::black, m_points.size());
    edgeWidths.fill(2, m_points.size());
    fill = false;
    fillColor = Qt::white;
    m_name = "Многоугольник";
}

PolygonShape::PolygonShape(const QPointF &center, const QVector<QPointF> &vertices)
    : m_closed(true)
{
    qDebug() << "PolygonShape constructor called";
    m_anchorPoint = center;
    m_points = vertices;
    updateRelativePoints();
    edgeColors.fill(Qt::black, m_points.size());
    edgeWidths.fill(2, m_points.size());
    fill = false;
    fillColor = Qt::white;
    m_name = "Многоугольник";
}

PolygonShape::PolygonShape(const QPointF &startPoint)
    : m_closed(false)
{
    qDebug() << "PolygonShape constructor called";
    m_points.append(startPoint);
    m_anchorPoint = startPoint;
    updateRelativePoints();
    edgeColors.fill(Qt::black, 1);
    edgeWidths.fill(2, 1);
    fill = false;
    fillColor = Qt::white;
    m_name = "Ломаная";
}

// ========== Методы для ломаной ==========
void PolygonShape::addPoint(const QPointF &point)
{
    if (m_closed) return;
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

void PolygonShape::closePolyline()
{
    if (m_closed || m_points.size() < 3) return;
    m_closed = true;
    int sides = m_points.size();
    edgeColors.resize(sides);
    edgeWidths.resize(sides);
    edgeColors[sides-1] = Qt::black;
    edgeWidths[sides-1] = 2;
    update();
}

// ========== Базовые операции ==========
void PolygonShape::moveBy(qreal dx, qreal dy)
{
    prepareGeometryChange();
    for (QPointF &p : m_points) p += QPointF(dx, dy);
    m_anchorPoint += QPointF(dx, dy);
    updateRelativePoints();
    update();
}

void PolygonShape::moveAnchor(const QPointF &newAnchor)
{
    QPointF delta = newAnchor - m_anchorPoint;
    moveBy(delta.x(), delta.y());
}

void PolygonShape::moveVertex(int index, const QPointF &newPos)
{
    if (index < 0 || index >= m_points.size()) return;
    prepareGeometryChange();
    m_points[index] = newPos;
    updateRelativePoints();
    update();
}

void PolygonShape::updateRelativePoints()
{
    qDebug() << "updateRelativePoints: m_points.size() =" << m_points.size();
    m_relativePoints.clear();
    for (const QPointF &p : m_points)
        m_relativePoints.append(p - m_anchorPoint);
}

// ========== Проверки попадания ==========
bool PolygonShape::hitTest(const QPointF &point) const
{
    return boundingRect().contains(point);
}

int PolygonShape::hitTestVertex(const QPointF &point) const
{
    for (int i = 0; i < m_points.size(); ++i) {
        QRectF r(m_points[i].x() - HANDLE_SIZE/2, m_points[i].y() - HANDLE_SIZE/2,
                 HANDLE_SIZE, HANDLE_SIZE);
        if (r.contains(point)) return i;
    }
    return -1;
}

bool PolygonShape::hitTestAnchor(const QPointF &point) const
{
    QRectF r(m_anchorPoint.x() - HANDLE_SIZE/2, m_anchorPoint.y() - HANDLE_SIZE/2,
             HANDLE_SIZE, HANDLE_SIZE);
    return r.contains(point);
}

Shape::Handle PolygonShape::hitTestHandle(const QPointF &point) const
{
    QRectF rect = boundingRect();
    qreal hs = HANDLE_SIZE;
    if (QRectF(rect.topLeft() - QPointF(hs/2, hs/2), QSizeF(hs, hs)).contains(point)) return HandleTopLeft;
    if (QRectF(rect.topRight() - QPointF(hs/2, hs/2), QSizeF(hs, hs)).contains(point)) return HandleTopRight;
    if (QRectF(rect.bottomRight() - QPointF(hs/2, hs/2), QSizeF(hs, hs)).contains(point)) return HandleBottomRight;
    if (QRectF(rect.bottomLeft() - QPointF(hs/2, hs/2), QSizeF(hs, hs)).contains(point)) return HandleBottomLeft;
    return HandleNone;
}

// ========== BoundingRect ==========
QRectF PolygonShape::boundingRect() const
{
    qDebug() << "boundingRect called, m_points.size() =" << m_points.size()
             << "edgeColors.size() =" << edgeColors.size()
             << "edgeWidths.size() =" << edgeWidths.size();

// Принудительная синхронизация
    if (edgeColors.size() != m_points.size()) {
        const_cast<PolygonShape*>(this)->edgeColors.resize(m_points.size());
        const_cast<PolygonShape*>(this)->edgeColors.fill(Qt::black);
        const_cast<PolygonShape*>(this)->edgeWidths.resize(m_points.size());
        const_cast<PolygonShape*>(this)->edgeWidths.fill(2);
    }

    if (m_points.isEmpty()) return QRectF();
    qreal minX = m_points[0].x(), minY = m_points[0].y();
    qreal maxX = minX, maxY = minY;
    for (const QPointF &p : m_points) {
        if (p.x() < minX) minX = p.x();
        if (p.x() > maxX) maxX = p.x();
        if (p.y() < minY) minY = p.y();
        if (p.y() > maxY) maxY = p.y();
    }
    qreal maxWidth = 0;
    for (int w : edgeWidths) if (w > maxWidth) maxWidth = w;
    qreal extra = maxWidth / 2.0 + 0.5;
    return QRectF(minX - extra, minY - extra,
                  maxX - minX + 2*extra,
                  maxY - minY + 2*extra);
}

// ========== Отрисовка ==========
void PolygonShape::drawResizeHandles(QPainter *painter) const
{
    painter->setBrush(Qt::white);
    painter->setPen(QPen(Qt::black, 1));
    for (const QPointF &p : m_points) {
        painter->drawRect(QRectF(p.x() - HANDLE_SIZE/2, p.y() - HANDLE_SIZE/2,
                                 HANDLE_SIZE, HANDLE_SIZE));
    }
}

void PolygonShape::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{

        qDebug() << "paint called, m_points.size() =" << m_points.size()
             << "edgeColors.size() =" << edgeColors.size()
             << "edgeWidths.size() =" << edgeWidths.size();

    if (edgeColors.size() != m_points.size()) {
        edgeColors.resize(m_points.size());
        edgeColors.fill(Qt::black);
        edgeWidths.resize(m_points.size());
        edgeWidths.fill(2);
    }

    Q_UNUSED(option); Q_UNUSED(widget);
    draw(painter);
    if (isSelected()) {
        drawResizeHandles(painter);
        drawAnchorHandle(painter);
    }
}

void PolygonShape::draw(QPainter *painter)
{
    
    
    int n = m_points.size();
    if (n < 2) return;

if (edgeColors.size() != n) {
    edgeColors.resize(n);
    edgeColors.fill(Qt::black);
}
if (edgeWidths.size() != n) {
    edgeWidths.resize(n);
    edgeWidths.fill(2);
}

    qDebug() << "draw: n =" << n << "edgeColors.size() =" << edgeColors.size() << "edgeWidths.size() =" << edgeWidths.size();
for (int i = 0; i < n; ++i) {
    qDebug() << "  i=" << i << "edgeColors[i] =" << edgeColors[i].name() << "edgeWidths[i] =" << edgeWidths[i];
}

    

    // Заливка (только для замкнутых фигур)
    if (fill && m_closed) {
        QPainterPath path;
        path.addPolygon(QPolygonF(m_points));
        painter->fillPath(path, QBrush(fillColor));
    }

    // Вспомогательная функция пересечения прямых
    auto intersectLines = [](const QPointF &p1, const QPointF &d1,
                             const QPointF &p2, const QPointF &d2,
                             QPointF &res) -> bool {
        qreal det = d1.x()*d2.y() - d1.y()*d2.x();
        if (qFuzzyIsNull(det)) return false;
        QPointF v = p2 - p1;
        qreal t = (v.x()*d2.y() - v.y()*d2.x()) / det;
        res = p1 + t * d1;
        return true;
    };


    if (edgeColors.size() < n || edgeWidths.size() < n) {
    qWarning() << "Size mismatch after sync!";
    return;
}

    QVector<QPointF> innerPoints(n);
    for (int i = 0; i < n; ++i) {
        int prev = (i - 1 + n) % n;
        int next = (i + 1) % n;

        // Дополнительная защита от выхода за пределы (хотя по логике не должно)
        if (prev >= edgeWidths.size() || i >= edgeWidths.size()) {
            qWarning() << "Index out of range in draw()";
            continue;
        }

        QPointF A = m_points[i], B = m_points[prev], C = m_points[next];
        QPointF dirPrev = A - B, dirCurr = C - A;
        qreal lenPrev = std::sqrt(dirPrev.x()*dirPrev.x() + dirPrev.y()*dirPrev.y());
        qreal lenCurr = std::sqrt(dirCurr.x()*dirCurr.x() + dirCurr.y()*dirCurr.y());
        if (lenPrev > 0) dirPrev /= lenPrev;
        if (lenCurr > 0) dirCurr /= lenCurr;
        QPointF normPrev(-dirPrev.y(), dirPrev.x());
        QPointF normCurr(-dirCurr.y(), dirCurr.x());
        qreal halfPrev = edgeWidths[prev] / 2.0;
        qreal halfCurr = edgeWidths[i] / 2.0;
        QPointF innerPrev = A + normPrev * halfPrev;
        QPointF innerCurr = A + normCurr * halfCurr;
        QPointF intersect;
        if (intersectLines(innerPrev, dirPrev, innerCurr, dirCurr, intersect))
            innerPoints[i] = intersect;
        else
            innerPoints[i] = (innerPrev + innerCurr) / 2.0;
    }

    for (int i = 0; i < n; ++i) {
        int next = (i + 1) % n;
        QPolygonF quad;
        quad << m_points[i] << m_points[next] << innerPoints[next] << innerPoints[i];
        painter->setBrush(QBrush(edgeColors[i]));
        painter->setPen(Qt::NoPen);
        painter->drawPolygon(quad);
    }
}


// ========== Длины и углы ==========
qreal PolygonShape::sideLength(int index) const
{
    if (!m_closed) {
        if (index < 0 || index >= m_points.size() - 1) return 0;
        return QLineF(m_points[index], m_points[index+1]).length();
    } else {
        int n = m_points.size();
        if (n < 2 || index < 0 || index >= n) return 0;
        int next = (index + 1) % n;
        return QLineF(m_points[index], m_points[next]).length();
    }
}

qreal PolygonShape::vertexAngle(int index) const
{
    if (!m_closed || m_points.size() < 3) return 0;
    int n = m_points.size();
    if (index < 0 || index >= n) return 0;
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

void PolygonShape::setSideLength(int index, qreal newLength)
{
    int n = m_points.size();
    if (n < 2) return;
    int next;
    if (!m_closed) {
        if (index < 0 || index >= n-1) return;
        next = index + 1;
    } else {
        if (index < 0 || index >= n) return;
        next = (index + 1) % n;
    }
    // Проверка, что индексы в пределах векторов
    if (next >= edgeWidths.size() || index >= edgeWidths.size()) {
        qWarning() << "Index out of range in setSideLength";
        return;
    }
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
    if (!m_closed || m_points.size() < 3) return;
    int n = m_points.size();
    if (index < 0 || index >= n) return;
    int prev = (index - 1 + n) % n;
    int next = (index + 1) % n;
    // Проверка индексов
    if (prev >= edgeWidths.size() || index >= edgeWidths.size() || next >= edgeWidths.size()) {
        qWarning() << "Index out of range in setVertexAngle";
        return;
    }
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

void PolygonShape::setEdgeWidth(int index, int width)
{
    if (index < 0 || index >= edgeWidths.size()) return;
    if (edgeWidths[index] == width) return;
    prepareGeometryChange();
    edgeWidths[index] = width;
    update();
}

// ========== Сохранение/загрузка ==========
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
    out << (m_closed ? 1 : 0) << "\n";
}

void PolygonShape::load(QTextStream &in)
{
    in >> m_name; in.readLine();
    int n; in >> n; in.readLine();
    m_points.resize(n);
    for (int i = 0; i < n; ++i) {
        qreal x, y; in >> x >> y;
        m_points[i] = QPointF(x, y);
    }
    in.readLine();
    qreal ax, ay; in >> ax >> ay; in.readLine();
    m_anchorPoint = QPointF(ax, ay);
    int fillInt; QString fillColorName; in >> fillInt >> fillColorName; in.readLine();
    fill = (fillInt != 0);
    fillColor = QColor(fillColorName);
    int colCount; in >> colCount; in.readLine();
    edgeColors.resize(colCount);
    for (int i = 0; i < colCount; ++i) {
        QString colName; in >> colName;
        edgeColors[i] = QColor(colName);
    }
    in.readLine();
    edgeWidths.resize(colCount);
    for (int i = 0; i < colCount; ++i) {
        in >> edgeWidths[i];
    }
    in.readLine();
    int closedInt; in >> closedInt; in.readLine();
    m_closed = (closedInt != 0);
    updateRelativePoints();
    update();
}

// ========== Клонирование ==========
Shape* PolygonShape::clone(const QPointF &newCenter) const
{
    if (m_points.isEmpty()) {
    qWarning() << "clone: m_points is empty!";
    return nullptr;
}
    PolygonShape *p = new PolygonShape();
    p->m_points = m_points;
    QPointF offset = newCenter - m_anchorPoint;
    for (QPointF &pt : p->m_points) pt += offset;
    p->m_anchorPoint = newCenter;
    p->m_closed = m_closed;
    p->edgeColors = edgeColors;
    p->edgeWidths = edgeWidths;
    p->fill = fill;
    p->fillColor = fillColor;
    p->m_name = m_name;
    p->updateRelativePoints();
    return p;
}

// ========== Центр фигуры ==========
QPointF PolygonShape::center() const
{
    if (m_points.isEmpty()) return QPointF();
    QPointF sum;
    for (const QPointF &p : m_points) sum += p;
    return sum / m_points.size();
}

// ========== Масштабирование (заглушка) ==========
void PolygonShape::scaleBySide(Handle /*side*/, const QPointF &/*from*/, const QPointF &/*to*/, bool /*keepProportion*/)
{
    // Не реализовано
}