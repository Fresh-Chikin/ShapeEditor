#include "polygonshape.h"
#include <QPainter>
#include <QLineF>
#include <QtMath>
#include <QTextStream>
#include <QDebug>

// ---------- Конструкторы ----------
PolygonShape::PolygonShape()
    : m_sides(4)
{
    m_lengths = {100, 100, 100, 100};
    m_angles = {90, 90, 90, 90};
    m_anchorPoint = QPointF(0,0);
    updateVertices();
    edgeColors.fill(Qt::black, m_sides);
    edgeWidths.fill(2, m_sides);
    fill = false;
    fillColor = Qt::white;
    m_name = "Многоугольник";
    updateRelativePoints();
}

PolygonShape::PolygonShape(const QPointF &center, const QVector<QPointF> &vertices)
{
    m_sides = vertices.size();
    m_vertices = vertices;
    m_anchorPoint = center;
    m_lengths.resize(m_sides);
    m_angles.resize(m_sides);
    computeParametersFromVertices();
    edgeColors.fill(Qt::black, m_sides);
    edgeWidths.fill(2, m_sides);
    fill = false;
    fillColor = Qt::white;
    m_name = "Многоугольник";
    updateRelativePoints();
}

// ---------- Пересчёт вершин из параметров ----------
void PolygonShape::updateVertices()
{
    if (m_sides < 3) return;

    QVector<QPointF> verts(m_sides);
    verts[0] = QPointF(0,0);
    qreal currentAngle = 0; // направление первой стороны (вправо)
    for (int i = 0; i < m_sides; ++i) {
        int next = (i + 1) % m_sides;
        qreal rad = currentAngle * M_PI / 180.0;
        QPointF nextPoint = verts[i] + QPointF(m_lengths[i] * qCos(rad), m_lengths[i] * qSin(rad));
        if (next != 0) {
            verts[next] = nextPoint;
        }
        // Поворачиваем направление на внешний угол (180 - внутренний угол)
        currentAngle += (180 - m_angles[next]);
    }
    // Центрируем фигуру относительно якоря
    QPointF center(0,0);
    for (const QPointF &p : verts) center += p;
    center /= m_sides;
    QPointF shift = m_anchorPoint - center;
    for (QPointF &p : verts) p += shift;
    m_vertices = verts;
    updateRelativePoints();
}

// ---------- Вычисление параметров из вершин ----------
void PolygonShape::computeParametersFromVertices()
{
    m_sides = m_vertices.size();
    m_lengths.resize(m_sides);
    m_angles.resize(m_sides);
    for (int i = 0; i < m_sides; ++i) {
        int prev = (i - 1 + m_sides) % m_sides;
        int next = (i + 1) % m_sides;
        QPointF a = m_vertices[prev];
        QPointF b = m_vertices[i];
        QPointF c = m_vertices[next];
        m_lengths[i] = QLineF(b, c).length();
        QPointF ba = a - b;
        QPointF bc = c - b;
        qreal dot = QPointF::dotProduct(ba, bc);
        qreal len1 = ba.x()*ba.x() + ba.y()*ba.y();
        qreal len2 = bc.x()*bc.x() + bc.y()*bc.y();
        if (len1 == 0 || len2 == 0) m_angles[i] = 0;
        else {
            qreal cos = dot / (qSqrt(len1) * qSqrt(len2));
            cos = qBound<qreal>(-1.0, cos, 1.0);
            m_angles[i] = qRadiansToDegrees(qAcos(cos));
        }
    }
}

// ---------- Методы доступа к параметрам ----------
qreal PolygonShape::sideLength(int index) const
{
    if (index < 0 || index >= m_sides) return 0;
    return m_lengths[index];
}

qreal PolygonShape::vertexAngle(int index) const
{
    if (index < 0 || index >= m_sides) return 0;
    return m_angles[index];
}

void PolygonShape::setSideLength(int index, qreal newLength)
{
    if (index < 0 || index >= m_sides) return;
    if (qFuzzyCompare(m_lengths[index], newLength)) return;
    m_lengths[index] = newLength;
    updateVertices();
    update();
}

void PolygonShape::setVertexAngle(int index, qreal newAngle)
{
    
    if (index < 0 || index >= m_sides) return;
    newAngle = qBound<qreal>(0.1, newAngle, 179.9);
    if (qFuzzyCompare(m_angles[index], newAngle)) return;
    m_angles[index] = newAngle;
    updateVertices();
    update();
}

void PolygonShape::setEdgeWidth(int index, int width)
{
    if (index < 0 || index >= edgeWidths.size()) return;
    if (edgeWidths[index] == width) return;
    edgeWidths[index] = width;
    update();
}

