#include "mainwindow.h"
#include <QToolBar>
#include <QDockWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QColorDialog>
#include <QLabel>
#include <QGroupBox>
#include <QScrollArea>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QMessageBox>
#include <QInputDialog>
#include <QGraphicsLineItem>
#include <QMenu>
#include <QAction>
#include <algorithm>
#include <cmath>
#include <QScreen>
#include <QCursor>
#include <QGuiApplication>
#include <QDebug>
#include <QMenu> 
#include <QContextMenuEvent>
#include <QFileDialog>
#include <QTextStream>
#include <QListWidget>
#include <QListWidgetItem>
#include <QApplication>


#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include <cmath>

#include "polygonshape.h"
#include "circleshape.h"
#include "customshape.h"
#include "polylineshape.h"
#include "shape.h"
#include "groupshape.h"

// Вспомогательная функция для построения выпуклой оболочки
static QVector<QPointF> convexHull(QVector<QPointF> points)
{
    if (points.size() < 3)
        return points;
    auto bottomMost = std::min_element(points.begin(), points.end(),
                                       [](const QPointF &a, const QPointF &b)
                                       {
                                           return a.y() < b.y() || (a.y() == b.y() && a.x() < b.x());
                                       });
    std::swap(*points.begin(), *bottomMost);
    QPointF start = points.first();
    std::sort(points.begin() + 1, points.end(),
              [start](const QPointF &a, const QPointF &b)
              {
                  double dx1 = a.x() - start.x(), dy1 = a.y() - start.y();
                  double dx2 = b.x() - start.x(), dy2 = b.y() - start.y();
                  double cross = dx1 * dy2 - dy1 * dx2;
                  if (cross == 0)
                      return dx1 * dx1 + dy1 * dy1 < dx2 * dx2 + dy2 * dy2;
                  return cross > 0;
              });
    QVector<QPointF> hull;
    hull.push_back(points[0]);
    hull.push_back(points[1]);
    for (int i = 2; i < points.size(); ++i)
    {
        while (hull.size() >= 2)
        {
            QPointF p1 = hull[hull.size() - 2];
            QPointF p2 = hull[hull.size() - 1];
            QPointF p3 = points[i];
            double cross = (p2.x() - p1.x()) * (p3.y() - p2.y()) -
                           (p2.y() - p1.y()) * (p3.x() - p2.x());
            if (cross <= 0)
                hull.pop_back();
            else
                break;
        }
        hull.push_back(points[i]);
    }
    return hull;
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_scene(new QGraphicsScene(this)), m_view(new QGraphicsView(m_scene, this)), 
    m_currentShape(nullptr), m_isDragging(false), m_isResizing(false), m_isDraggingAnchor(false), 
    m_activeVertex(-1), m_drawingPolyline(false), m_tempPolyline(nullptr), m_tempLine(nullptr), 
    m_resizeSide(Shape::HandleNone), m_isResizingSide(false)
    , m_rubberBandActive(false)
, m_rubberBandRect(nullptr)
, m_updatingList(false)
{
    setupUi();
    createToolBars();
    createDockWindows();

    // Получаем размер экрана
    QScreen *screen = QGuiApplication::primaryScreen();
    QRect screenGeometry = screen->geometry();
    m_scene->setSceneRect(0, 0, screenGeometry.width(), screenGeometry.height());

    // Улучшение перерисовки панели свойств
    if (m_propertiesPanel)
    {
        m_propertiesPanel->setAttribute(Qt::WA_OpaquePaintEvent, false);
        m_propertiesPanel->setAutoFillBackground(true);
    }


    // m_scene->setSceneRect(0, 0, 800, 600);
    m_view->setRenderHint(QPainter::Antialiasing);
    m_view->setDragMode(QGraphicsView::NoDrag);
    setCentralWidget(m_view);

    m_view->viewport()->installEventFilter(this);
    m_view->setMouseTracking(true);
    

    m_view->setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
    // Убираем заголовок и рамки окна
setWindowFlags(Qt::Window | Qt::FramelessWindowHint);


    showFullScreen();
}

MainWindow::~MainWindow() {}

void MainWindow::setupUi()
{
    resize(1024, 768);
    setWindowTitle("Графический редактор");
}

void MainWindow::createToolBars()
{
    QToolBar *shapeBar = addToolBar("Фигуры");

    // Создаём кнопку с выпадающим меню
    m_shapeMenuButton = new QToolButton;
    m_shapeMenuButton->setText("Фигуры");
    m_shapeMenuButton->setPopupMode(QToolButton::InstantPopup);
    m_shapeMenu = new QMenu(this);
    m_shapeMenuButton->setMenu(m_shapeMenu);
    shapeBar->addWidget(m_shapeMenuButton);

    // Добавляем стандартные фигуры в меню и в фабрику
    auto addStandardShape = [this](const QString &name, std::function<Shape *(const QPointF &)> creator)
    {
        QAction *action = m_shapeMenu->addAction(name);
        connect(action, &QAction::triggered, this, &MainWindow::createShapeFromMenu);
        m_shapeCreators[name] = creator;
    };

    addStandardShape("Прямоугольник", [](const QPointF &c)
                     { return new PolygonShape(c, {QPointF(-60, -40), QPointF(60, -40), QPointF(60, 40), QPointF(-60, 40)}); });
    addStandardShape("Треугольник", [](const QPointF &c)
                     { return new PolygonShape(c, {QPointF(0, -52), QPointF(60, 26), QPointF(-60, 26)}); });
    addStandardShape("Круг", [](const QPointF &c)
                     { return new CircleShape(c, 60); });
    addStandardShape("Пятиугольник", [](const QPointF &c)
                     {
        QVector<QPointF> verts;
        for (int i = 0; i < 5; ++i) {
            qreal angle = i * 2 * M_PI / 5 - M_PI / 2;
            verts.append(QPointF(70 * cos(angle), 70 * sin(angle)));
        }
        return new PolygonShape(c, verts); });
    addStandardShape("Трапеция", [](const QPointF &c)
                     { return new PolygonShape(c, {QPointF(-40, -40), QPointF(40, -40), QPointF(60, 40), QPointF(-60, 40)}); });

                     
QAction *regularPolyAction = m_shapeMenu->addAction("Правильный многоугольник...");
m_shapeMenu->addSeparator();
connect(regularPolyAction, &QAction::triggered, this, &MainWindow::createRegularPolygon);
    // Кнопка "Ломаная"
    QPushButton *polylineBtn = new QPushButton("Ломаная");
    polylineBtn->setCheckable(true);
    shapeBar->addWidget(polylineBtn);
    connect(polylineBtn, &QPushButton::toggled, [this](bool checked) {
    m_drawingPolyline = checked;
    if (!checked) {
        // Просто выходим из режима, не удаляем ломаную
        if (m_tempLine) {
            m_scene->removeItem(m_tempLine);
            delete m_tempLine;
            m_tempLine = nullptr;
        }
    }
});

    shapeBar->addSeparator();

    // Кнопка "Сгруппировать"
    QPushButton *groupBtn = new QPushButton("Сгруппировать");
    shapeBar->addWidget(groupBtn);
    connect(groupBtn, &QPushButton::clicked, this, &MainWindow::groupSelectedShapes);

    // Кнопка "Разгруппировать"
    QPushButton *ungroupBtn = new QPushButton("Разгруппировать");
    shapeBar->addWidget(ungroupBtn);
    connect(ungroupBtn, &QPushButton::clicked, this, &MainWindow::ungroupSelectedShape);

    // Кнопка "Объединить"
    QPushButton *mergeBtn = new QPushButton("Объединить");
    shapeBar->addWidget(mergeBtn);
    connect(mergeBtn, &QPushButton::clicked, this, &MainWindow::mergeSelectedShapes);

    // Кнопка удаления
    QAction *deleteAction = new QAction("Удалить", this);
    deleteAction->setShortcut(QKeySequence::Delete);
    connect(deleteAction, &QAction::triggered, this, &MainWindow::deleteSelectedShape);
    shapeBar->addAction(deleteAction);

    // Кнопка показа свойств
    QAction *propAction = new QAction("Свойства", this);
    propAction->setShortcut(Qt::Key_F1);
    connect(propAction, &QAction::triggered, this, &MainWindow::showProperties);
    shapeBar->addAction(propAction);

    shapeBar->addSeparator();
QAction *saveAction = new QAction("Сохранить", this);
connect(saveAction, &QAction::triggered, this, &MainWindow::saveScene);
shapeBar->addAction(saveAction);

QAction *loadAction = new QAction("Загрузить", this);
connect(loadAction, &QAction::triggered, this, &MainWindow::loadScene);
shapeBar->addAction(loadAction);
}

void MainWindow::createShapeFromMenu()
{
    QAction *action = qobject_cast<QAction *>(sender());
    if (!action)
        return;
    QString name = action->text();
    if (!m_shapeCreators.contains(name))
        return;

    QPointF center = m_scene->sceneRect().center();
    Shape *newShape = m_shapeCreators[name](center);
    addShape(newShape);
}


void MainWindow::createDockWindows()
{
    m_propertiesDock = new QDockWidget("Свойства фигуры", this);
    m_propertiesDock->setMinimumWidth(350);
    m_propertiesDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    m_propertiesDock->setFeatures(QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable);

    QScrollArea *scrollArea = new QScrollArea;
    m_propertiesPanel = new QWidget;
    scrollArea->setWidget(m_propertiesPanel);
    scrollArea->setWidgetResizable(true);
    m_propertiesDock->setWidget(scrollArea);

    addDockWidget(Qt::RightDockWidgetArea, m_propertiesDock);
    m_propertiesDock->hide();

     // Панель слоёв
    m_layersDock = new QDockWidget("Слои", this);
    m_layersDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    m_layersList = new QListWidget;
    m_layersList->setSelectionMode(QAbstractItemView::NoSelection);
    connect(m_layersList, &QListWidget::itemChanged, this, &MainWindow::onLayersItemChanged);
    connect(m_layersList, &QListWidget::itemDoubleClicked, this, &MainWindow::onLayersItemDoubleClicked);
    m_layersDock->setWidget(m_layersList);
    addDockWidget(Qt::LeftDockWidgetArea, m_layersDock);
}

/*
bool MainWindow::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == m_view->viewport())
    {
        QMouseEvent *me = dynamic_cast<QMouseEvent *>(event);
        if (!me)
            return false;

        QPointF scenePos = m_view->mapToScene(me->pos());

        switch (event->type())
        {
        case QEvent::MouseButtonPress:
            // Режим рисования ломаной
            if (m_drawingPolyline && me->button() == Qt::LeftButton)
            {
                if (!m_tempPolyline)
                {
                    // Начинаем новую ломаную
                    m_tempPolyline = new PolylineShape(scenePos);
                    m_scene->addItem(m_tempPolyline);
                }
                else
                {
                    // Добавляем точку к существующей ломаной
                    m_tempPolyline->addPoint(scenePos);
                    // Делаем её текущей для отображения свойств
                    if (m_currentShape)
                        m_currentShape->setSelected(false);
                    m_currentShape = m_tempPolyline;
                    m_currentShape->setSelected(true);
                    m_propertiesDock->show();
                    updatePropertiesPanel();
                }
                // Удаляем временную пунктирную линию, если есть
                if (m_tempLine)
                {
                    m_scene->removeItem(m_tempLine);
                    delete m_tempLine;
                    m_tempLine = nullptr;
                }
                return true;
            }

            // Обычный клик левой кнопкой
            
            if (me->button() == Qt::LeftButton)
{
    QGraphicsItem *item = m_scene->itemAt(scenePos, m_view->transform());
    Shape *clickedShape = dynamic_cast<Shape *>(item);

    if (clickedShape)
    {
        // Проверяем, является ли кликнутая фигура группой или находится внутри группы
        GroupShape *group = dynamic_cast<GroupShape *>(clickedShape);
        if (!group) {
            // Если кликнутая фигура не группа, возможно она внутри группы
            // Ищем родительскую группу через сцену
            QList<QGraphicsItem*> allItems = m_scene->items(scenePos);
            for (QGraphicsItem *it : allItems) {
                group = dynamic_cast<GroupShape *>(it);
                if (group) break; // нашли группу, содержащую эту точку
            }
        }

        if (group)
{
    // Если это группа или фигура в группе, при одиночном клике выбираем всю группу
    if (m_currentShape)
        m_currentShape->setSelected(false);

    // Снимаем выделение со всех дочерних фигур
    for (Shape *child : group->children()) {
        child->setSelected(false);
    }

    m_currentShape = group;
    m_currentShape->setSelected(true);

    // Сбрасываем множественное выделение
    for (Shape *s : m_selectedShapes)
        s->setSelected(false);
    m_selectedShapes.clear();
    m_selectedShapes.append(group);

    m_propertiesDock->show();
    updatePropertiesPanel();

    // Определяем, за что именно зацепились: вершина, якорь или тело
    m_activeVertex = group->hitTestVertex(scenePos);
    if (m_activeVertex >= 0) {
        m_isResizing = true;
        m_resizeStartPos = scenePos;
    } else if (group->hitTestAnchor(scenePos)) {
        m_isDraggingAnchor = true;
        m_lastMousePos = scenePos;
    } else {
        // Проверяем хендлы изменения размера (если есть)
        Shape::Handle side = group->hitTestHandle(scenePos);
        if (side != Shape::HandleNone) {
            m_resizeSide = side;
            m_isResizingSide = true;
            m_resizeStartPos = scenePos;
        } else {
            // Обычное перемещение группы
            m_isDragging = true;
            m_lastMousePos = scenePos;
        }
    }
    return true;
}
        else
        {
            // Обычная фигура (не группа) – существующая логика
            // Множественное выделение с Shift
            if (me->modifiers() & Qt::ShiftModifier)
            {
                if (m_selectedShapes.contains(clickedShape))
                {
                    m_selectedShapes.removeOne(clickedShape);
                    clickedShape->setSelected(false);
                }
                else
                {
                    m_selectedShapes.append(clickedShape);
                    clickedShape->setSelected(true);
                }
                if (!m_selectedShapes.isEmpty())
                {
                    if (m_currentShape)
                        m_currentShape->setSelected(false);
                    m_currentShape = m_selectedShapes.first();
                    m_currentShape->setSelected(true);
                }
                else
                {
                    m_currentShape = nullptr;
                }
            }
            else
            {
                // Обычный клик – сбрасываем множественное выделение
                for (Shape *s : m_selectedShapes)
                    s->setSelected(false);
                m_selectedShapes.clear();

                if (m_currentShape)
                    m_currentShape->setSelected(false);
                m_currentShape = clickedShape;
                m_currentShape->setSelected(true);
                m_selectedShapes.append(clickedShape);
            }
            m_propertiesDock->show();
            updatePropertiesPanel();

            m_activeVertex = m_currentShape->hitTestVertex(scenePos);
            if (m_activeVertex >= 0)
            {
                m_isResizing = true;
                m_resizeStartPos = scenePos;
            }
            else if (m_currentShape->hitTestAnchor(scenePos))
            {
                m_isDraggingAnchor = true;
                m_lastMousePos = scenePos;
            }
            else
            {
                // Проверяем хендлы
                Shape::Handle side = m_currentShape->hitTestHandle(scenePos);
                if (side != Shape::HandleNone)
                {
                    m_resizeSide = side;
                    m_isResizingSide = true;
                    m_resizeStartPos = scenePos;
                }
                else
                {
                    m_isDragging = true;
                    m_lastMousePos = scenePos;
                }
            }
            return true;
        }
    }
    else
    {
        // Клик по пустому месту – снимаем выделение
        for (Shape *s : m_selectedShapes)
            s->setSelected(false);
        m_selectedShapes.clear();
        if (m_currentShape)
        {
            m_currentShape->setSelected(false);
            m_currentShape = nullptr;
            m_propertiesDock->hide();
        }
        return false;
    }
}
                   

        case QEvent::MouseMove:
        {
            // Изменение курсора при наведении на хендлы (без нажатой кнопки)
            if (!(me->buttons() & Qt::LeftButton) && m_currentShape && m_currentShape->isSelected())
            {
                Shape::Handle h = m_currentShape->hitTestHandle(scenePos);
                switch (h)
                {
                case Shape::HandleTopLeft:
                case Shape::HandleBottomRight:
                    setCursor(Qt::SizeFDiagCursor);
                    break;
                case Shape::HandleTopRight:
                case Shape::HandleBottomLeft:
                    setCursor(Qt::SizeBDiagCursor);
                    break;
                case Shape::HandleTop:
                case Shape::HandleBottom:
                    setCursor(Qt::SizeVerCursor);
                    break;
                case Shape::HandleLeft:
                case Shape::HandleRight:
                    setCursor(Qt::SizeHorCursor);
                    break;
                default:
                    unsetCursor();
                    break;
                }
            }
            else
            {
                unsetCursor();
            }

            // Рисование ломаной – временная пунктирная линия
            if (m_drawingPolyline && m_tempPolyline)
            {
                QPointF last = m_tempPolyline->points().last();
                if (!m_tempLine)
                {
                    m_tempLine = m_scene->addLine(QLineF(last, scenePos),
                                                  QPen(Qt::gray, 1, Qt::DashLine));
                }
                else
                {
                    m_tempLine->setLine(QLineF(last, scenePos));
                }
                return true;
            }

            // Масштабирование за сторону (с учётом Shift для сохранения пропорций)
            if (m_isResizingSide && m_currentShape && m_resizeSide != Shape::HandleNone)
            {
                bool keepAspect = me->modifiers() & Qt::ShiftModifier;
                m_currentShape->scaleBySide(m_resizeSide, m_resizeStartPos, scenePos, keepAspect);
                return true;
            }

            // Перемещение вершины
            if (m_isResizing && m_currentShape && m_activeVertex >= 0)
            {
                m_currentShape->moveVertex(m_activeVertex, scenePos);
                return true;
            }

            // Перемещение якоря
            if (m_isDraggingAnchor && m_currentShape)
            {
                m_currentShape->moveAnchor(scenePos);
                m_lastMousePos = scenePos;
                return true;
            }

            // Перемещение всей фигуры (или группы)
            if (m_isDragging && m_currentShape)
            {
                QPointF delta = scenePos - m_lastMousePos;
                m_currentShape->moveBy(delta.x(), delta.y());
                m_lastMousePos = scenePos;
                return true;
            }
            break;
        }

        case QEvent::MouseButtonRelease:
            if (me->button() == Qt::LeftButton)
            {
                // Завершение любого действия: перемещение, изменение размера и т.д.
                if (m_isResizing || m_isDragging || m_isDraggingAnchor || m_isResizingSide)
                {
                    if (m_currentShape)
                        m_currentShape->updateRelativePoints();
                    m_isResizing = false;
                    m_isDragging = false;
                    m_isDraggingAnchor = false;
                    m_isResizingSide = false;
                    m_resizeSide = Shape::HandleNone;
                    m_activeVertex = -1;
                    if (m_propertiesDock->isVisible())
                        updatePropertiesPanel();
                        if (m_currentShape && !m_currentShape->hitTest(m_currentShape->anchorPoint())) {
                QPointF center = m_currentShape->center();
                m_currentShape->moveAnchor(center);
                updatePropertiesPanel(); // обновить панель после изменения якоря
            }
                    return true;
                }
            }
            break;

        default:
            break;
        }
    }
    return false;
}
*/

bool MainWindow::eventFilter(QObject *obj, QEvent *event)
{
    if (obj != m_view->viewport())
        return false;

    QMouseEvent *me = dynamic_cast<QMouseEvent*>(event);
    if (!me) return false;

    QPointF scenePos = m_view->mapToScene(me->pos());

    switch (event->type()) {
    case QEvent::MouseButtonPress:
        if (me->button() == Qt::LeftButton) {
            // Режим рисования ломаной
            if (m_drawingPolyline) {
                handlePolylinePress(scenePos);
                return true;
            }

            // Ищем фигуру под курсором
            QGraphicsItem *item = m_scene->itemAt(scenePos, m_view->transform());
            Shape *clickedShape = dynamic_cast<Shape*>(item);

            if (clickedShape) {
                // Определяем, является ли кликнутый объект группой или частью группы
                GroupShape *group = nullptr;
                // Если кликнули не на группе, возможно, это дочерняя фигура
                if (!dynamic_cast<GroupShape*>(clickedShape)) {
                    // Ищем группу, содержащую эту точку
                    QList<QGraphicsItem*> allItems = m_scene->items(scenePos);
                    for (QGraphicsItem *it : allItems) {
                        group = dynamic_cast<GroupShape*>(it);
                        if (group) break;
                    }
                } else {
                    group = static_cast<GroupShape*>(clickedShape);
                }

                if (group) {
                    // Обработка группы: при одиночном клике выбирается вся группа
                    handleGroupSelection(group, scenePos, me->modifiers());
                    syncSelectionFromScene();
                    return true;
                } else {
                    // Обычная фигура (не группа)
                    handleShapeSelection(clickedShape, scenePos, me->modifiers());
                    syncSelectionFromScene();
                    return true;
                }
            } else {
                // Клик по пустому месту – начинаем резиновое выделение
                startRubberBand(me->pos(), me->modifiers());
                return true;
            }
        }
        break;

    case QEvent::MouseMove:
        // Обновление резинового выделения
        if (m_rubberBandActive) {
            updateRubberBand(me->pos());
            return true;
        }
        // Изменение курсора при наведении на хендлы
        if (!(me->buttons() & Qt::LeftButton) && m_currentShape && m_currentShape->isSelected()) {
            updateCursor(scenePos);
        } else {
            unsetCursor();
        }
        // Рисование ломаной
        if (m_drawingPolyline && m_tempPolyline) {
            handlePolylineMove(scenePos);
            return true;
        }
        // Остальные операции (перемещение, масштабирование и т.д.)
        handleMoveOperations(me, scenePos);
        break;

    case QEvent::MouseButtonRelease:
        if (me->button() == Qt::LeftButton) {
            // Завершение резинового выделения
            if (m_rubberBandActive) {
                finishRubberBand(me->modifiers());
                // Если точка привязки оказалась за пределами фигуры – перемещаем её в центр
if (m_currentShape && !m_currentShape->hitTest(m_currentShape->anchorPoint())) {
    QPointF center = m_currentShape->center();
    m_currentShape->moveAnchor(center);
    // Обновляем панель свойств ещё раз, чтобы отобразить новое положение якоря
    updatePropertiesPanel();
}
                return true;
            }
            // Завершение операций перемещения/изменения
            if (m_isResizing || m_isDragging || m_isDraggingAnchor || m_isResizingSide) {
                finishTransform();
                // Если точка привязки оказалась за пределами фигуры – перемещаем её в центр
if (m_currentShape && !m_currentShape->hitTest(m_currentShape->anchorPoint())) {
    QPointF center = m_currentShape->center();
    m_currentShape->moveAnchor(center);
    // Обновляем панель свойств ещё раз, чтобы отобразить новое положение якоря
    updatePropertiesPanel();
}
                return true;
            }
        }
        break;

    default:
        break;
    }
    return false;
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape)
    {
        close();
    }
    else if (event->key() == Qt::Key_F1)
    {
        showProperties();
    }
    else if (event->key() == Qt::Key_Delete && m_currentShape)
    {
        deleteSelectedShape();
    }
    QMainWindow::keyPressEvent(event);
}

