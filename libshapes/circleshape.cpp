#include "circleshape.h"
#include <QPainter>
#include <QLineF>
#include <QtMath>
#include <QTextStream>
#include <QJsonArray>
#include <QJsonObject>
#include <QDebug>

// ========== Конструкторы ==========
CircleShape::CircleShape()
    : m_width(100), m_height(60), m_centerOffset(0,0), m_rotationAngle(0)
{
    m_anchorPoint = QPointF(0,0);
    qreal a = m_width/2, b = m_height/2;
    qreal c = qSqrt(qAbs(a*a - b*b));
    if (isHorizontal()) {
        m_relativeFocus1 = QPointF(c, 0);
    } else {
        m_relativeFocus1 = QPointF(0, c);
    }
    m_relativeFocus2 = QPointF(-c, 0);
    edgeColors.fill(Qt::black, 1);
    edgeWidths.fill(2, 1);
    fill = false;
    fillColor = Qt::white;
    m_name = "Эллипс";
    updateFocusesFromGeometry();
    updateRelativePoints();
}

CircleShape::CircleShape(const QPointF &center, qreal width, qreal height)
    : m_width(width), m_height(height), m_centerOffset(0,0), m_rotationAngle(0)
{
    m_anchorPoint = center;
    qreal a = m_width/2, b = m_height/2;
    qreal c = qSqrt(qAbs(a*a - b*b));
    m_relativeFocus1 = QPointF(c, 0);
    m_relativeFocus2 = QPointF(-c, 0);
    edgeColors.fill(Qt::black, 1);
    edgeWidths.fill(2, 1);
    fill = false;
    fillColor = Qt::white;
    m_name = "Эллипс";
    updateFocusesFromGeometry();
    updateRelativePoints();
}

// ========== Геометрия ==========
void CircleShape::draw(QPainter *painter)
{
    qDebug() << "draw: rotationAngle =" << m_rotationAngle;
    painter->save();
    QPointF center = m_anchorPoint + m_centerOffset;
    painter->translate(center);
    painter->rotate(m_rotationAngle);
    QPen pen(edgeColors[0]);
    pen.setWidth(edgeWidths[0]);
    painter->setPen(pen);
    painter->setBrush(fill ? QBrush(fillColor) : Qt::NoBrush);
    painter->drawEllipse(QPointF(0,0), m_width/2, m_height/2);
    painter->restore();

    if (isSelected()) {
        painter->setBrush(Qt::red);
        painter->setPen(Qt::NoPen);
        painter->drawEllipse(m_focus1, 3, 3);
        painter->drawEllipse(m_focus2, 3, 3);
    }
    qDebug() << "draw finished: rotationAngle =" << m_rotationAngle;
}

bool CircleShape::hitTest(const QPointF &point) const
{
    QPointF center = m_anchorPoint + m_centerOffset;
    QPointF p = point - center;
    qreal rad = -m_rotationAngle * M_PI / 180.0;
    qreal cosA = cos(rad);
    qreal sinA = sin(rad);
    qreal x = p.x() * cosA - p.y() * sinA;
    qreal y = p.x() * sinA + p.y() * cosA;
    qreal rx = m_width/2;
    qreal ry = m_height/2;
    if (rx == 0 || ry == 0) return false;
    return (x*x)/(rx*rx) + (y*y)/(ry*ry) <= 1.0 + 1e-6;
}