// ---------- Геометрические операции ----------
void PolygonShape::moveBy(qreal dx, qreal dy)
{
    prepareGeometryChange();
    for (QPointF &p : m_vertices) p += QPointF(dx, dy);
    m_anchorPoint += QPointF(dx, dy);
    updateRelativePoints();
    update();
}

void PolygonShape::moveAnchor(const QPointF &newAnchor)
{
    QPointF delta = newAnchor - m_anchorPoint;
    moveBy(delta.x(), delta.y());
}

bool PolygonShape::hitTest(const QPointF &point) const
{
    // Простая проверка: попадание в boundingRect (можно улучшить)
    return boundingRect().contains(point);
}

int PolygonShape::hitTestVertex(const QPointF &point) const
{
    for (int i = 0; i < m_vertices.size(); ++i) {
        QRectF handleRect(m_vertices[i].x() - HANDLE_SIZE/2,
                          m_vertices[i].y() - HANDLE_SIZE/2,
                          HANDLE_SIZE, HANDLE_SIZE);
        if (handleRect.contains(point))
            return i;
    }
    return -1;
}

bool PolygonShape::hitTestAnchor(const QPointF &point) const
{
    QRectF anchorRect(m_anchorPoint.x() - HANDLE_SIZE/2,
                      m_anchorPoint.y() - HANDLE_SIZE/2,
                      HANDLE_SIZE, HANDLE_SIZE);
    return anchorRect.contains(point);
}

// ---------- Bounding rect ----------
QRectF PolygonShape::boundingRect() const
{
    if (m_vertices.isEmpty()) return QRectF();
    qreal minX = m_vertices[0].x(), minY = m_vertices[0].y();
    qreal maxX = minX, maxY = minY;
    for (const QPointF &p : m_vertices) {
        if (p.x() < minX) minX = p.x();
        if (p.x() > maxX) maxX = p.x();
        if (p.y() < minY) minY = p.y();
        if (p.y() > maxY) maxY = p.y();
    }
    // Учитываем максимальную толщину линии
    qreal maxWidth = 0;
    for (int w : edgeWidths) if (w > maxWidth) maxWidth = w;
    qreal extra = maxWidth / 2.0 + 0.5;
    return QRectF(minX - extra, minY - extra,
                  maxX - minX + 2*extra,
                  maxY - minY + 2*extra);
}

// ---------- Отрисовка ----------
void PolygonShape::drawResizeHandles(QPainter *painter) const
{
    painter->setBrush(Qt::white);
    painter->setPen(QPen(Qt::black, 1));
    for (const QPointF &p : m_vertices) {
        painter->drawRect(QRectF(p.x() - HANDLE_SIZE/2, p.y() - HANDLE_SIZE/2,
                                 HANDLE_SIZE, HANDLE_SIZE));
    }
}

void PolygonShape::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    Q_UNUSED(option);
    Q_UNUSED(widget);
    draw(painter);
    if (isSelected()) {
        drawResizeHandles(painter);
        drawAnchorHandle(painter);
    }
}

void PolygonShape::draw(QPainter *painter)
{
    int n = m_vertices.size();
    if (n < 2) return;

    // Заливка
    if (fill) {
        QPainterPath path;
        path.addPolygon(QPolygonF(m_vertices));
        painter->fillPath(path, QBrush(fillColor));
    }

    // Вспомогательная функция пересечения прямых
    auto intersectLines = [](const QPointF &p1, const QPointF &d1,
                             const QPointF &p2, const QPointF &d2,
                             QPointF &result) -> bool {
        qreal det = d1.x() * d2.y() - d1.y() * d2.x();
        if (qFuzzyIsNull(det)) return false;
        QPointF v = p2 - p1;
        qreal t = (v.x() * d2.y() - v.y() * d2.x()) / det;
        result = p1 + t * d1;
        return true;
    };

    QVector<QPointF> innerPoints(n);
    for (int i = 0; i < n; ++i) {
        int prev = (i - 1 + n) % n;
        int next = (i + 1) % n;
        QPointF A = m_vertices[i];
        QPointF B = m_vertices[prev];
        QPointF C = m_vertices[next];
        QPointF dirPrev = A - B;
        QPointF dirCurr = C - A;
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
        quad << m_vertices[i] << m_vertices[next] << innerPoints[next] << innerPoints[i];
        painter->setBrush(QBrush(edgeColors[i]));
        painter->setPen(Qt::NoPen);
        painter->drawPolygon(quad);
    }
}