void MainWindow::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (m_drawingPolyline && m_tempPolyline) {
        finishPolylineAndAskName();
        return;
    }

    QPointF scenePos = m_view->mapToScene(event->pos());
    QList<QGraphicsItem*> items = m_scene->items(scenePos);
    Shape *clickedShape = nullptr;
    GroupShape *group = nullptr;

    // Ищем группу среди объектов под курсором
    for (QGraphicsItem *item : items) {
        group = dynamic_cast<GroupShape*>(item);
        if (group) break;
    }

    if (group) {
        // Если нашли группу, ищем дочернюю фигуру в этой точке
        Shape *child = group->childAt(scenePos);
        if (child) {
            // Выделяем дочернюю фигуру
            clearSelection();
            m_selectedShapes.append(child);
            child->setSelected(true);
            m_currentShape = child;
            m_propertiesDock->show();
            updatePropertiesPanel();
            return;
        }
    } else {
        // Если не группа, ищем любую фигуру
        for (QGraphicsItem *item : items) {
            clickedShape = dynamic_cast<Shape*>(item);
            if (clickedShape) break;
        }
        if (clickedShape) {
            clearSelection();
            m_selectedShapes.append(clickedShape);
            clickedShape->setSelected(true);
            m_currentShape = clickedShape;
            m_propertiesDock->show();
            updatePropertiesPanel();
            return;
        }
    }

    QMainWindow::mouseDoubleClickEvent(event);
}