int CircleShape::hitTestVertex(const QPointF &point) const
{
    QPointF center = m_anchorPoint + m_centerOffset;
    qreal rx = m_width/2;
    qreal ry = m_height/2;
    QRectF rect(center.x() - rx, center.y() - ry, m_width, m_height);
    if (QRectF(rect.topLeft() - QPointF(HANDLE_SIZE/2, HANDLE_SIZE/2), QSizeF(HANDLE_SIZE, HANDLE_SIZE)).contains(point))
        return 0;
    if (QRectF(rect.topRight() - QPointF(HANDLE_SIZE/2, HANDLE_SIZE/2), QSizeF(HANDLE_SIZE, HANDLE_SIZE)).contains(point))
        return 1;
    if (QRectF(rect.bottomRight() - QPointF(HANDLE_SIZE/2, HANDLE_SIZE/2), QSizeF(HANDLE_SIZE, HANDLE_SIZE)).contains(point))
        return 2;
    if (QRectF(rect.bottomLeft() - QPointF(HANDLE_SIZE/2, HANDLE_SIZE/2), QSizeF(HANDLE_SIZE, HANDLE_SIZE)).contains(point))
        return 3;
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
    qreal hs = HANDLE_SIZE;
    if (QRectF(rect.topLeft() - QPointF(hs/2, hs/2), QSizeF(hs, hs)).contains(point))
        return HandleTopLeft;
    if (QRectF(rect.topRight() - QPointF(hs/2, hs/2), QSizeF(hs, hs)).contains(point))
        return HandleTopRight;
    if (QRectF(rect.bottomRight() - QPointF(hs/2, hs/2), QSizeF(hs, hs)).contains(point))
        return HandleBottomRight;
    if (QRectF(rect.bottomLeft() - QPointF(hs/2, hs/2), QSizeF(hs, hs)).contains(point))
        return HandleBottomLeft;
    return HandleNone;
}

void CircleShape::moveBy(qreal dx, qreal dy)
{
    prepareGeometryChange();
    m_anchorPoint += QPointF(dx, dy);
    updateFocusesFromGeometry();
    update();
}

void CircleShape::moveAnchor(const QPointF &newAnchor)
{
    QPointF center = m_anchorPoint + m_centerOffset;
    prepareGeometryChange();
    m_anchorPoint = newAnchor;
    m_centerOffset = center - newAnchor;
    updateRelativePoints();
    updateFocusesFromGeometry();
    update();
}

void CircleShape::moveVertex(int index, const QPointF &newPos)
{
    QPointF center = m_anchorPoint + m_centerOffset;
    qreal rx = m_width/2;
    qreal ry = m_height/2;
    QRectF rect(center.x() - rx, center.y() - ry, m_width, m_height);
    QPointF newCenter;
    switch (index) {
    case 0: // top-left
        newCenter = QPointF((rect.right() + newPos.x())/2, (rect.bottom() + newPos.y())/2);
        setWidth(rect.right() - newPos.x());
        setHeight(rect.bottom() - newPos.y());
        break;
    case 1: // top-right
        newCenter = QPointF((rect.left() + newPos.x())/2, (rect.bottom() + newPos.y())/2);
        setWidth(newPos.x() - rect.left());
        setHeight(rect.bottom() - newPos.y());
        break;
    case 2: // bottom-right
        newCenter = QPointF((rect.left() + newPos.x())/2, (rect.top() + newPos.y())/2);
        setWidth(newPos.x() - rect.left());
        setHeight(newPos.y() - rect.top());
        break;
    case 3: // bottom-left
        newCenter = QPointF((rect.right() + newPos.x())/2, (rect.top() + newPos.y())/2);
        setWidth(rect.right() - newPos.x());
        setHeight(newPos.y() - rect.top());
        break;
    default:
        return;
    }
    QPointF oldCenter = m_anchorPoint + m_centerOffset;
    QPointF delta = newCenter - oldCenter;
    m_anchorPoint += delta;
    updateRelativePoints();
    update();
}

void CircleShape::scaleBySide(Handle side, const QPointF &from, const QPointF &to, bool keepProportion)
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
    setWidth(m_width * sx);
    setHeight(m_height * sy);
    QPointF oldCenter = m_anchorPoint + m_centerOffset;
    QPointF newCenter = center;
    QPointF delta = newCenter - oldCenter;
    m_anchorPoint += delta;
    updateRelativePoints();
    update();
}