// ---------- updateRelativePoints ----------
void PolygonShape::updateRelativePoints()
{
     qDebug() << "updateRelativePoints: vertices size =" << m_vertices.size();
    m_relativePoints.clear();
    for (const QPointF &p : m_vertices)
        m_relativePoints.append(p - m_anchorPoint);
}

// ---------- Сохранение / загрузка ----------
void PolygonShape::save(QTextStream &out) const
{
    out << itemType() << "\n";
    
    out << m_name << "\n";
    out << m_sides << "\n";
    for (int i = 0; i < m_sides; ++i)
        out << m_lengths[i] << (i < m_sides-1 ? " " : "\n");
    for (int i = 0; i < m_sides; ++i)
        out << m_angles[i] << (i < m_sides-1 ? " " : "\n");
    out << m_anchorPoint.x() << " " << m_anchorPoint.y() << "\n";
    out << (fill ? 1 : 0) << " " << fillColor.name() << "\n";
    out << edgeColors.size() << "\n";
    for (const QColor &c : edgeColors)
        out << c.name() << "\n";
    for (int i = 0; i < edgeWidths.size(); ++i)
        out << edgeWidths[i] << (i < edgeWidths.size()-1 ? " " : "\n");
}

void PolygonShape::load(QTextStream &in)
{
    
    in >> m_name; in.readLine();
    in >> m_sides; in.readLine();
    m_lengths.resize(m_sides);
    for (int i = 0; i < m_sides; ++i)
        in >> m_lengths[i];
    in.readLine();
    m_angles.resize(m_sides);
    for (int i = 0; i < m_sides; ++i)
        in >> m_angles[i];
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
    in.readLine(); // пропустить возможную пустую строку
    edgeWidths.resize(colCount);
    for (int i = 0; i < colCount; ++i) {
        in >> edgeWidths[i];
    }
    in.readLine();
    updateVertices();
    update();
}

// ---------- Клонирование ----------
Shape* PolygonShape::clone(const QPointF &newCenter) const
{
    PolygonShape *p = new PolygonShape();
    p->m_sides = m_sides;
    p->m_lengths = m_lengths;
    p->m_angles = m_angles;
    p->m_anchorPoint = newCenter;
    p->edgeColors = edgeColors;
    p->edgeWidths = edgeWidths;
    p->fill = fill;
    p->fillColor = fillColor;
    p->updateVertices();
    p->updateRelativePoints();
    return p;
}

Shape::Handle PolygonShape::hitTestHandle(const QPointF &point) const
{
    QRectF rect = boundingRect();
    qreal handleSize = HANDLE_SIZE;
    if (QRectF(rect.topLeft() - QPointF(handleSize/2, handleSize/2), QSizeF(handleSize, handleSize)).contains(point))
        return HandleTopLeft;
    if (QRectF(rect.topRight() - QPointF(handleSize/2, handleSize/2), QSizeF(handleSize, handleSize)).contains(point))
        return HandleTopRight;
    if (QRectF(rect.bottomRight() - QPointF(handleSize/2, handleSize/2), QSizeF(handleSize, handleSize)).contains(point))
        return HandleBottomRight;
    if (QRectF(rect.bottomLeft() - QPointF(handleSize/2, handleSize/2), QSizeF(handleSize, handleSize)).contains(point))
        return HandleBottomLeft;
    return HandleNone;
}

void PolygonShape::moveVertex(int index, const QPointF &newPos)
{
    if (index < 0 || index >= m_sides) return;
    // Перемещаем вершину – нужно пересчитать параметры
    m_vertices[index] = newPos;
    computeParametersFromVertices();
    updateVertices(); // пересчитаем всё заново
    update();
}

void PolygonShape::scaleBySide(Handle side, const QPointF &from, const QPointF &to, bool keepProportion)
{
    Q_UNUSED(from);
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

    // Масштабируем вершины относительно центра
    for (QPointF &p : m_vertices) {
        p = center + QPointF((p.x() - center.x()) * sx, (p.y() - center.y()) * sy);
    }
    m_anchorPoint = center + QPointF((m_anchorPoint.x() - center.x()) * sx,
                                     (m_anchorPoint.y() - center.y()) * sy);
    // Пересчитываем параметры из новых вершин
    computeParametersFromVertices();
    updateRelativePoints();
    update();
}

QPointF PolygonShape::center() const {
    if (m_vertices.isEmpty()) return QPointF();
    QPointF sum;
    for (const QPointF &p : m_vertices) {
        sum += p;
    }
    return sum / m_vertices.size();
}