void MainWindow::finishPolylineAndAskName()
{
    qDebug() << "finishPolylineAndAskName called";

    if (!m_tempPolyline) {
        qDebug() << "m_tempPolyline is null, returning";
        return;
    }

    m_drawingPolyline = false;

    // Сброс кнопки "Ломаная"
    QList<QPushButton*> btns = findChildren<QPushButton*>();
    for (QPushButton *btn : btns) {
        if (btn->text() == "Ломаная") {
            btn->setChecked(false);
            break;
        }
    }

    if (m_tempLine) {
        m_scene->removeItem(m_tempLine);
        delete m_tempLine;
        m_tempLine = nullptr;
    }

    // Замыкаем ломаную
    if (m_tempPolyline->points().size() >= 2) {
        m_tempPolyline->closePolyline();
    }

    QVector<QPointF> points = m_tempPolyline->points();
    if (points.size() < 2) {
        m_scene->removeItem(m_tempPolyline);
        delete m_tempPolyline;
        m_tempPolyline = nullptr;
        return;
    }

    QString name = QInputDialog::getText(this, "Имя фигуры",
                                         "Введите название новой фигуры (или оставьте пустым для обычной ломаной):");
    qDebug() << "Name entered:" << name;

    if (name.isEmpty()) {
        // Оставляем как обычную ломаную
        qDebug() << "Keeping as polyline";
        if (m_currentShape)
            m_currentShape->setSelected(false);
        m_currentShape = m_tempPolyline;
        m_currentShape->setSelected(true);
        m_propertiesDock->show();
        updatePropertiesPanel();
        m_tempPolyline = nullptr; // больше не временная
        return;
    }

    // Преобразуем в пользовательскую фигуру
    QPointF center(0,0);
    for (const QPointF &p : points) center += p;
    center /= points.size();

    QVector<QPointF> localVerts;
    for (const QPointF &p : points) localVerts.append(p - center);

    CustomShape *newShape = new CustomShape(center, localVerts, name);

    // Если m_currentShape указывает на удаляемую ломаную, обнуляем
    if (m_currentShape == m_tempPolyline)
        m_currentShape = nullptr;

    m_scene->removeItem(m_tempPolyline);
    delete m_tempPolyline;
    m_tempPolyline = nullptr;

    addShape(newShape);
    addShapeToMenu(newShape);

    qDebug() << "Custom shape created";
}

void MainWindow::addShape(Shape *shape)
{
    m_scene->addItem(shape);
    shape->setSelected(true);
    if (m_currentShape)
        m_currentShape->setSelected(false);
    m_currentShape = shape;
    for (Shape *s : m_selectedShapes)
        s->setSelected(false);
    m_selectedShapes.clear();
    m_selectedShapes.append(shape);
    m_allShapes.append(shape);   
    m_propertiesDock->show();
    updatePropertiesPanel();
    updateLayersList();          
}

void MainWindow::showProperties()
{
    if (m_currentShape)
    {
        m_propertiesDock->setVisible(!m_propertiesDock->isVisible());
        if (m_propertiesDock->isVisible())
            updatePropertiesPanel();
    }
}

