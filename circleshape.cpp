#include "circleshape.h"
#include <QPainter>
#include <QLineF>

CircleShape::CircleShape(const QPointF &center, qreal radius)
    : m_radius(radius), m_centerOffset(0, 0)
{
    m_anchorPoint = center;
    edgeColors.fill(Qt::black, 1);
    edgeWidths.fill(2, 1);
    fill = false;
    fillColor = Qt::white;
    // Не вызываем prepareGeometryChange в конструкторе, т.к. объект только создаётся
    updateRelativePoints();
    m_name = "Круг";
}

CircleShape::CircleShape() : CircleShape(QPointF(), 0) {}

void CircleShape::save(QTextStream &out) const
{
    out << itemType() << "\n";
   
    out << m_name << "\n";
    out << m_radius << "\n";
    out << m_centerOffset.x() << " " << m_centerOffset.y() << "\n";
    out << m_anchorPoint.x() << " " << m_anchorPoint.y() << "\n";
    out << (fill ? 1 : 0) << " " << fillColor.name() << "\n";
    out << edgeColors.size() << "\n";
    for (const QColor &c : edgeColors)
        out << c.name() << "\n";
    for (int w : edgeWidths)
        out << w << " ";
    out << "\n";
}

void CircleShape::load(QTextStream &in)
{
    
    // Имя
    in >> m_name; in.readLine();

    // Радиус
    in >> m_radius; in.readLine();

    // Смещение центра
    qreal offX, offY; in >> offX >> offY; in.readLine();
    m_centerOffset = QPointF(offX, offY);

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

    updateRelativePoints();
    update();
}

QRectF CircleShape::boundingRect() const
{ 
    QPointF center = m_anchorPoint + m_centerOffset;
    qreal penWidth = edgeWidths.isEmpty() ? 2.0 : edgeWidths[0];
    penWidth += 17;
    qreal offset = penWidth / 2.0;
    // Левый верхний угол и размер как в C# примере
    qreal left = center.x() - m_radius - offset;
    qreal top = center.y() - m_radius - offset;
    qreal size = 2 * m_radius + penWidth;
    return QRectF(left, top, size, size);
}

void CircleShape::draw(QPainter *painter)
{
    QPointF center = m_anchorPoint + m_centerOffset;
    QPen pen(edgeColors[0]);
    pen.setWidth(edgeWidths[0]);
    painter->setPen(pen);
    painter->setBrush(fill ? QBrush(fillColor) : Qt::NoBrush);
    painter->drawEllipse(center, m_radius, m_radius);
}

bool CircleShape::hitTest(const QPointF &point) const
{
    QPointF center = m_anchorPoint + m_centerOffset;
    qreal dist = QLineF(center, point).length();
    return dist <= m_radius + edgeWidths[0] + 1; // допуск для удобства выделения
}

int CircleShape::hitTestVertex(const QPointF &point) const
{
    QPointF center = m_anchorPoint + m_centerOffset;
    qreal dist = QLineF(center, point).length();
    if (dist <= HANDLE_SIZE) return 0;
    return -1;
}

bool CircleShape::hitTestAnchor(const QPointF &point) const
{
    QRectF anchorRect(m_anchorPoint.x() - HANDLE_SIZE/2,
                      m_anchorPoint.y() - HANDLE_SIZE/2,
                      HANDLE_SIZE, HANDLE_SIZE);
    return anchorRect.contains(point);
}

Shape::Handle CircleShape::hitTestHandle(const QPointF &point) const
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

void CircleShape::moveBy(qreal dx, qreal dy)
{
    prepareGeometryChange();
    m_anchorPoint += QPointF(dx, dy);
    update();
}

void CircleShape::moveAnchor(const QPointF &newAnchor)
{
    QPointF center = m_anchorPoint + m_centerOffset; // старый центр
    prepareGeometryChange();
    m_anchorPoint = newAnchor;
    m_centerOffset = center - newAnchor;
    updateRelativePoints();
    update();
}

void CircleShape::moveVertex(int index, const QPointF &newPos)
{
    if (index != 0) return;
    QPointF center = m_anchorPoint + m_centerOffset;
    qreal newRadius = QLineF(center, newPos).length();
    if (newRadius > 1) {
        setRadius(newRadius);
    }
}

void CircleShape::setRadius(qreal r)
{
    if (qFuzzyCompare(m_radius, r)) return;
    prepareGeometryChange();
    m_radius = r;
    update();
}

void CircleShape::setLineWidth(int width)
{
    if (edgeWidths.isEmpty() || edgeWidths[0] == width) return;
    prepareGeometryChange();  // обязательно! иначе boundingRect не обновится
    edgeWidths[0] = width;
    update();
}

void CircleShape::scaleBySide(Handle /*side*/, const QPointF &from, const QPointF &to, bool /*keepProportion*/)
{
    QPointF center = m_anchorPoint + m_centerOffset;
    qreal startDist = QLineF(center, from).length();
    qreal newDist = QLineF(center, to).length();
    if (startDist > 0) {
        qreal factor = newDist / startDist;
        setRadius(m_radius * factor);
    }
}

void CircleShape::updateRelativePoints()
{
    m_relativePoints.clear();
    m_relativePoints.append(m_centerOffset);
}

Shape* CircleShape::clone(const QPointF &newCenter) const
{
    CircleShape *c = new CircleShape(newCenter, m_radius);
    c->edgeColors = edgeColors;
    c->edgeWidths = edgeWidths;
    c->fill = fill;
    c->fillColor = fillColor;
    c->m_centerOffset = m_centerOffset;
    return c;
}