void CircleShape::setLineWidth(int width)
{
    if (edgeWidths.isEmpty() || edgeWidths[0] == width) return;
    prepareGeometryChange();
    edgeWidths[0] = width;
    update();
}

void CircleShape::updateRelativePoints()
{
    m_relativePoints.clear();
    m_relativePoints.append(m_centerOffset);
}

Shape* CircleShape::clone(const QPointF &newCenter) const
{
    CircleShape *c = new CircleShape(newCenter, m_width, m_height);
    c->edgeColors = edgeColors;
    c->edgeWidths = edgeWidths;
    c->fill = fill;
    c->fillColor = fillColor;
    c->m_centerOffset = m_centerOffset;
    c->m_rotationAngle = m_rotationAngle;
    c->m_relativeFocus1 = m_relativeFocus1;
    c->m_relativeFocus2 = m_relativeFocus2;
    return c;
}

QPointF CircleShape::center() const
{
    return m_anchorPoint + m_centerOffset;
}

// ========== Работа с фокусами ==========
void CircleShape::updateLocalFocusVector()
{
    qreal a = m_width / 2.0;
    qreal b = m_height / 2.0;
    qreal max = qMax(a, b);
    qreal min = qMin(a, b);
    qreal c = qSqrt(max*max - min*min);
    if (c < 1e-6) c = 1e-6;
    m_relativeFocus1 = QPointF(c, 0);
    m_relativeFocus2 = QPointF(-c, 0);
}

void CircleShape::setRotationAngle(qreal angle)
{
    if (qAbs(m_rotationAngle - angle) < 1e-6) return;
    prepareGeometryChange();
    m_rotationAngle = angle;
    updateLocalFocusVector();
    updateFocusesFromGeometry();
    update();
}

void CircleShape::updateFocusesFromGeometry()
{
    QPointF center = m_anchorPoint + m_centerOffset;
    qreal rad = m_rotationAngle * M_PI / 180.0;
    qreal cosA = std::cos(rad);
    qreal sinA = std::sin(rad);
    auto rotate = [cosA, sinA](const QPointF &p) {
        return QPointF(p.x() * cosA - p.y() * sinA, p.x() * sinA + p.y() * cosA);
    };
    m_focus1 = center + rotate(m_relativeFocus1);
    m_focus2 = center + rotate(m_relativeFocus2);
}

void CircleShape::setWidth(qreal w)
{
    if (qFuzzyCompare(m_width, w)) return;
    prepareGeometryChange();
    m_width = w;
    updateLocalFocusVector();
    updateFocusesFromGeometry();
    update();
}

void CircleShape::setHeight(qreal h)
{
    if (qFuzzyCompare(m_height, h)) return;
    prepareGeometryChange();
    m_height = h;
    updateLocalFocusVector();
    updateFocusesFromGeometry();
    update();
}
/*
void CircleShape::updateFromRelativeFocus()
{
    qreal c = std::hypot(m_relativeFocus1.x(), m_relativeFocus1.y());
    if (c < 1e-6) return;
    qreal a = std::max(m_width, m_height) / 2.0;
    if (c > a) c = a;
    qreal b = std::sqrt(a*a - c*c);
    if (m_width >= m_height) {
        setWidth(a * 2);
        setHeight(b * 2);
    } else {
        setWidth(b * 2);
        setHeight(a * 2);
    }
    qreal angle = std::atan2(m_relativeFocus1.y(), m_relativeFocus1.x()) * 180.0 / M_PI;
    if (angle < 0) angle += 360;
    setRotationAngle(angle);
    update();
}*/
QPointF CircleShape::relativeWorldFocus1() const
{
    return m_focus1 - m_anchorPoint;
}

QPointF CircleShape::relativeWorldFocus2() const
{
    return m_focus2 - m_anchorPoint;
}