/*
void MainWindow::updatePropertiesPanel()
{
    if (!m_currentShape || !m_propertiesPanel)
        return;

    // Полностью удаляем все дочерние виджеты и layout
    qDeleteAll(m_propertiesPanel->children());

    QVBoxLayout *mainLayout = new QVBoxLayout(m_propertiesPanel);
    m_propertiesPanel->setLayout(mainLayout);

    // Точка привязки
    QGroupBox *anchorBox = new QGroupBox("Точка привязки");
    QVBoxLayout *anchorLayout = new QVBoxLayout;

    m_anchorCoordsLabel = new QLabel(QString("Текущая: X=%1  Y=%2")
                                         .arg(m_currentShape->anchorPoint().x(), 0, 'f', 0)
                                         .arg(m_currentShape->anchorPoint().y(), 0, 'f', 0));
    anchorLayout->addWidget(m_anchorCoordsLabel);

    QPointF center = m_currentShape->center();
    m_centerCoordsLabel = new QLabel(QString("Центр: X=%1  Y=%2")
                                         .arg(center.x(), 0, 'f', 0)
                                         .arg(center.y(), 0, 'f', 0));
    anchorLayout->addWidget(m_centerCoordsLabel);

    QHBoxLayout *spinLayout = new QHBoxLayout;
    m_anchorXSpin = new QSpinBox;
    m_anchorYSpin = new QSpinBox;
    m_anchorXSpin->setRange(0, m_scene->sceneRect().right());
    m_anchorYSpin->setRange(0, m_scene->sceneRect().bottom());
    m_anchorXSpin->setValue(m_currentShape->anchorPoint().x());
    m_anchorYSpin->setValue(m_currentShape->anchorPoint().y());
    spinLayout->addWidget(new QLabel("X:"));
    spinLayout->addWidget(m_anchorXSpin);
    spinLayout->addWidget(new QLabel("Y:"));
    spinLayout->addWidget(m_anchorYSpin);
    QPushButton *applyAnchorBtn = new QPushButton("Применить");
    connect(applyAnchorBtn, &QPushButton::clicked, this, &MainWindow::applyAnchorPoint);
    anchorLayout->addLayout(spinLayout);
    anchorLayout->addWidget(applyAnchorBtn);
    anchorBox->setLayout(anchorLayout);
    mainLayout->addWidget(anchorBox);

    // Заливка
    QGroupBox *fillBox = new QGroupBox("Заливка");
    QVBoxLayout *fillLayout = new QVBoxLayout;
    m_fillCheck = new QCheckBox("Включить заливку");
    m_fillCheck->setChecked(m_currentShape->fill);
    connect(m_fillCheck, &QCheckBox::toggled, [this](bool checked)
            {
        if (m_currentShape) { m_currentShape->fill = checked; m_currentShape->update(); } });
    fillLayout->addWidget(m_fillCheck);
    QHBoxLayout *colorLayout = new QHBoxLayout;
    colorLayout->addWidget(new QLabel("Цвет:"));
    m_fillColorBtn = new QPushButton;
    m_fillColorBtn->setFixedSize(60, 25);
    m_fillColorBtn->setStyleSheet(QString("background-color: %1").arg(m_currentShape->fillColor.name()));
    connect(m_fillColorBtn, &QPushButton::clicked, [this]()
            {
        if (!m_currentShape) return;
        QColor color = QColorDialog::getColor(m_currentShape->fillColor, this, "Цвет заливки");
        if (color.isValid()) {
            m_currentShape->fillColor = color;
            m_fillColorBtn->setStyleSheet(QString("background-color: %1").arg(color.name()));
            m_currentShape->update();
        } });
    colorLayout->addWidget(m_fillColorBtn);
    colorLayout->addStretch();
    fillLayout->addLayout(colorLayout);
    fillBox->setLayout(fillLayout);
    mainLayout->addWidget(fillBox);

    // Стороны
    int sides = m_currentShape->sideCount();
    for (int i = 0; i < sides; ++i)
    {
        QGroupBox *sideBox = new QGroupBox(QString("Сторона %1").arg(i + 1));
        QFormLayout *sideLayout = new QFormLayout;

        // Проверяем, является ли фигура кругом
        if (CircleShape *circle = dynamic_cast<CircleShape *>(m_currentShape))
        {
            // Для круга: радиус и длина окружности
            QDoubleSpinBox *radiusSpin = new QDoubleSpinBox;
            radiusSpin->setRange(1, 1000);
            radiusSpin->setValue(circle->radius());
            connect(radiusSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [circle](double val)
                    { circle->setRadius(val); });
            sideLayout->addRow("Радиус:", radiusSpin);

            QDoubleSpinBox *circumSpin = new QDoubleSpinBox;
            circumSpin->setRange(1, 10000);
            circumSpin->setValue(2 * M_PI * circle->radius());
            circumSpin->setSingleStep(1);
            connect(circumSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [circle, radiusSpin](double val)
                    {
            qreal newR = val / (2 * M_PI);
            if (newR > 0) {
                circle->setRadius(newR);
                radiusSpin->setValue(newR); // синхронизация
            } });
            sideLayout->addRow("Длина окр.:", circumSpin);

            // Толщина линии
            QSpinBox *widthSpin = new QSpinBox;
widthSpin->setRange(1, 30);
widthSpin->setValue(circle->edgeWidths[0]);
connect(widthSpin, QOverload<int>::of(&QSpinBox::valueChanged), [circle](int val) {
    circle->setLineWidth(val);
});
            sideLayout->addRow("Толщина:", widthSpin);

            // Цвет линии
            QPushButton *colorBtn = new QPushButton;
            colorBtn->setFixedSize(60, 25);
            colorBtn->setStyleSheet(QString("background-color: %1").arg(circle->edgeColors[0].name()));
            connect(colorBtn, &QPushButton::clicked, [circle, colorBtn]()
                    {
            QColor c = QColorDialog::getColor(circle->edgeColors[0], nullptr, "Цвет линии");
            if (c.isValid()) {
                circle->edgeColors[0] = c;
                colorBtn->setStyleSheet(QString("background-color: %1").arg(c.name()));
                circle->update();
            } });
            sideLayout->addRow("Цвет:", colorBtn);

            // Координаты центра (для информации)
            QPointF center = circle->anchorPoint() + circle->centerOffset();
            QLabel *centerLabel = new QLabel(QString("Центр: (%1, %2)")
                                                 .arg(center.x(), 0, 'f', 0)
                                                 .arg(center.y(), 0, 'f', 0));
            sideLayout->addRow("Позиция:", centerLabel);
        }
        else
        {
            
            // Для остальных фигур (многоугольников)
            // Толщина
            QSpinBox *widthSpin = new QSpinBox;
            widthSpin->setRange(1, 30);
            widthSpin->setValue(m_currentShape->edgeWidths[i]);
            connect(widthSpin, QOverload<int>::of(&QSpinBox::valueChanged), [this, i](int val)
                    {
            if (m_currentShape) {
                m_currentShape->edgeWidths[i] = val;
                m_currentShape->update();
            } });
            sideLayout->addRow("Толщина:", widthSpin);

            // Цвет
            QPushButton *colorBtn = new QPushButton;
            colorBtn->setFixedSize(60, 25);
            colorBtn->setStyleSheet(QString("background-color: %1").arg(m_currentShape->edgeColors[i].name()));
            connect(colorBtn, &QPushButton::clicked, [this, i, colorBtn]()
                    {
            QColor c = QColorDialog::getColor(m_currentShape->edgeColors[i], this,
                                              QString("Цвет стороны %1").arg(i+1));
            if (c.isValid()) {
                m_currentShape->edgeColors[i] = c;
                colorBtn->setStyleSheet(QString("background-color: %1").arg(c.name()));
                m_currentShape->update();
            } });
            sideLayout->addRow("Цвет:", colorBtn);

            // Длина
            QDoubleSpinBox *lengthSpin = new QDoubleSpinBox;
            lengthSpin->setRange(1, 1000);
            lengthSpin->setValue(m_currentShape->sideLength(i));
            connect(lengthSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [this, i](double val)
                    {
            if (m_currentShape) {
                m_currentShape->setSideLength(i, val);
                updatePropertyValues();
            } });
            sideLayout->addRow("Длина:", lengthSpin);

            // Угол при следующей вершине
            int n = m_currentShape->sideCount();
            QDoubleSpinBox *angleSpin = new QDoubleSpinBox;
            angleSpin->setRange(0, 360);
            angleSpin->setValue(m_currentShape->vertexAngle((i + 1) % n));
            connect(angleSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [this, i, n](double val)
                    {
            if (m_currentShape) {
                m_currentShape->setVertexAngle((i+1) % n, val);
                updatePropertyValues();
            } });
            sideLayout->addRow("Угол:", angleSpin);

            // Координаты вершин
            int next = (i + 1) % sides;
            QString coordStr = QString("V%1: (%2, %3)   V%4: (%5, %6)")
                                   .arg(i + 1)
                                   .arg(m_currentShape->points()[i].x(), 0, 'f', 0)
                                   .arg(m_currentShape->points()[i].y(), 0, 'f', 0)
                                   .arg(next + 1)
                                   .arg(m_currentShape->points()[next].x(), 0, 'f', 0)
                                   .arg(m_currentShape->points()[next].y(), 0, 'f', 0);
            QLabel *coordLabel = new QLabel(coordStr);
            coordLabel->setWordWrap(true);
            coordLabel->setMinimumWidth(200);
            coordLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);
            sideLayout->addRow("Вершины:", coordLabel);

            updateGeometry();
        }

        sideBox->setLayout(sideLayout);
        mainLayout->addWidget(sideBox);
    }
    mainLayout->addStretch();
}
*/

void MainWindow::updatePropertiesPanel()
{
    if (!m_currentShape || !m_propertiesPanel) return;

    // Полностью удаляем все старые виджеты
    qDeleteAll(m_propertiesPanel->children());

    QVBoxLayout *mainLayout = new QVBoxLayout(m_propertiesPanel);
    m_propertiesPanel->setLayout(mainLayout);

    // -------------------- Точка привязки --------------------
    QGroupBox *anchorBox = new QGroupBox("Точка привязки");
    QVBoxLayout *anchorLayout = new QVBoxLayout;

    QLabel *anchorCoordsLabel = new QLabel(QString("Текущая: X=%1  Y=%2")
        .arg(m_currentShape->anchorPoint().x(), 0, 'f', 0)
        .arg(m_currentShape->anchorPoint().y(), 0, 'f', 0));
    anchorLayout->addWidget(anchorCoordsLabel);

    QPointF center = m_currentShape->center();
    QLabel *centerCoordsLabel = new QLabel(QString("Центр: X=%1  Y=%2")
        .arg(center.x(), 0, 'f', 0)
        .arg(center.y(), 0, 'f', 0));
    anchorLayout->addWidget(centerCoordsLabel);

    QHBoxLayout *spinLayout = new QHBoxLayout;
    QSpinBox *anchorXSpin = new QSpinBox;
    QSpinBox *anchorYSpin = new QSpinBox;
    anchorXSpin->setRange(-10000, 10000);
    anchorYSpin->setRange(-10000, 10000);
    anchorXSpin->setValue(m_currentShape->anchorPoint().x());
    anchorYSpin->setValue(m_currentShape->anchorPoint().y());
    spinLayout->addWidget(new QLabel("X:"));
    spinLayout->addWidget(anchorXSpin);
    spinLayout->addWidget(new QLabel("Y:"));
    spinLayout->addWidget(anchorYSpin);
    anchorLayout->addLayout(spinLayout);

    anchorBox->setLayout(anchorLayout);
    mainLayout->addWidget(anchorBox);

    // -------------------- Заливка --------------------
    QGroupBox *fillBox = new QGroupBox("Заливка");
    QVBoxLayout *fillLayout = new QVBoxLayout;

    QCheckBox *fillCheck = new QCheckBox("Включить заливку");
    fillCheck->setChecked(m_currentShape->fill);
    fillLayout->addWidget(fillCheck);

    QHBoxLayout *colorLayout = new QHBoxLayout;
    colorLayout->addWidget(new QLabel("Цвет:"));
    QPushButton *fillColorBtn = new QPushButton;
    fillColorBtn->setFixedSize(60, 25);
    fillColorBtn->setStyleSheet(QString("background-color: %1").arg(m_currentShape->fillColor.name()));
    QObject::connect(fillColorBtn, &QPushButton::clicked, [fillColorBtn]() {
        QColor c = QColorDialog::getColor(fillColorBtn->palette().color(QPalette::Button), nullptr, "Цвет заливки");
        if (c.isValid()) {
            fillColorBtn->setStyleSheet(QString("background-color: %1").arg(c.name()));
        }
    });
    colorLayout->addWidget(fillColorBtn);
    colorLayout->addStretch();
    fillLayout->addLayout(colorLayout);

    fillBox->setLayout(fillLayout);
    mainLayout->addWidget(fillBox);

    // -------------------- Определяем тип фигуры и создаём соответствующие поля --------------------
    CircleShape *circle = dynamic_cast<CircleShape*>(m_currentShape);
    struct SideWidgets {
        int index;
        QSpinBox *widthSpin;
        QPushButton *colorBtn;
        QDoubleSpinBox *lengthSpin;
        QDoubleSpinBox *angleSpin;
    };
    QVector<SideWidgets> sideWidgets;

    // Переменные для круга
    QDoubleSpinBox *radiusSpin = nullptr;
    QSpinBox *circleWidthSpin = nullptr;
    QPushButton *circleColorBtn = nullptr;

    if (circle) {
        // -------------------- Круг --------------------
        QGroupBox *circleBox = new QGroupBox("Параметры круга");
        QFormLayout *circleLayout = new QFormLayout;

        radiusSpin = new QDoubleSpinBox;
        radiusSpin->setRange(1, 10000);
        radiusSpin->setValue(circle->radius());
        circleLayout->addRow("Радиус:", radiusSpin);

        QDoubleSpinBox *circumSpin = new QDoubleSpinBox;
        circumSpin->setRange(1, 10000);
        circumSpin->setValue(2 * M_PI * circle->radius());
        circumSpin->setReadOnly(true);
        circleLayout->addRow("Длина окр.:", circumSpin);

        circleWidthSpin = new QSpinBox;
        circleWidthSpin->setRange(1, 100);
        circleWidthSpin->setValue(circle->edgeWidths[0]);
        circleLayout->addRow("Толщина:", circleWidthSpin);

        circleColorBtn = new QPushButton;
        circleColorBtn->setFixedSize(60, 25);
        circleColorBtn->setStyleSheet(QString("background-color: %1").arg(circle->edgeColors[0].name()));
        QObject::connect(circleColorBtn, &QPushButton::clicked, [circleColorBtn]() {
            QColor c = QColorDialog::getColor(circleColorBtn->palette().color(QPalette::Button), nullptr, "Цвет линии");
            if (c.isValid()) {
                circleColorBtn->setStyleSheet(QString("background-color: %1").arg(c.name()));
            }
        });
        circleLayout->addRow("Цвет:", circleColorBtn);

        // Координаты центра (информация)
        QPointF center = circle->anchorPoint() + circle->centerOffset();
        QLabel *centerLabel = new QLabel(QString("Центр: (%1, %2)")
                                             .arg(center.x(), 0, 'f', 0)
                                             .arg(center.y(), 0, 'f', 0));
        circleLayout->addRow("Позиция:", centerLabel);

        circleBox->setLayout(circleLayout);
        mainLayout->addWidget(circleBox);
    }
    else {
        // -------------------- Многоугольник --------------------
        int sides = m_currentShape->sideCount();
        // Сохраняем текущие значения для последующего сравнения
        QVector<qreal> oldLengths(sides);
        QVector<qreal> oldAngles(sides);
        for (int i = 0; i < sides; ++i) {
            oldLengths[i] = m_currentShape->sideLength(i);
            int n = m_currentShape->sideCount();
            oldAngles[i] = m_currentShape->vertexAngle((i + 1) % n);
        }

        for (int i = 0; i < sides; ++i) {
            QGroupBox *sideBox = new QGroupBox(QString("Сторона %1").arg(i + 1));
            QFormLayout *sideLayout = new QFormLayout;

            // Толщина
            QSpinBox *widthSpin = new QSpinBox;
            widthSpin->setRange(1, 100);
            widthSpin->setValue(m_currentShape->edgeWidths[i]);
            sideLayout->addRow("Толщина:", widthSpin);

            // Цвет
            QPushButton *colorBtn = new QPushButton;
            colorBtn->setFixedSize(60, 25);
            colorBtn->setStyleSheet(QString("background-color: %1").arg(m_currentShape->edgeColors[i].name()));
            QObject::connect(colorBtn, &QPushButton::clicked, [colorBtn]() {
                QColor c = QColorDialog::getColor(colorBtn->palette().color(QPalette::Button), nullptr, "Цвет стороны");
                if (c.isValid()) {
                    colorBtn->setStyleSheet(QString("background-color: %1").arg(c.name()));
                }
            });
            sideLayout->addRow("Цвет:", colorBtn);

            // Длина
            QDoubleSpinBox *lengthSpin = new QDoubleSpinBox;
            lengthSpin->setRange(1, 10000);
            lengthSpin->setValue(oldLengths[i]);
            sideLayout->addRow("Длина:", lengthSpin);

            // Угол при следующей вершине
            int n = m_currentShape->sideCount();
            QDoubleSpinBox *angleSpin = new QDoubleSpinBox;
            angleSpin->setRange(0, 360);
            angleSpin->setValue(oldAngles[i]);
            sideLayout->addRow("Угол при вершине:", angleSpin);

            // Координаты вершин (информация)
            int next = (i + 1) % sides;
            QString coordStr = QString("V%1: (%2, %3)   V%4: (%5, %6)")
                                   .arg(i + 1)
                                   .arg(m_currentShape->points()[i].x(), 0, 'f', 0)
                                   .arg(m_currentShape->points()[i].y(), 0, 'f', 0)
                                   .arg(next + 1)
                                   .arg(m_currentShape->points()[next].x(), 0, 'f', 0)
                                   .arg(m_currentShape->points()[next].y(), 0, 'f', 0);
            QLabel *coordLabel = new QLabel(coordStr);
            coordLabel->setWordWrap(true);
            coordLabel->setMinimumWidth(200);
            coordLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);
            sideLayout->addRow("Вершины:", coordLabel);

            sideBox->setLayout(sideLayout);
            mainLayout->addWidget(sideBox);

            sideWidgets.append({i, widthSpin, colorBtn, lengthSpin, angleSpin});
        }
    }

    // -------------------- Кнопка "Применить" --------------------
QPushButton *applyBtn = new QPushButton("Применить");
applyBtn->setStyleSheet("QPushButton { background-color: lightgreen; font-weight: bold; }");
QObject::connect(applyBtn, &QPushButton::clicked,
    [this, circle, radiusSpin, circleWidthSpin, circleColorBtn,
     anchorXSpin, anchorYSpin, fillCheck, fillColorBtn,
     sideWidgets]()
{
    if (!m_currentShape) return;

    // ---- Применить точку привязки (только если изменилась) ----
    QPointF newAnchor(anchorXSpin->value(), anchorYSpin->value());
    if (newAnchor != m_currentShape->anchorPoint()) {
        if (m_currentShape->hitTest(newAnchor)) {
            m_currentShape->moveAnchor(newAnchor);
        } else {
            QMessageBox::warning(this, "Ошибка", "Точка привязки должна находиться внутри фигуры.");
        }
    }

    // ---- Применить заливку (только если изменилась) ----
    bool fillChanged = fillCheck->isChecked() != m_currentShape->fill;
    QColor newFillColor = fillColorBtn->palette().color(QPalette::Button);
    bool fillColorChanged = newFillColor != m_currentShape->fillColor;
    if (fillChanged || fillColorChanged) {
        m_currentShape->fill = fillCheck->isChecked();
        m_currentShape->fillColor = newFillColor;
        m_currentShape->update();
    }

    // ---- Применить параметры в зависимости от типа ----
    if (circle) {
        // Круг
        bool changed = false;
        if (radiusSpin && !qFuzzyCompare(radiusSpin->value(), circle->radius())) {
            circle->setRadius(radiusSpin->value());
            changed = true;
        }
        if (circleWidthSpin && circleWidthSpin->value() != circle->edgeWidths[0]) {
            circle->setLineWidth(circleWidthSpin->value());
            changed = true;
        }
        if (circleColorBtn) {
            QColor newColor = circleColorBtn->palette().color(QPalette::Button);
            if (newColor != circle->edgeColors[0]) {
                circle->edgeColors[0] = newColor;
                changed = true;
            }
        }
        if (changed) circle->update();
    }
    else {
        // Многоугольник – применяем только реально изменившиеся параметры
        for (const auto &sw : sideWidgets) {
            // Толщина
            if (sw.widthSpin->value() != m_currentShape->edgeWidths[sw.index]) {
                m_currentShape->setEdgeWidth(sw.index, sw.widthSpin->value());
            }

            // Цвет
            QColor newColor = sw.colorBtn->palette().color(QPalette::Button);
            if (newColor != m_currentShape->edgeColors[sw.index]) {
                m_currentShape->edgeColors[sw.index] = newColor;
            }

            // Длина (допуск 0.01, чтобы избежать дребезга)
            qreal newLen = sw.lengthSpin->value();
            qreal oldLen = m_currentShape->sideLength(sw.index);
            if (qAbs(newLen - oldLen) > 0.01) {
                m_currentShape->setSideLength(sw.index, newLen);
            }

            // Угол (допуск 0.01)
            int n = m_currentShape->sideCount();
            qreal newAng = sw.angleSpin->value();
            qreal oldAng = m_currentShape->vertexAngle((sw.index + 1) % n);
            if (qAbs(newAng - oldAng) > 0.01) {
                m_currentShape->setVertexAngle((sw.index + 1) % n, newAng);
            }
        }
    }

    // Пересоздать панель свойств, чтобы отобразить новые значения
    updatePropertiesPanel();
});

mainLayout->addWidget(applyBtn);
mainLayout->addStretch();
}

void MainWindow::updatePropertyValues()
{
    if (!m_currentShape || !m_propertiesPanel)
        return;
    if (m_anchorCoordsLabel)
        m_anchorCoordsLabel->setText(QString("Текущая: X=%1 Y=%2")
                                         .arg(m_currentShape->anchorPoint().x())
                                         .arg(m_currentShape->anchorPoint().y()));
    if (m_centerCoordsLabel)
    {
        QPointF c = m_currentShape->center();
        m_centerCoordsLabel->setText(QString("Центр: X=%1 Y=%2").arg(c.x()).arg(c.y()));
    }
    if (m_anchorXSpin && m_anchorYSpin)
    {
        m_anchorXSpin->setValue(m_currentShape->anchorPoint().x());
        m_anchorYSpin->setValue(m_currentShape->anchorPoint().y());
    }
}

void MainWindow::applyAnchorPoint()
{
    if (!m_currentShape)
        return;
    int x = m_anchorXSpin->value();
    int y = m_anchorYSpin->value();
    QPointF newAnchor(x, y);
    // Проверка, что точка внутри фигуры (можно оставить)
    if (m_currentShape->hitTest(newAnchor))
    {
        m_currentShape->moveAnchor(newAnchor);
        updatePropertiesPanel(); // обновить метки
    }
    else
    {
        QMessageBox::warning(this, "Ошибка", "Точка привязки должна находиться внутри фигуры.");
    }
}

/*
void MainWindow::deleteSelectedShape()
{
    if (!m_currentShape) return;

    // Проверяем, находится ли фигура внутри группы
    GroupShape *parentGroup = nullptr;
    for (QGraphicsItem *item : m_scene->items()) {
        GroupShape *group = dynamic_cast<GroupShape*>(item);
        if (group && group->contains(m_currentShape)) {
            parentGroup = group;
            break;
        }
    }

    if (parentGroup) {
        // Фигура внутри группы – показываем диалог выбора
        QMessageBox msgBox;
        msgBox.setWindowTitle("Удаление");
        msgBox.setText("Фигура находится в группе. Что сделать?");
        QPushButton *removeFromGroupBtn = msgBox.addButton("Удалить из группы", QMessageBox::ActionRole);
        QPushButton *deleteFromSceneBtn = msgBox.addButton("Удалить с холста", QMessageBox::ActionRole);
        msgBox.addButton(QMessageBox::Cancel);

        msgBox.exec();

        if (msgBox.clickedButton() == removeFromGroupBtn) {
    // Убираем фигуру из группы
    qDebug() << "parentGroup:" << parentGroup << "m_currentShape:" << m_currentShape;
    parentGroup->removeChild(m_currentShape);

    // Важно: фигура могла быть удалена со сцены ранее, поэтому добавляем её обратно
    m_scene->addItem(m_currentShape);

    // Обновляем прототип группы в меню (после изменения состава)
    QString groupName = parentGroup->getName();
    if (m_shapeCreators.contains(groupName)) {
        Shape *newPrototype = parentGroup->clone(parentGroup->anchorPoint());
        m_shapeCreators[groupName] = [newPrototype](const QPointF &c) {
            return newPrototype->clone(c);
        };
    }

    // Снимаем выделение со всех объектов
    clearSelection();

    // Выделяем только эту фигуру
    m_selectedShapes.append(m_currentShape);
    m_currentShape->setSelected(true);

    m_propertiesDock->show();
    updatePropertiesPanel();
    return;
}
        else if (msgBox.clickedButton() == deleteFromSceneBtn) {
            // Удаляем фигуру с холста и из группы
            if (parentGroup) {
                parentGroup->removeChild(m_currentShape);
            }
            // Убираем фигуру из выделения
            m_selectedShapes.removeOne(m_currentShape);
            m_scene->removeItem(m_currentShape);
            delete m_currentShape;
            m_currentShape = nullptr;

            // Сбрасываем выделение
            clearSelection();

            // Выделяем группу
            if (parentGroup) {
                m_selectedShapes.append(parentGroup);
                parentGroup->setSelected(true);
                m_currentShape = parentGroup;
                m_propertiesDock->show();
                updatePropertiesPanel();
            } else {
                m_propertiesDock->hide();
            }
            return;
        }
        else {
            // Отмена
            return;
        }
    }

    // Обычное удаление (фигура не в группе)
    m_scene->removeItem(m_currentShape);
    delete m_currentShape;
    m_currentShape = nullptr;
    m_selectedShapes.clear();
    m_propertiesDock->hide();
}
*/