void CircleShape::setRelativeWorldFocus1(const QPointF &rel)
{
    QPointF absFocus = m_anchorPoint + rel;
    QPointF center = m_anchorPoint + m_centerOffset;
    QPointF delta = absFocus - center;
    qreal c = std::hypot(delta.x(), delta.y());
    if (c < 1e-6) return;
    qreal a = std::max(m_width, m_height) / 2.0;
    if (c > a) c = a;
    qreal b = std::sqrt(a*a - c*c);
    if (m_width >= m_height) {
        setWidth(a * 2);
        setHeight(b * 2);
    } else {
        setWidth(b * 2);
        setHeight(a * 2);
    }
    qreal angle = std::atan2(delta.y(), delta.x()) * 180.0 / M_PI;
    if (angle < 0) angle += 360;
    setRotationAngle(angle);
    updateLocalFocusVector();
    updateFocusesFromGeometry();
    update();
}
/*
void CircleShape::setRelativeWorldFocus2(const QPointF &rel)
{
    setRelativeWorldFocus1(-rel);
}
*/
bool CircleShape::isHorizontal() const
{
    return m_width >= m_height;
}

QRectF CircleShape::boundingRect() const
{
    QPointF center = m_anchorPoint + m_centerOffset;
    qreal rx = m_width / 2.0;
    qreal ry = m_height / 2.0;
    qreal penWidth = edgeWidths.isEmpty() ? 2.0 : edgeWidths[0];
    qreal extra = penWidth / 2.0 + 8;

    QPainterPath path;
    path.addEllipse(QPointF(0,0), rx, ry);
    QTransform transform;
    transform.rotate(m_rotationAngle);
    QPainterPath rotatedPath = transform.map(path);
    QRectF rect = rotatedPath.boundingRect();
    rect.translate(center.x(), center.y());
    rect.adjust(-extra, -extra, extra, extra);
    return rect;
}

QJsonObject CircleShape::toJson() const
{
    QJsonObject obj;
    obj["type"] = itemType();
    obj["name"] = m_name;
    obj["id"] = m_id;
    obj["width"] = m_width;
    obj["height"] = m_height;
    obj["rotationAngle"] = m_rotationAngle;
    obj["centerOffset"] = pointToJson(m_centerOffset);
    obj["anchorPoint"] = pointToJson(m_anchorPoint);
    obj["fill"] = fill;
    obj["fillColor"] = fillColor.name();

    QJsonArray colorsArr;
    for (const QColor &c : edgeColors) colorsArr.append(c.name());
    obj["edgeColors"] = colorsArr;

    QJsonArray widthsArr;
    for (int w : edgeWidths) widthsArr.append(w);
    obj["edgeWidths"] = widthsArr;

    obj["relativeFocus1"] = pointToJson(m_relativeFocus1);
    obj["relativeFocus2"] = pointToJson(m_relativeFocus2);
    return obj;
}

void CircleShape::fromJson(const QJsonObject &obj)
{
    m_name = obj["name"].toString();
    m_id = obj["id"].toInt();
    m_width = obj["width"].toDouble();
    m_height = obj["height"].toDouble();
    m_rotationAngle = obj["rotationAngle"].toDouble();
    m_centerOffset = jsonToPoint(obj["centerOffset"].toArray());
    m_anchorPoint = jsonToPoint(obj["anchorPoint"].toArray());
    fill = obj["fill"].toBool();
    fillColor = QColor(obj["fillColor"].toString());

    edgeColors.clear();
    QJsonArray colorsArr = obj["edgeColors"].toArray();
    for (const QJsonValue &v : colorsArr)
        edgeColors.append(QColor(v.toString()));

    edgeWidths.clear();
    QJsonArray widthsArr = obj["edgeWidths"].toArray();
    for (const QJsonValue &v : widthsArr)
        edgeWidths.append(v.toInt());

    m_relativeFocus1 = jsonToPoint(obj["relativeFocus1"].toArray());
    m_relativeFocus2 = jsonToPoint(obj["relativeFocus2"].toArray());

    updateFocusesFromGeometry();
    updateRelativePoints();
    update();
}