void MainWindow::deleteSelectedShape()
{
    if (!m_currentShape) return;

    // Проверяем, находится ли фигура внутри группы
    GroupShape *parentGroup = nullptr;
    for (QGraphicsItem *item : m_scene->items()) {
        GroupShape *group = dynamic_cast<GroupShape*>(item);
        if (group && group->contains(m_currentShape)) {
            parentGroup = group;
            break;
        }
    }

    if (parentGroup) {
        // Фигура внутри группы – показываем диалог выбора
        QMessageBox msgBox;
        msgBox.setWindowTitle("Удаление");
        msgBox.setText("Фигура находится в группе. Что сделать?");
        QPushButton *removeFromGroupBtn = msgBox.addButton("Удалить из группы", QMessageBox::ActionRole);
        QPushButton *deleteFromSceneBtn = msgBox.addButton("Удалить с холста", QMessageBox::ActionRole);
        msgBox.addButton(QMessageBox::Cancel);

        msgBox.exec();

        if (msgBox.clickedButton() == removeFromGroupBtn) {
            // Убираем фигуру из группы, но оставляем на сцене
            parentGroup->removeChild(m_currentShape);

            // Возвращаем фигуру на сцену как самостоятельный объект
            m_scene->addItem(m_currentShape);
            // Добавляем её в общий массив, если ещё не там (например, она была только в группе)
            if (!m_allShapes.contains(m_currentShape)) {
                m_allShapes.append(m_currentShape);
            }

            // Обновляем прототип группы в меню, если она там есть
            QString groupName = parentGroup->getName();
            if (m_shapeCreators.contains(groupName)) {
                Shape *newPrototype = parentGroup->clone(parentGroup->anchorPoint());
                m_shapeCreators[groupName] = [newPrototype](const QPointF &c) {
                    return newPrototype->clone(c);
                };
            }

            // Сбрасываем выделение со всех объектов
            clearSelection();

            // Выделяем только эту фигуру
            m_selectedShapes.append(m_currentShape);
            m_currentShape->setSelected(true);
            m_propertiesDock->show();
            updatePropertiesPanel();
            updateLayersList();  // обновить боковую панель
            return;
        }
        else if (msgBox.clickedButton() == deleteFromSceneBtn) {
            // Удаляем фигуру с холста и из группы
            parentGroup->removeChild(m_currentShape);
            m_scene->removeItem(m_currentShape);
            // Удаляем из общего массива, если там была
            m_allShapes.removeOne(m_currentShape);
            delete m_currentShape;
            m_currentShape = nullptr;

            // Сбрасываем выделение
            clearSelection();

            // Выделяем группу
            if (parentGroup) {
                m_selectedShapes.append(parentGroup);
                parentGroup->setSelected(true);
                m_currentShape = parentGroup;
                m_propertiesDock->show();
                updatePropertiesPanel();
            } else {
                m_propertiesDock->hide();
            }
            updateLayersList();  // обновить боковую панель
            return;
        }
        else {
            // Отмена
            return;
        }
    }

    // Обычное удаление (фигура не в группе)
    m_scene->removeItem(m_currentShape);
    m_allShapes.removeOne(m_currentShape);  // удалить из общего массива
    delete m_currentShape;
    m_currentShape = nullptr;
    m_selectedShapes.clear();
    m_propertiesDock->hide();
    updateLayersList();  // обновить боковую панель
}

void MainWindow::addShapeToMenu(Shape *shape)
{
    QString name;
    if (CustomShape *cs = dynamic_cast<CustomShape*>(shape))
        name = cs->getName();
    else if (GroupShape *gs = dynamic_cast<GroupShape*>(shape))
        name = gs->getName();
    else
        return;

    // Создаём клон для сохранения в меню (прототип)
    Shape *prototype = shape->clone(shape->anchorPoint());

    QAction *action = m_shapeMenu->addAction(name);
    connect(action, &QAction::triggered, this, &MainWindow::createShapeFromMenu);

    // Сохраняем прототип в фабрику
    m_shapeCreators[name] = [prototype](const QPointF &c) -> Shape* {
        return prototype->clone(c);
    };
}

void MainWindow::mergeSelectedShapes()

{
    if (m_selectedShapes.size() < 2)
    {
        QMessageBox::warning(this, "Объединение", "Выделите как минимум две фигуры (с Shift).");
        return;
    }

    QVector<QPointF> allPoints;
    for (Shape *shape : m_selectedShapes)
    {
        if (dynamic_cast<CircleShape *>(shape))
        {
            CircleShape *circle = static_cast<CircleShape *>(shape);
            QPointF center = circle->anchorPoint() + circle->centerOffset(); // абсолютный центр
            qreal r = circle->radius();
            int numPoints = 16; // количество точек аппроксимации
            for (int j = 0; j < numPoints; ++j)
            {
                qreal angle = 2 * M_PI * j / numPoints;
                allPoints.append(center + QPointF(r * cos(angle), r * sin(angle)));
            }
        }
        else
        {
            allPoints.append(shape->points());
        }
    }

    QVector<QPointF> hull = convexHull(allPoints);
    if (hull.size() < 3)
    {
        QMessageBox::warning(this, "Ошибка", "Не удалось построить фигуру (менее 3 точек).");
        return;
    }

    QString name = QInputDialog::getText(this, "Имя фигуры", "Введите название новой фигуры:");
    if (name.isEmpty())
        return;

    QPointF center(0, 0);
    for (const QPointF &p : hull)
        center += p;
    center /= hull.size();

    QVector<QPointF> localVerts;
    for (const QPointF &p : hull)
        localVerts.append(p - center);

    CustomShape *newShape = new CustomShape(center, localVerts, name);

    // Удаляем старые фигуры
    for (Shape *shape : m_selectedShapes)
    {
        m_scene->removeItem(shape);
        delete shape;
    }
    m_selectedShapes.clear();

    addShape(newShape);
    addShapeToMenu(newShape);
}

void MainWindow::ungroupSelectedShape()
{
    if (!m_currentShape) return;
    GroupShape *group = dynamic_cast<GroupShape*>(m_currentShape);
    if (!group) {
        QMessageBox::information(this, "Разгруппировка", "Выделенная фигура не является группой.");
        return;
    }

    // Забираем детей у группы
    QVector<Shape*> children = group->takeChildren();

    // Добавляем детей на сцену и в общий массив
    for (Shape *child : children) {
        m_scene->addItem(child);
        m_allShapes.append(child);
    }

    // Удаляем группу из сцены и из общего массива
    m_scene->removeItem(group);
    m_allShapes.removeOne(group);
    delete group;

    // Сбрасываем выделение
    clearSelection();
    m_currentShape = nullptr;
    m_propertiesDock->hide();

    // Обновляем боковую панель
    updateLayersList();
}

void MainWindow::groupSelectedShapes()
{
    if (m_selectedShapes.size() < 2) {
        QMessageBox::warning(this, "Группировка", "Выделите как минимум две фигуры.");
        return;
    }

    // Проверяем, есть ли среди выделенных группа
    GroupShape *existingGroup = nullptr;
    QVector<Shape*> otherShapes;
    for (Shape *shape : m_selectedShapes) {
        GroupShape *g = dynamic_cast<GroupShape*>(shape);
        if (g) {
            existingGroup = g;
        } else {
            otherShapes.append(shape);
        }
    }

    if (existingGroup && !otherShapes.isEmpty()) {
        // Есть группа и другие фигуры – предлагаем добавить в группу или создать новую
        QMessageBox msgBox;
        msgBox.setWindowTitle("Группировка");
        msgBox.setText("Выделены группа и другие фигуры. Что сделать?");
        QPushButton *addBtn = msgBox.addButton("Добавить в группу", QMessageBox::ActionRole);
        QPushButton *newGroupBtn = msgBox.addButton("Создать новую группу", QMessageBox::ActionRole);
        msgBox.addButton(QMessageBox::Cancel);

        msgBox.exec();

        if (msgBox.clickedButton() == addBtn) {
            // Добавляем фигуры в существующую группу
            for (Shape *shape : otherShapes) {
                existingGroup->addChild(shape);
                m_scene->removeItem(shape);      // убираем со сцены как отдельные объекты
                m_allShapes.removeOne(shape);    // удаляем из общего массива
            }
            // Обновляем прототип группы в меню
            QString name = existingGroup->getName();
            if (m_shapeCreators.contains(name)) {
                Shape *newPrototype = existingGroup->clone(existingGroup->anchorPoint());
                m_shapeCreators[name] = [newPrototype](const QPointF &c) -> Shape* {
                    return newPrototype->clone(c);
                };
            }
            // Выделяем обновлённую группу
            clearSelection();
            m_selectedShapes.append(existingGroup);
            existingGroup->setSelected(true);
            m_currentShape = existingGroup;
            m_propertiesDock->show();
            updatePropertiesPanel();
            updateLayersList();   // обновить боковую панель
            return;
        } else if (msgBox.clickedButton() == newGroupBtn) {
            // Создаём новую группу
            createNewGroupFromSelected();
            updateLayersList();   // обновить боковую панель (если createNewGroupFromSelected уже вызывает – можно убрать)
            return;
        } else {
            return;
        }
    }

    // Иначе создаём новую группу из всех выделенных
    createNewGroupFromSelected();
    updateLayersList();   // обновить боковую панель
}

void MainWindow::createNewGroupFromSelected()
{
    if (m_selectedShapes.size() < 2) return;

    QPointF center(0,0);
    for (Shape *shape : m_selectedShapes)
        center += shape->boundingRect().center();
    center /= m_selectedShapes.size();

    QString name = QInputDialog::getText(this, "Имя группы", "Введите название новой группы:");
    if (name.isEmpty()) return;

    QVector<Shape*> selected = m_selectedShapes;

    for (Shape *shape : selected) {
        m_scene->removeItem(shape);
        m_allShapes.removeOne(shape);
    }

    GroupShape *group = new GroupShape(center, selected, name);
    m_scene->addItem(group);
    m_allShapes.append(group);

    clearSelection();
    m_selectedShapes.append(group);
    group->setSelected(true);
    m_currentShape = group;
    m_propertiesDock->show();
    updatePropertiesPanel();
    updateLayersList();
}

void MainWindow::createGroupFromSelection()
{
    if (m_selectedShapes.size() < 2) {
        QMessageBox::warning(this, "Группировка", "Выделите как минимум две фигуры (с Shift).");
        return;
    }

    QPointF center(0,0);
    for (Shape *shape : m_selectedShapes)
        center += shape->boundingRect().center();
    center /= m_selectedShapes.size();

    QString name = QInputDialog::getText(this, "Имя группы", "Введите название новой группы:");
    if (name.isEmpty()) return;

    QVector<Shape*> selected = m_selectedShapes; // копия

    for (Shape *shape : selected)
        m_scene->removeItem(shape);

    GroupShape *group = new GroupShape(center, selected, name);
    m_scene->addItem(group);

    for (Shape *s : m_selectedShapes)
        s->setSelected(false);
    m_selectedShapes.clear();
    m_selectedShapes.append(group);
    group->setSelected(true);
    m_currentShape = group;
    m_propertiesDock->show();
    updatePropertiesPanel();

    addShapeToMenu(group);  // <-- добавили группу в меню
}

void MainWindow::createRegularPolygon()

{
    bool ok;
    int sides = QInputDialog::getInt(this, "Правильный многоугольник",
                                      "Количество сторон (3-20):", 6, 3, 20, 1, &ok);
    if (!ok) return;

    double radius = QInputDialog::getDouble(this, "Правильный многоугольник",
                                            "Радиус (в пикселях):", 100, 10, 500, 1, &ok);
    if (!ok) return;

    QPointF center = m_scene->sceneRect().center();
    QVector<QPointF> verts;
    for (int i = 0; i < sides; ++i) {
        double angle = 2 * M_PI * i / sides - M_PI / 2; // первая вершина сверху
        verts.append(QPointF(radius * cos(angle), radius * sin(angle)));
    }
    PolygonShape *shape = new PolygonShape(center, verts);
    addShape(shape);
}

// Начать резиновое выделение
void MainWindow::startRubberBand(const QPoint &pos, Qt::KeyboardModifiers modifiers)
{
    m_rubberBandActive = true;
    m_rubberBandStart = m_view->mapToScene(pos);
    if (!(modifiers & Qt::ShiftModifier)) {
        // Если Shift не нажат, сбрасываем текущее выделение
        clearSelection();
    }
    // Создаём прямоугольник
    if (!m_rubberBandRect) {
        m_rubberBandRect = new QGraphicsRectItem();
        m_rubberBandRect->setPen(QPen(Qt::blue, 1, Qt::DashLine));
        m_rubberBandRect->setBrush(QBrush(QColor(0, 0, 255, 50))); // полупрозрачный голубой
        m_scene->addItem(m_rubberBandRect);
    }
    m_rubberBandRect->setRect(QRectF(m_rubberBandStart, m_rubberBandStart));
    m_rubberBandRect->show();
}

// Обновить прямоугольник
void MainWindow::updateRubberBand(const QPoint &pos)
{
    QPointF current = m_view->mapToScene(pos);
    QRectF rect(m_rubberBandStart, current);
    m_rubberBandRect->setRect(rect.normalized());
}

// Завершить резиновое выделение
void MainWindow::finishRubberBand(Qt::KeyboardModifiers modifiers)
{
    m_rubberBandActive = false;
    if (m_rubberBandRect) {
        QRectF rect = m_rubberBandRect->rect();
        m_rubberBandRect->hide();
        // Находим все фигуры, пересекающие прямоугольник
        QList<QGraphicsItem*> items = m_scene->items(rect, Qt::IntersectsItemBoundingRect);
        QVector<Shape*> shapesInRect;
        for (QGraphicsItem *item : items) {
            Shape *shape = dynamic_cast<Shape*>(item);
            if (shape) shapesInRect.append(shape);
        }

        if (!(modifiers & Qt::ShiftModifier)) {
            // Без Shift – заменяем выделение
            clearSelection();
        }
        // Добавляем найденные фигуры к выделению
        for (Shape *shape : shapesInRect) {
            if (!m_selectedShapes.contains(shape)) {
                m_selectedShapes.append(shape);
                shape->setSelected(true);
            }
        }
        if (!m_selectedShapes.isEmpty()) {
            m_currentShape = m_selectedShapes.first();
            m_propertiesDock->show();
            updatePropertiesPanel();
        } else {
            m_currentShape = nullptr;
            m_propertiesDock->hide();
        }

        delete m_rubberBandRect;
        m_rubberBandRect = nullptr;
    }
}

// Обработка выбора группы
void MainWindow::handleGroupSelection(GroupShape *group, const QPointF &scenePos, Qt::KeyboardModifiers modifiers)
{
    if (modifiers & Qt::ShiftModifier) {
        // Множественное выделение с Shift
        if (m_selectedShapes.contains(group)) {
            m_selectedShapes.removeOne(group);
            group->setSelected(false);
        } else {
            m_selectedShapes.append(group);
            group->setSelected(true);
        }
        updateCurrentFromSelection();
    } else {
        // Обычный клик – выделяем группу
        clearSelection();
        m_selectedShapes.append(group);
        group->setSelected(true);
        m_currentShape = group;
    }
    m_propertiesDock->show();
    updatePropertiesPanel();

    // Определяем операцию (перемещение, изменение размера и т.д.)
    m_activeVertex = group->hitTestVertex(scenePos);
    if (m_activeVertex >= 0) {
        m_isResizing = true;
        m_resizeStartPos = scenePos;
    } else if (group->hitTestAnchor(scenePos)) {
        m_isDraggingAnchor = true;
        m_lastMousePos = scenePos;
    } else {
        Shape::Handle side = group->hitTestHandle(scenePos);
        if (side != Shape::HandleNone) {
            m_resizeSide = side;
            m_isResizingSide = true;
            m_resizeStartPos = scenePos;
        } else {
            m_isDragging = true;
            m_lastMousePos = scenePos;
        }
    }
}

// Обработка выбора обычной фигуры (не группы)
void MainWindow::handleShapeSelection(Shape *shape, const QPointF &scenePos, Qt::KeyboardModifiers modifiers)
{
    if (modifiers & Qt::ShiftModifier) {
        if (m_selectedShapes.contains(shape)) {
            m_selectedShapes.removeOne(shape);
            shape->setSelected(false);
        } else {
            m_selectedShapes.append(shape);
            shape->setSelected(true);
        }
        updateCurrentFromSelection();
    } else {
        clearSelection();
        m_selectedShapes.append(shape);
        shape->setSelected(true);
        m_currentShape = shape;
    }
    m_propertiesDock->show();
    updatePropertiesPanel();

    m_activeVertex = shape->hitTestVertex(scenePos);
    if (m_activeVertex >= 0) {
        m_isResizing = true;
        m_resizeStartPos = scenePos;
    } else if (shape->hitTestAnchor(scenePos)) {
        m_isDraggingAnchor = true;
        m_lastMousePos = scenePos;
    } else {
        Shape::Handle side = shape->hitTestHandle(scenePos);
        if (side != Shape::HandleNone) {
            m_resizeSide = side;
            m_isResizingSide = true;
            m_resizeStartPos = scenePos;
        } else {
            m_isDragging = true;
            m_lastMousePos = scenePos;
        }
    }
    syncSelectionFromScene();
}

// Очистка выделения
/*void MainWindow::clearSelection()
{
    for (Shape *s : m_selectedShapes)
        s->setSelected(false);
    m_selectedShapes.clear();
    if (m_currentShape) {
        m_currentShape->setSelected(false);
        m_currentShape = nullptr;
    }
}*/

void MainWindow::clearSelection()
{
    for (Shape *s : m_selectedShapes)
        s->setSelected(false);
    m_selectedShapes.clear();
    if (m_currentShape) {
        m_currentShape->setSelected(false);
        m_currentShape = nullptr;
    }
    syncSelectionFromScene(); 
}

// Обновить m_currentShape на основе m_selectedShapes
void MainWindow::updateCurrentFromSelection()
{
    if (m_selectedShapes.isEmpty()) {
        m_currentShape = nullptr;
        m_propertiesDock->hide();
    } else {
        if (m_currentShape)
            m_currentShape->setSelected(false);
        m_currentShape = m_selectedShapes.first();
        m_currentShape->setSelected(true);
        m_propertiesDock->show();
        updatePropertiesPanel();
    }
    syncSelectionFromScene();
}

// Завершение трансформации
void MainWindow::finishTransform()
{
    if (m_currentShape)
        m_currentShape->updateRelativePoints();
    m_isResizing = false;
    m_isDragging = false;
    m_isDraggingAnchor = false;
    m_isResizingSide = false;
    m_resizeSide = Shape::HandleNone;
    m_activeVertex = -1;
    if (m_propertiesDock->isVisible())
        updatePropertiesPanel();
}

// Обновление курсора при наведении на хендлы
void MainWindow::updateCursor(const QPointF &scenePos)
{
    Shape::Handle h = m_currentShape->hitTestHandle(scenePos);
    switch (h) {
    case Shape::HandleTopLeft:
    case Shape::HandleBottomRight:
        setCursor(Qt::SizeFDiagCursor);
        break;
    case Shape::HandleTopRight:
    case Shape::HandleBottomLeft:
        setCursor(Qt::SizeBDiagCursor);
        break;
    case Shape::HandleTop:
    case Shape::HandleBottom:
        setCursor(Qt::SizeVerCursor);
        break;
    case Shape::HandleLeft:
    case Shape::HandleRight:
        setCursor(Qt::SizeHorCursor);
        break;
    default:
        unsetCursor();
        break;
    }
}

// Обработка операций перемещения/масштабирования в MouseMove
void MainWindow::handleMoveOperations(QMouseEvent *me, const QPointF &scenePos)
{
    if (m_isResizing && m_currentShape && m_activeVertex >= 0) {
        m_currentShape->moveVertex(m_activeVertex, scenePos);
    } else if (m_isDraggingAnchor && m_currentShape) {
        m_currentShape->moveAnchor(scenePos);
        m_lastMousePos = scenePos;
    } else if (m_isResizingSide && m_currentShape && m_resizeSide != Shape::HandleNone) {
        bool keepAspect = me->modifiers() & Qt::ShiftModifier;
        m_currentShape->scaleBySide(m_resizeSide, m_resizeStartPos, scenePos, keepAspect);
    } else if (m_isDragging && m_currentShape) {
        QPointF delta = scenePos - m_lastMousePos;
        m_currentShape->moveBy(delta.x(), delta.y());
        m_lastMousePos = scenePos;
    }
}

// Обработка нажатия при рисовании ломаной
void MainWindow::handlePolylinePress(const QPointF &scenePos)
{
    if (!m_tempPolyline) {
        m_tempPolyline = new PolylineShape(scenePos);
        m_scene->addItem(m_tempPolyline);
    } else {
        m_tempPolyline->addPoint(scenePos);
        if (m_currentShape)
            m_currentShape->setSelected(false);
        m_currentShape = m_tempPolyline;
        m_currentShape->setSelected(true);
        m_propertiesDock->show();
        updatePropertiesPanel();
    }
    if (m_tempLine) {
        m_scene->removeItem(m_tempLine);
        delete m_tempLine;
        m_tempLine = nullptr;
    }
}

// Обработка движения мыши при рисовании ломаной
void MainWindow::handlePolylineMove(const QPointF &scenePos)
{
    QPointF last = m_tempPolyline->points().last();
    if (!m_tempLine) {
        m_tempLine = m_scene->addLine(QLineF(last, scenePos),
                                      QPen(Qt::gray, 1, Qt::DashLine));
    } else {
        m_tempLine->setLine(QLineF(last, scenePos));
    }
}

void MainWindow::contextMenuEvent(QContextMenuEvent *event)
{
    QPointF scenePos = m_view->mapToScene(event->pos());
    QGraphicsItem *item = m_scene->itemAt(scenePos, m_view->transform());
    Shape *clickedShape = dynamic_cast<Shape*>(item);
    if (!clickedShape) return;

    QMenu menu(this);
    QAction *toFront = menu.addAction("На передний план");
    QAction *toBack = menu.addAction("На задний план");
    QAction *forward = menu.addAction("Вперед");
    QAction *backward = menu.addAction("Назад");

    connect(toFront, &QAction::triggered, this, &MainWindow::bringToFront);
    connect(toBack, &QAction::triggered, this, &MainWindow::sendToBack);
    connect(forward, &QAction::triggered, this, &MainWindow::bringForward);
    connect(backward, &QAction::triggered, this, &MainWindow::sendBackward);

    menu.exec(event->globalPos());
}

void MainWindow::bringToFront()
{
    if (!m_currentShape) return;
    qreal maxZ = 0;
    for (QGraphicsItem *item : m_scene->items()) {
        if (item->zValue() > maxZ) maxZ = item->zValue();
    }
    m_currentShape->setZValue(maxZ + 1);
}

void MainWindow::sendToBack()
{
    if (!m_currentShape) return;
    qreal minZ = 0;
    for (QGraphicsItem *item : m_scene->items()) {
        if (item->zValue() < minZ) minZ = item->zValue();
    }
    m_currentShape->setZValue(minZ - 1);
}

void MainWindow::bringForward()
{
    if (!m_currentShape) return;
    qreal currentZ = m_currentShape->zValue();
    qreal nextZ = currentZ + 1;
    // Ищем фигуру с Z между currentZ и nextZ
    qreal minGap = 1;
    for (QGraphicsItem *item : m_scene->items()) {
        qreal z = item->zValue();
        if (z > currentZ && z - currentZ < minGap) {
            minGap = z - currentZ;
            nextZ = z;
        }
    }
    if (nextZ > currentZ + 0.1) {
        // Меняем Z местами с найденной фигурой
        QGraphicsItem *other = nullptr;
        for (QGraphicsItem *item : m_scene->items()) {
            if (qAbs(item->zValue() - nextZ) < 0.001) {
                other = item;
                break;
            }
        }
        if (other) {
            other->setZValue(currentZ);
        }
    }
    m_currentShape->setZValue(nextZ);
}

void MainWindow::sendBackward()
{
    if (!m_currentShape) return;
    qreal currentZ = m_currentShape->zValue();
    qreal prevZ = currentZ - 1;
    qreal maxGap = -1;
    for (QGraphicsItem *item : m_scene->items()) {
        qreal z = item->zValue();
        if (z < currentZ && z > prevZ) {
            prevZ = z;
            maxGap = currentZ - z;
        }
    }
    if (prevZ < currentZ - 0.1) {
        QGraphicsItem *other = nullptr;
        for (QGraphicsItem *item : m_scene->items()) {
            if (qAbs(item->zValue() - prevZ) < 0.001) {
                other = item;
                break;
            }
        }
        if (other) {
            other->setZValue(currentZ);
        }
    }
    m_currentShape->setZValue(prevZ);
}

void MainWindow::updateLayersList()
{
    m_updatingList = true;
    m_layersList->clear();

    for (Shape *shape : m_allShapes) {
        QString name;
        if (CustomShape *cs = dynamic_cast<CustomShape*>(shape))
            name = cs->getName();
        else if (GroupShape *gs = dynamic_cast<GroupShape*>(shape))
            name = gs->getName();
        else if (CircleShape *cs = dynamic_cast<CircleShape*>(shape))
            name = "Круг";
        else if (PolygonShape *ps = dynamic_cast<PolygonShape*>(shape))
            name = "Многоугольник";
        else if (PolylineShape *ps = dynamic_cast<PolylineShape*>(shape))
            name = "Ломаная";
        else
            name = "Фигура";

        QListWidgetItem *item = new QListWidgetItem(name);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable | Qt::ItemIsEditable);
        item->setCheckState(shape->isSelected() ? Qt::Checked : Qt::Unchecked);
        item->setData(Qt::UserRole, QVariant::fromValue(shape));
        m_layersList->addItem(item);
    }
    m_updatingList = false;
}

void MainWindow::syncSelectionFromScene()
{
    m_updatingList = true;
    for (int i = 0; i < m_layersList->count(); ++i) {
        QListWidgetItem *item = m_layersList->item(i);
        Shape *shape = item->data(Qt::UserRole).value<Shape*>();
        item->setCheckState(shape->isSelected() ? Qt::Checked : Qt::Unchecked);
    }
    m_updatingList = false;
}

void MainWindow::onLayersItemChanged(QListWidgetItem *item)
{
    if (m_updatingList) return;
    Shape *shape = item->data(Qt::UserRole).value<Shape*>();
    bool checked = (item->checkState() == Qt::Checked);

    if (checked) {
        if (!(QApplication::keyboardModifiers() & Qt::ShiftModifier)) {
            for (Shape *s : m_selectedShapes)
                s->setSelected(false);
            m_selectedShapes.clear();
        }
        if (!m_selectedShapes.contains(shape)) {
            m_selectedShapes.append(shape);
            shape->setSelected(true);
        }
    } else {
        m_selectedShapes.removeOne(shape);
        shape->setSelected(false);
    }

    if (m_selectedShapes.isEmpty()) {
        m_currentShape = nullptr;
        m_propertiesDock->hide();
    } else {
        m_currentShape = m_selectedShapes.first();
        m_propertiesDock->show();
        updatePropertiesPanel();
    }
}

void MainWindow::onLayersItemDoubleClicked(QListWidgetItem *item)
{
    m_layersList->editItem(item);
    // Сохранение имени после редактирования
    QMetaObject::Connection *conn = new QMetaObject::Connection;
    *conn = connect(m_layersList, &QListWidget::itemChanged, this, [this, item, conn](QListWidgetItem *changedItem) {
        if (changedItem != item) return;
        QString newName = changedItem->text();
        Shape *shape = changedItem->data(Qt::UserRole).value<Shape*>();
        if (CustomShape *cs = dynamic_cast<CustomShape*>(shape))
            cs->setName(newName);
        else if (GroupShape *gs = dynamic_cast<GroupShape*>(shape))
            gs->setName(newName);
        disconnect(*conn);
        delete conn;
    });
}

void MainWindow::saveScene()
{
    QString fileName = QFileDialog::getSaveFileName(this, "Сохранить сцену", "", "Text files (*.txt)");
    if (fileName.isEmpty()) return;
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return;
    QTextStream out(&file);

    out << m_allShapes.size() << "\n";
    for (Shape *shape : m_allShapes) {
        shape->save(out);
    }
    file.close();
}

void MainWindow::loadScene()
{
    QString fileName = QFileDialog::getOpenFileName(this, "Загрузить сцену", "", "Text files (*.txt)");
    if (fileName.isEmpty()) return;
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return;
    QTextStream in(&file);

    // Очищаем текущую сцену
    for (Shape *shape : m_allShapes) {
        m_scene->removeItem(shape);
        delete shape;
    }
    m_allShapes.clear();
    m_selectedShapes.clear();
    m_currentShape = nullptr;

    int count;
    in >> count; in.readLine();

    for (int i = 0; i < count; ++i) {
        QString typeStr = in.readLine();
        Shape *shape = nullptr;
        if (typeStr == "PolygonShape") {
            shape = new PolygonShape(QPointF(), QVector<QPointF>());
        } else if (typeStr == "CircleShape") {
            shape = new CircleShape(QPointF(), 0);
        } else if (typeStr == "PolylineShape") {
            shape = new PolylineShape(QPointF());
        } else if (typeStr == "GroupShape") {
            shape = new GroupShape(QPointF(), QVector<Shape*>(), "");
        } else {
            // неизвестный тип – пропускаем строку с данными фигуры (но это сложно, упростим)
            // Для простоты можно просто читать до конца файла, но здесь мы предполагаем корректный формат.
            // Лучше вывести предупреждение.
            continue;
        }
        if (shape) {
            shape->load(in);
            m_scene->addItem(shape);
            m_allShapes.append(shape);
        }
    }
    file.close();
    updateLayersList();
    m_propertiesDock->hide();
}


GroupShape* MainWindow::findParentGroup(Shape *shape) const
{
    QList<QGraphicsItem*> allItems = m_scene->items();
    for (QGraphicsItem *item : allItems) {
        GroupShape *group = dynamic_cast<GroupShape*>(item);
        if (group && group->contains(shape))
            return group;
    }
    return nullptr;
}