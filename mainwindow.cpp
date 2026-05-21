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
#include <QLibrary>
#include <QMessageBox>
#include <QCoreApplication> 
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
#include <functional>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QFileDialog>
#include <QFile>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include <cmath>

#include "shape.h"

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

MainWindow::~MainWindow()
{
    
    if (m_tempLine) {
        m_scene->removeItem(m_tempLine);
        delete m_tempLine;
        m_tempLine = nullptr;
    }
    if (m_tempPolyline) {
        m_scene->removeItem(m_tempPolyline);
        if (m_destroyShapeFunc)
            m_destroyShapeFunc(m_tempPolyline);
        else
            m_destroyShapeFunc(m_tempPolyline);
        m_tempPolyline = nullptr;
    }

    // Удаляем все фигуры со сцены и из allShapes
    for (Shape* shape : m_allShapes) {
        m_scene->removeItem(shape);
        if (m_destroyShapeFunc)
            m_destroyShapeFunc(shape);
        else
            m_destroyShapeFunc(shape);
    }
    m_allShapes.clear();
    m_selectedShapes.clear();

    // Выгружаем библиотеку плагина, если была загружена
    if (m_pluginLib) {
        m_pluginLib->unload();
        delete m_pluginLib;
        m_pluginLib = nullptr;
    }
}



void MainWindow::loadPlugin()
{
    if (m_pluginLoaded) {
        QMessageBox::information(this, "Плагин", "Библиотека уже загружена.");
        return;
    }

    // Абсолютный путь к библиотеке – строго рядом с исполняемым файлом
    QString libPath = QCoreApplication::applicationDirPath() + "/libshapes_plugin.so";

    m_pluginLib = new QLibrary(libPath, this);

    if (!m_pluginLib->load()) {
        QMessageBox::critical(this, "Ошибка",
            "Не удалось загрузить библиотеку фигур:\n" + m_pluginLib->errorString() +
            "\nПуть: " + libPath);
        delete m_pluginLib;
        m_pluginLib = nullptr;
        return;
    }

    m_createShapeFunc = (CreateShapeFunc)m_pluginLib->resolve("createShape");
    m_destroyShapeFunc = (DestroyShapeFunc)m_pluginLib->resolve("destroyShape");

    if (!m_createShapeFunc || !m_destroyShapeFunc) {
        QMessageBox::critical(this, "Ошибка",
            "Функции createShape/destroyShape не найдены в плагине.");
        m_pluginLib->unload();
        delete m_pluginLib;
        m_pluginLib = nullptr;
        m_createShapeFunc = nullptr;
        m_destroyShapeFunc = nullptr;
        return;
    }

    m_pluginLoaded = true;

    // Включаем кнопки создания фигур (меню)
    for (QAction* action : m_shapeMenu->actions()) {
        if (!action->isSeparator())
            action->setEnabled(true);
    }

    // Включаем кнопки на панели инструментов: Ломаная, Сгруппировать, Разгруппировать, Объединить
    QList<QPushButton*> buttons = findChildren<QPushButton*>();
    for (QPushButton* btn : buttons) {
        QString text = btn->text();
        if (text == "Ломаная" || text == "Сгруппировать" || text == "Разгруппировать" || text == "Объединить") {
            btn->setEnabled(true);
        }
    }

    QMessageBox::information(this, "Готово", "Плагин фигур загружен успешно.");
}

void MainWindow::setupUi()
{
    resize(1024, 768);
    setWindowTitle("Графический редактор");
}

void MainWindow::createToolBars()
{
    QToolBar *shapeBar = addToolBar("Фигуры");

    // Кнопка "Фигуры" с выпадающим меню
    m_shapeMenuButton = new QToolButton;
    m_shapeMenuButton->setText("Фигуры");
    m_shapeMenuButton->setPopupMode(QToolButton::InstantPopup);
    m_shapeMenu = new QMenu(this);
    m_shapeMenuButton->setMenu(m_shapeMenu);
    shapeBar->addWidget(m_shapeMenuButton);

    // ---------- Стандартные фигуры ----------
    // Прямоугольник
    QAction *rectAction = m_shapeMenu->addAction("Прямоугольник");
    rectAction->setEnabled(false);
    connect(rectAction, &QAction::triggered, this, &MainWindow::createShapeFromMenu);
    m_shapeCreators["Прямоугольник"] = [this](const QPointF &c) -> Shape* {
        if (!m_pluginLoaded) return nullptr;
        Shape *s = m_createShapeFunc("PolygonShape");
        if (s) s->setPolygon(c, {QPointF(-60,-40), QPointF(60,-40), QPointF(60,40), QPointF(-60,40)});
        return s;
    };

    // Треугольник
    QAction *triAction = m_shapeMenu->addAction("Треугольник");
    triAction->setEnabled(false);
    connect(triAction, &QAction::triggered, this, &MainWindow::createShapeFromMenu);
    m_shapeCreators["Треугольник"] = [this](const QPointF &c) -> Shape* {
        if (!m_pluginLoaded) return nullptr;
        Shape *s = m_createShapeFunc("PolygonShape");
        if (s) s->setPolygon(c, {QPointF(0,-52), QPointF(60,26), QPointF(-60,26)});
        return s;
    };

    // Эллипс
    QAction *ellipseAction = m_shapeMenu->addAction("Эллипс");
    ellipseAction->setEnabled(false);
    connect(ellipseAction, &QAction::triggered, this, &MainWindow::createShapeFromMenu);
    m_shapeCreators["Эллипс"] = [this](const QPointF &c) -> Shape* {
        if (!m_pluginLoaded) return nullptr;
        Shape *s = m_createShapeFunc("CircleShape");
        if (s) {
            s->setEllipseWidth(100);
            s->setEllipseHeight(60);
            s->moveAnchor(c);  // центр в точке клика
        }
        return s;
    };

    // Пятиугольник
    QAction *pentAction = m_shapeMenu->addAction("Пятиугольник");
    pentAction->setEnabled(false);
    connect(pentAction, &QAction::triggered, this, &MainWindow::createShapeFromMenu);
    m_shapeCreators["Пятиугольник"] = [this](const QPointF &c) -> Shape* {
        if (!m_pluginLoaded) return nullptr;
        QVector<QPointF> verts;
        for (int i = 0; i < 5; ++i) {
            qreal angle = i * 2 * M_PI / 5 - M_PI / 2;
            verts.append(QPointF(70 * cos(angle), 70 * sin(angle)));
        }
        Shape *s = m_createShapeFunc("PolygonShape");
        if (s) s->setPolygon(c, verts);
        return s;
    };

    // Трапеция
    QAction *trapAction = m_shapeMenu->addAction("Трапеция");
    trapAction->setEnabled(false);
    connect(trapAction, &QAction::triggered, this, &MainWindow::createShapeFromMenu);
    m_shapeCreators["Трапеция"] = [this](const QPointF &c) -> Shape* {
        if (!m_pluginLoaded) return nullptr;
        Shape *s = m_createShapeFunc("PolygonShape");
        if (s) s->setPolygon(c, {QPointF(-40,-40), QPointF(40,-40), QPointF(60,40), QPointF(-60,40)});
        return s;
    };

    // Правильный многоугольник 
    QAction *regularPolyAction = m_shapeMenu->addAction("Правильный многоугольник...");
    rectAction->setEnabled(false);
    m_shapeMenu->addSeparator();
    connect(regularPolyAction, &QAction::triggered, this, &MainWindow::createRegularPolygon);

    // ---------- Кнопка "Ломаная" ----------
    QPushButton *polylineBtn = new QPushButton("Ломаная");
    polylineBtn->setCheckable(true);
    polylineBtn->setEnabled(false);   // неактивна до загрузки плагина
    shapeBar->addWidget(polylineBtn);
    connect(polylineBtn, &QPushButton::toggled, [this](bool checked) {
        m_drawingPolyline = checked;
        if (!checked && m_tempPolyline) {
            m_scene->removeItem(m_tempPolyline);
            m_destroyShapeFunc(m_tempPolyline);
            m_tempPolyline = nullptr;
            if (m_tempLine) {
                m_scene->removeItem(m_tempLine);
                delete m_tempLine;
                m_tempLine = nullptr;
            }
        }
    });

    shapeBar->addSeparator();

    // ---------- Кнопки группировки и объединения ----------
    QPushButton *groupBtn = new QPushButton("Сгруппировать");
    groupBtn->setEnabled(false);
    shapeBar->addWidget(groupBtn);
    connect(groupBtn, &QPushButton::clicked, this, &MainWindow::groupSelectedShapes);

    QPushButton *ungroupBtn = new QPushButton("Разгруппировать");
    ungroupBtn->setEnabled(false);
    shapeBar->addWidget(ungroupBtn);
    connect(ungroupBtn, &QPushButton::clicked, this, &MainWindow::ungroupSelectedShape);

    QPushButton *mergeBtn = new QPushButton("Объединить");
    mergeBtn->setEnabled(false);
    shapeBar->addWidget(mergeBtn);
    connect(mergeBtn, &QPushButton::clicked, this, &MainWindow::mergeSelectedShapes);

    // ---------- Удаление и свойства (доступны всегда) ----------
    QAction *deleteAction = new QAction("Удалить", this);
    deleteAction->setShortcut(QKeySequence::Delete);
    connect(deleteAction, &QAction::triggered, this, &MainWindow::deleteSelectedShape);
    shapeBar->addAction(deleteAction);

    QAction *propAction = new QAction("Свойства", this);
    propAction->setShortcut(Qt::Key_F1);
    connect(propAction, &QAction::triggered, this, &MainWindow::showProperties);
    shapeBar->addAction(propAction);

    shapeBar->addSeparator();

    // ---------- Сохранение и загрузка ----------
    QAction *saveAction = new QAction("Сохранить", this);
    connect(saveAction, &QAction::triggered, this, &MainWindow::saveScene);
    shapeBar->addAction(saveAction);

    QAction *loadAction = new QAction("Загрузить", this);
    connect(loadAction, &QAction::triggered, this, &MainWindow::loadScene);
    shapeBar->addAction(loadAction);

    shapeBar->addSeparator();

    QAction *saveSelAct = new QAction("Сохранить выделенные", this);
    connect(saveSelAct, &QAction::triggered, this, &MainWindow::saveSelectedShapes);
    shapeBar->addAction(saveSelAct);

    QAction *loadShapesAct = new QAction("Загрузить фигуры", this);
    connect(loadShapesAct, &QAction::triggered, this, &MainWindow::loadShapesFromFile);
    shapeBar->addAction(loadShapesAct);

    // ---------- Кнопка загрузки плагина (всегда активна) ----------
    QAction *loadPluginAction = new QAction("Загрузить плагин", this);
    connect(loadPluginAction, &QAction::triggered, this, &MainWindow::loadPlugin);
    shapeBar->addAction(loadPluginAction);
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
    m_layersDock = new QDockWidget("", this);
    m_layersDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    m_layersTree = new QTreeWidget(this); // <-- обязательно передаём this
    m_layersTree->setHeaderLabel("Слои");
    m_layersTree->setSelectionMode(QAbstractItemView::NoSelection);
    connect(m_layersTree, &QTreeWidget::itemChanged, this, &MainWindow::onLayersItemChanged);
    connect(m_layersTree, &QTreeWidget::itemDoubleClicked, this, &MainWindow::onLayersItemDoubleClicked);
    m_layersDock->setWidget(m_layersTree);
    addDockWidget(Qt::LeftDockWidgetArea, m_layersDock);
}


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

            if (m_drawingPolyline) {
                handlePolylinePress(scenePos);
                return true;
            }

    // Получаем все элементы под курсором, отсортированные по Z-порядку (от верхнего к нижнему)
    QList<QGraphicsItem*> items = m_scene->items(scenePos);
    Shape *clickedShape = nullptr;
    Shape *parentGroup = nullptr;


        for (QGraphicsItem *item : items) {
        Shape *shape = dynamic_cast<Shape*>(item);
        if (!shape) continue;
        if (!shape->isGroup()) {
            clickedShape = shape;
            // родительская группа уже установлена через parentGroup()
            parentGroup = shape->parentGroup();
            break;
        }
    }
    if (!clickedShape) {
        for (QGraphicsItem *item : items) {
            Shape *shape = dynamic_cast<Shape*>(item);
            if (shape && shape->isGroup()) {
                clickedShape = shape;
                break;
            }
        }
    }


       if (clickedShape) {
        if (clickedShape->isGroup())
            handleGroupSelection(clickedShape, scenePos, me->modifiers());
        else
            handleShapeSelection(clickedShape, scenePos, me->modifiers());
        return true;
    }
    else {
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
    Shape *group = nullptr;
    for (QGraphicsItem *item : items) {
        Shape *s = dynamic_cast<Shape*>(item);
        if (s && s->isGroup()) {
            group = s;
            break;
        }
    }
    if (group) {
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
qDebug() << "finishPolylineAndAskName before sbros knopki";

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
qDebug() << "finishPolylineAndAskName before zamikaem loma";

    // Замыкаем ломаную
    if (m_tempPolyline->points().size() >= 2) {
        m_tempPolyline->closePolyline();
    }
qDebug() << "finishPolylineAndAskName before zamikaem 3";
    QVector<QPointF> points = m_tempPolyline->points();
    if (points.size() < 2) {
        m_scene->removeItem(m_tempPolyline);
        m_destroyShapeFunc(m_tempPolyline);
        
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

    Shape *newShape = m_createShapeFunc("PolygonShape");
    if (newShape) {
        newShape->setPolygon(center, localVerts);
        newShape->setName(name);
    }
    
    // Если m_currentShape указывает на удаляемую ломаную, обнуляем
    if (m_currentShape == m_tempPolyline)
        m_currentShape = nullptr;

    m_scene->removeItem(m_tempPolyline);
    m_destroyShapeFunc(m_tempPolyline);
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


void MainWindow::updatePropertiesPanel()
{
    if (!m_currentShape || !m_propertiesPanel) return;

    // Удаляем все старые виджеты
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

    struct SideWidgets {
        int index;
        QSpinBox *widthSpin;
        QPushButton *colorBtn;
        QDoubleSpinBox *lengthSpin;
        QDoubleSpinBox *angleSpin;
    };
    QVector<SideWidgets> sideWidgets;

    // Переменные для эллипса (инициализируем нулями, заполним позже)
    QDoubleSpinBox *widthSpin = nullptr;
    QDoubleSpinBox *heightSpin = nullptr;
    QSpinBox *ellipseWidthSpin = nullptr;
    QDoubleSpinBox *rotationSpin = nullptr;
    QPushButton *ellipseColorBtn = nullptr;
    QDoubleSpinBox *focusX = new QDoubleSpinBox;
    QDoubleSpinBox *focusY = new QDoubleSpinBox;
    // убраны неиспользуемые focus1X/Y, focus2X/Y

    bool isEllipse = m_currentShape->isEllipse();

    if (isEllipse) {
        // -------------------- Эллипс --------------------
        QGroupBox *ellipseBox = new QGroupBox("Параметры эллипса");
        QFormLayout *ellipseLayout = new QFormLayout;

        // Ширина
        widthSpin = new QDoubleSpinBox;
        widthSpin->setRange(1, 10000);
        widthSpin->setValue(m_currentShape->ellipseWidth());
        ellipseLayout->addRow("Ширина:", widthSpin);

        // Высота
        heightSpin = new QDoubleSpinBox;
        heightSpin->setRange(1, 10000);
        heightSpin->setValue(m_currentShape->ellipseHeight());
        ellipseLayout->addRow("Высота:", heightSpin);

        // Толщина линии
        ellipseWidthSpin = new QSpinBox;
        ellipseWidthSpin->setRange(1, 100);
        ellipseWidthSpin->setValue(m_currentShape->edgeWidths.value(0, 2));
        ellipseLayout->addRow("Толщина линии:", ellipseWidthSpin);

        // Цвет линии
        ellipseColorBtn = new QPushButton;
        ellipseColorBtn->setFixedSize(60, 25);
        QColor edgeCol = m_currentShape->edgeColors.value(0, Qt::black);
        ellipseColorBtn->setStyleSheet(QString("background-color: %1").arg(edgeCol.name()));
        connect(ellipseColorBtn, &QPushButton::clicked, [ellipseColorBtn]() {
            QColor c = QColorDialog::getColor(ellipseColorBtn->palette().color(QPalette::Button), nullptr, "Цвет линии");
            if (c.isValid()) {
                ellipseColorBtn->setStyleSheet(QString("background-color: %1").arg(c.name()));
            }
        });
        ellipseLayout->addRow("Цвет:", ellipseColorBtn);

        // Угол поворота
        rotationSpin = new QDoubleSpinBox;
        rotationSpin->setRange(0, 360);
        rotationSpin->setValue(m_currentShape->ellipseRotation());
        ellipseLayout->addRow("Угол поворота:", rotationSpin);

        ellipseBox->setLayout(ellipseLayout);
        mainLayout->addWidget(ellipseBox);

        // Фокус (относительно якоря)
        QGroupBox *focusBox = new QGroupBox("Фокус (отн. якоря)");
        QFormLayout *focusLayout = new QFormLayout;

        focusX->setRange(-10000, 10000);
        focusY->setRange(-10000, 10000);
        QPointF relFocus = m_currentShape->relativeWorldFocus1();
        focusX->setValue(relFocus.x());
        focusY->setValue(relFocus.y());

        focusLayout->addRow("Фокус X:", focusX);
        focusLayout->addRow("Фокус Y:", focusY);

        QPushButton *applyFocusBtn = new QPushButton("Применить фокусы");
        applyFocusBtn->setStyleSheet("QPushButton { background-color: lightblue; }");
        connect(applyFocusBtn, &QPushButton::clicked, this, [this, focusX, focusY, widthSpin, heightSpin, rotationSpin]() {
            if (!m_currentShape || !m_currentShape->isEllipse()) return;
            m_currentShape->setRelativeWorldFocus1(QPointF(focusX->value(), focusY->value()));
            // синхронизируем поля
            widthSpin->setValue(m_currentShape->ellipseWidth());
            heightSpin->setValue(m_currentShape->ellipseHeight());
            rotationSpin->setValue(m_currentShape->ellipseRotation());
            m_currentShape->update();
            m_view->viewport()->update();
        });
        focusLayout->addRow(applyFocusBtn);
        focusBox->setLayout(focusLayout);
        mainLayout->addWidget(focusBox);

    } else {
        // -------------------- Многоугольник --------------------
        int sides = m_currentShape->sideCount();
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

            QSpinBox *widthSpin = new QSpinBox;
            widthSpin->setRange(1, 100);
            widthSpin->setValue(m_currentShape->edgeWidths.value(i, 2));
            sideLayout->addRow("Толщина:", widthSpin);

            QPushButton *colorBtn = new QPushButton;
            colorBtn->setFixedSize(60, 25);
            QColor sideCol = m_currentShape->edgeColors.value(i, Qt::black);
            colorBtn->setStyleSheet(QString("background-color: %1").arg(sideCol.name()));
            QObject::connect(colorBtn, &QPushButton::clicked, [colorBtn]() {
                QColor c = QColorDialog::getColor(colorBtn->palette().color(QPalette::Button), nullptr, "Цвет стороны");
                if (c.isValid()) {
                    colorBtn->setStyleSheet(QString("background-color: %1").arg(c.name()));
                }
            });
            sideLayout->addRow("Цвет:", colorBtn);

            QDoubleSpinBox *lengthSpin = new QDoubleSpinBox;
            lengthSpin->setRange(1, 10000);
            lengthSpin->setValue(oldLengths[i]);
            sideLayout->addRow("Длина:", lengthSpin);

            int n = m_currentShape->sideCount();
            QDoubleSpinBox *angleSpin = new QDoubleSpinBox;
            angleSpin->setRange(0, 360);
            angleSpin->setValue(oldAngles[i]);
            sideLayout->addRow("Угол при вершине:", angleSpin);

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
        this, [this, widthSpin, heightSpin, ellipseWidthSpin, ellipseColorBtn,
               anchorXSpin, anchorYSpin, fillCheck, fillColorBtn,
               rotationSpin, focusX, focusY,
               sideWidgets]()
    {
        if (!m_currentShape) return;

        // Точка привязки
        QPointF newAnchor(anchorXSpin->value(), anchorYSpin->value());
        if (newAnchor != m_currentShape->anchorPoint()) {
            if (m_currentShape->hitTest(newAnchor)) {
                m_currentShape->moveAnchor(newAnchor);
            } else {
                QMessageBox::warning(this, "Ошибка", "Точка привязки должна находиться внутри фигуры.");
            }
        }

        // Заливка
        bool fillChanged = (fillCheck->isChecked() != m_currentShape->fill);
        QColor newFillColor(fillColorBtn->palette().color(QPalette::Button));
        if (fillChanged || newFillColor != m_currentShape->fillColor) {
            m_currentShape->fill = fillCheck->isChecked();
            m_currentShape->fillColor = newFillColor;
            m_currentShape->update();
        }

        if (m_currentShape->isEllipse()) {
            // Применяем параметры эллипса
            m_currentShape->setEllipseWidth(widthSpin->value());
            m_currentShape->setEllipseHeight(heightSpin->value());
            m_currentShape->setEllipseRotation(rotationSpin->value());
            m_currentShape->setEdgeWidth(0, ellipseWidthSpin->value());
            if (ellipseColorBtn) {
                QColor c(ellipseColorBtn->palette().color(QPalette::Button));
                if (!m_currentShape->edgeColors.isEmpty())
                    m_currentShape->edgeColors[0] = c;
            }
            // фокус уже был применён отдельной кнопкой, но можно и здесь, если нужно
            m_currentShape->update();
            m_view->viewport()->update();
        } else {
            // Многоугольник
            for (const auto &sw : sideWidgets) {
                if (sw.widthSpin->value() != m_currentShape->edgeWidths.value(sw.index, 2))
                    m_currentShape->setEdgeWidth(sw.index, sw.widthSpin->value());

                QColor newColor(sw.colorBtn->palette().color(QPalette::Button));
                if (newColor != m_currentShape->edgeColors.value(sw.index, Qt::black))
                    m_currentShape->edgeColors[sw.index] = newColor;

                qreal newLen = sw.lengthSpin->value();
                qreal oldLen = m_currentShape->sideLength(sw.index);
                if (qAbs(newLen - oldLen) > 0.01)
                    m_currentShape->setSideLength(sw.index, newLen);

                int n = m_currentShape->sideCount();
                qreal newAng = sw.angleSpin->value();
                qreal oldAng = m_currentShape->vertexAngle((sw.index + 1) % n);
                if (qAbs(newAng - oldAng) > 0.01)
                    m_currentShape->setVertexAngle((sw.index + 1) % n, newAng);
            }
        }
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


void MainWindow::deleteSelectedShape()
{
    if (!m_currentShape) return;

    // Получаем родительскую группу (если есть)
    Shape *parentGroup = m_currentShape->parentGroup();
    bool inGroup = (parentGroup && parentGroup->isGroup());

    if (inGroup) {
        // Фигура внутри группы – диалог выбора
        QMessageBox msgBox;
        msgBox.setWindowTitle("Удаление");
        msgBox.setText("Фигура находится в группе. Что сделать?");
        QPushButton *removeFromGroupBtn = msgBox.addButton("Удалить из группы", QMessageBox::ActionRole);
        QPushButton *deleteFromSceneBtn = msgBox.addButton("Удалить с холста", QMessageBox::ActionRole);
        msgBox.addButton(QMessageBox::Cancel);
        msgBox.exec();

        if (msgBox.clickedButton() == removeFromGroupBtn) {
            // Убираем фигуру из группы, оставляем на сцене
            parentGroup->removeChild(m_currentShape);
            m_scene->addItem(m_currentShape);
            if (!m_allShapes.contains(m_currentShape))
                m_allShapes.append(m_currentShape);

            // Обновляем прототип группы в меню, если она там есть
            QString groupName = parentGroup->getName();
            if (m_shapeCreators.contains(groupName)) {
                Shape *newPrototype = parentGroup->clone(parentGroup->anchorPoint());
                m_shapeCreators[groupName] = [newPrototype](const QPointF &c) -> Shape* {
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
            updateLayersList();
            return;
        }
        else if (msgBox.clickedButton() == deleteFromSceneBtn) {
            // Удаляем фигуру с холста и из группы
            parentGroup->removeChild(m_currentShape);
            m_scene->removeItem(m_currentShape);
            m_allShapes.removeOne(m_currentShape);

            // Уничтожаем объект через фабрику (если доступна) или обычным delete
            if (m_destroyShapeFunc)
                m_destroyShapeFunc(m_currentShape);
            else
                delete m_currentShape;
            m_currentShape = nullptr;

            // Сбрасываем выделение
            clearSelection();

            // Выделяем группу, если она ещё существует
            if (parentGroup && m_allShapes.contains(parentGroup)) {
                m_selectedShapes.append(parentGroup);
                parentGroup->setSelected(true);
                m_currentShape = parentGroup;
                m_propertiesDock->show();
                updatePropertiesPanel();
            } else {
                m_propertiesDock->hide();
            }
            updateLayersList();
            return;
        }
        // Cancel – ничего не делаем
        return;
    }

    // Обычное удаление (фигура не в группе)
    m_scene->removeItem(m_currentShape);
    m_allShapes.removeOne(m_currentShape);

    // Уничтожаем объект через фабрику или delete
    if (m_destroyShapeFunc)
        m_destroyShapeFunc(m_currentShape);
    else
        delete m_currentShape;

    m_currentShape = nullptr;
    m_selectedShapes.clear();
    m_propertiesDock->hide();
    updateLayersList();
}

void MainWindow::addShapeToMenu(Shape *shape)
{
    QString name = shape->getName();
    if (name.isEmpty()) return;

    Shape *prototype = shape->clone(shape->anchorPoint());
    QAction *action = m_shapeMenu->addAction(name);
    connect(action, &QAction::triggered, this, &MainWindow::createShapeFromMenu);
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
        for (Shape *shape : m_selectedShapes) {
        allPoints.append(shape->approximatePolygon(16));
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

        Shape *newShape = m_createShapeFunc("PolygonShape");
    if (newShape) {
        newShape->setPolygon(center, localVerts);
        newShape->setName(name);
    }

        
     
    // Удаляем старые фигуры
    for (Shape *shape : m_selectedShapes)
    {
        m_scene->removeItem(shape);
        m_destroyShapeFunc(shape);
    }
    m_selectedShapes.clear();

    addShape(newShape);
    addShapeToMenu(newShape);
}

void MainWindow::ungroupSelectedShape()
{
    if (!m_currentShape) return;

    // Проверяем, является ли фигура группой
    if (!m_currentShape->isGroup()) {
        QMessageBox::information(this, "Разгруппировка", "Выделенная фигура не является группой.");
        return;
    }

    Shape *group = m_currentShape; // для удобства

    // Забираем детей (список внутри очищается)
    QVector<Shape*> children = group->takeChildren();

    // Добавляем детей на сцену и в общий массив
    for (Shape *child : children) {
        m_scene->addItem(child);
        if (!m_allShapes.contains(child))
            m_allShapes.append(child);
        child->setSelected(false);
    }

    // Удаляем группу из массива и со сцены
    m_allShapes.removeOne(group);
    m_scene->removeItem(group);
    if (m_destroyShapeFunc)
        m_destroyShapeFunc(group);
    else
        delete group;

    // Очищаем выделение
    for (Shape *s : m_selectedShapes)
        s->setSelected(false);
    m_selectedShapes.clear();
    m_currentShape = nullptr;
    m_propertiesDock->hide();

    updateLayersList();
}

void MainWindow::groupSelectedShapes()
{
    if (m_selectedShapes.size() < 2) {
        QMessageBox::warning(this, "Группировка", "Выделите как минимум две фигуры.");
        return;
    }

    Shape *existingGroup = nullptr;
    QVector<Shape*> otherShapes;
    for (Shape *shape : m_selectedShapes) {
        if (shape->isGroup()) {
            existingGroup = shape;
        } else {
            otherShapes.append(shape);
        }
    }

    if (existingGroup && !otherShapes.isEmpty()) {
        // Есть группа и другие фигуры – диалог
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
                m_scene->removeItem(shape);
                m_allShapes.removeOne(shape);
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
            updateLayersList();
            return;
        } else if (msgBox.clickedButton() == newGroupBtn) {
            createNewGroupFromSelected();
            updateLayersList();
            return;
        } else {
            return;
        }
    }

    // Создаём новую группу из всех выделенных
    createNewGroupFromSelected();
    updateLayersList();
}

void MainWindow::createNewGroupFromSelected()
{
    if (m_selectedShapes.size() < 2) return;

    // Вычисляем центр будущей группы
    QPointF center(0, 0);
    for (Shape *shape : m_selectedShapes)
        center += shape->boundingRect().center();
    center /= m_selectedShapes.size();

    QString name = QInputDialog::getText(this, "Имя группы", "Введите название новой группы:");
    if (name.isEmpty()) return;

    // Копируем список выделенных (понадобится для добавления в группу)
    QVector<Shape*> selected = m_selectedShapes;

    // Убираем их со сцены и из общего списка
    for (Shape *shape : selected) {
        m_scene->removeItem(shape);
        m_allShapes.removeOne(shape);
    }

    // Создаём группу через фабрику
    Shape *group = nullptr;
    if (m_createShapeFunc)
        group = m_createShapeFunc("GroupShape");
    if (!group) {
        // Ошибка – возвращаем всё назад (можно обработать)
        return;
    }

    group->setName(name);
    group->moveAnchor(center);

    // Добавляем детей (метод addChild есть в интерфейсе)
    for (Shape *child : selected) {
        group->addChild(child);
    }

    m_scene->addItem(group);
    m_allShapes.append(group);

    // Очищаем выделение и выделяем группу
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

    QPointF center(0, 0);
    for (Shape *shape : m_selectedShapes)
        center += shape->boundingRect().center();
    center /= m_selectedShapes.size();

    QString name = QInputDialog::getText(this, "Имя группы", "Введите название новой группы:");
    if (name.isEmpty()) return;

    QVector<Shape*> selected = m_selectedShapes;

    for (Shape *shape : selected)
        m_scene->removeItem(shape);

    Shape *group = nullptr;
    if (m_createShapeFunc)
        group = m_createShapeFunc("GroupShape");
    if (!group) return;

    group->setName(name);
    group->moveAnchor(center);
    for (Shape *child : selected)
        group->addChild(child);

    m_scene->addItem(group);
    m_allShapes.append(group);

    for (Shape *s : m_selectedShapes)
        s->setSelected(false);
    m_selectedShapes.clear();
    m_selectedShapes.append(group);
    group->setSelected(true);
    m_currentShape = group;
    m_propertiesDock->show();
    updatePropertiesPanel();

    addShapeToMenu(group);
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
        Shape *shape = m_createShapeFunc("PolygonShape");
    if (shape) {
        shape->setPolygon(center, verts);
        addShape(shape);
    }
    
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
void MainWindow::handleGroupSelection(Shape *group, const QPointF &scenePos, Qt::KeyboardModifiers modifiers)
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
        m_tempPolyline = m_createShapeFunc("PolylineShape");
        if (m_tempPolyline) {
            m_tempPolyline->addPoint(scenePos);
            m_tempPolyline->moveAnchor(scenePos);
        }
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
    m_layersTree->clear();
    for (Shape *shape : m_allShapes) {
        createTreeItem(shape, nullptr);
    }
    m_updatingList = false;
}

QTreeWidgetItem* MainWindow::createTreeItem(Shape *shape, QTreeWidgetItem *parent)
{
    if (!shape) return nullptr;
    QString text = QString("%1: %2").arg(shape->id()).arg(shape->getName());
    QTreeWidgetItem *item;
    if (parent)
        item = new QTreeWidgetItem(parent);
    else
        item = new QTreeWidgetItem(m_layersTree);
    item->setText(0, text);
    item->setFlags(item->flags() | Qt::ItemIsUserCheckable | Qt::ItemIsEditable);
    item->setCheckState(0, shape->isSelected() ? Qt::Checked : Qt::Unchecked);
    item->setData(0, Qt::UserRole, QVariant::fromValue(shape));

    if (shape->isGroup()) {
    QVector<Shape*> kids = shape->children();
    for (Shape *child : kids)
        createTreeItem(child, item);
    item->setExpanded(true);
}
    return item;
}

void MainWindow::syncSelectionFromScene()
{
    m_updatingList = true;
    std::function<void(QTreeWidgetItem*)> updateItem = [&](QTreeWidgetItem *item) {
        if (!item) return;
        Shape *shape = item->data(0, Qt::UserRole).value<Shape*>();
        if (shape) {
            item->setCheckState(0, shape->isSelected() ? Qt::Checked : Qt::Unchecked);
        }
        for (int i = 0; i < item->childCount(); ++i)
            updateItem(item->child(i));
    };
    for (int i = 0; i < m_layersTree->topLevelItemCount(); ++i)
        updateItem(m_layersTree->topLevelItem(i));
    m_updatingList = false;
}

void MainWindow::onLayersItemChanged(QTreeWidgetItem *item, int column)
{
    if (m_updatingList || !item) return;
    Shape *shape = item->data(0, Qt::UserRole).value<Shape*>();
    if (!shape) return;

    bool checked = (item->checkState(0) == Qt::Checked);

    if (checked) {
        if (!(QApplication::keyboardModifiers() & Qt::ShiftModifier)) {
            for (Shape *s : m_selectedShapes) s->setSelected(false);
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

void MainWindow::onLayersItemDoubleClicked(QTreeWidgetItem *item, int column)
{
    Q_UNUSED(column);
    if (!item) return;
    // Начинаем редактирование
    m_layersTree->editItem(item, 0);
    // После редактирования сохраняем новое имя (используем одноразовое соединение)
    QMetaObject::Connection *conn = new QMetaObject::Connection;
    *conn = connect(m_layersTree, &QTreeWidget::itemChanged, this, [this, item, conn](QTreeWidgetItem *changedItem, int col) {
        if (changedItem != item || col != 0) return;
        QString newText = changedItem->text(0);
        // Пытаемся извлечь ID и новое имя
        QStringList parts = newText.split(": ");
        if (parts.size() == 2) {
            // Формат "ID: Имя" – сохраняем только имя
            Shape *shape = changedItem->data(0, Qt::UserRole).value<Shape*>();
            if (shape) shape->setName(parts[1]);
            // Восстанавливаем формат с ID (на случай, если пользователь стёр ID)
            changedItem->setText(0, QString("%1: %2").arg(parts[0]).arg(shape->getName()));
        } else {
            // Если пользователь стёр ID, просто сохраняем имя
            Shape *shape = changedItem->data(0, Qt::UserRole).value<Shape*>();
            if (shape) shape->setName(newText);
        }
        disconnect(*conn);
        delete conn;
    });
}

void MainWindow::saveScene()
{
    QString fileName = QFileDialog::getSaveFileName(this, "Сохранить сцену", "", "JSON files (*.json);;All files (*.*)");
    if (fileName.isEmpty()) return;
    if (!fileName.endsWith(".json", Qt::CaseInsensitive))
        fileName += ".json";

    QJsonArray shapesArray;
    for (Shape *shape : m_allShapes) {
        shapesArray.append(shape->toJson());
    }
    QJsonDocument doc(shapesArray);
    QFile file(fileName);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(doc.toJson(QJsonDocument::Indented));
        file.close();
    }
}


static void skipComments(QTextStream &in)
{
    while (true) {
        qint64 pos = in.pos();
        QString line = in.readLine();
        if (line.isNull()) break;
        if (!line.startsWith('#')) {
            // вернуться обратно
            in.seek(pos);
            break;
        }
    }
}

Shape* MainWindow::findParentGroup(Shape *shape) const
{
    return shape->parentGroup();
}

void MainWindow::saveSelectedShapes()
{
    if (m_selectedShapes.isEmpty()) {
        QMessageBox::warning(this, "Сохранение", "Нет выделенных фигур.");
        return;
    }
    QString fileName = QFileDialog::getSaveFileName(this, "Сохранить выделенные фигуры", "", "JSON files (*.json);;All files (*.*)");
    if (fileName.isEmpty()) return;
    if (!fileName.endsWith(".json", Qt::CaseInsensitive))
        fileName += ".json";

    QJsonArray shapesArray;
    for (Shape *shape : m_selectedShapes) {
        shapesArray.append(shape->toJson());
    }
    QJsonDocument doc(shapesArray);
    QFile file(fileName);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(doc.toJson(QJsonDocument::Indented));
        file.close();
    }
}

void MainWindow::loadShapesFromFile()
{
    QString fileName = QFileDialog::getOpenFileName(this, "Загрузить фигуры", "", "JSON files (*.json);;All files (*.*)");
    if (fileName.isEmpty()) return;
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) return;
    QByteArray data = file.readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull()) {
        QMessageBox::warning(this, "Ошибка", "Не удалось разобрать JSON.");
        return;
    }

    QJsonArray shapesArray = doc.array();
    for (const QJsonValue &val : shapesArray) {
        QJsonObject obj = val.toObject();
        QString type = obj["type"].toString();

        // Создаём фигуру через фабрику (плагин должен быть загружен)
        Shape *shape = nullptr;
        if (m_createShapeFunc)
            shape = m_createShapeFunc(type);
        if (shape) {
            shape->fromJson(obj);
            m_scene->addItem(shape);
            m_allShapes.append(shape);
        }
    }
    updateLayersList();
}

void MainWindow::loadScene()
{
    QString fileName = QFileDialog::getOpenFileName(this, "Загрузить сцену", "", "JSON files (*.json);;All files (*.*)");
    if (fileName.isEmpty()) return;
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) return;
    QByteArray data = file.readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull()) {
        QMessageBox::warning(this, "Ошибка", "Не удалось разобрать JSON.");
        return;
    }

    // Очищаем текущую сцену, корректно удаляя объекты через плагин или delete
    for (Shape *shape : m_allShapes) {
        m_scene->removeItem(shape);
        if (m_destroyShapeFunc)
            m_destroyShapeFunc(shape);
        else
            delete shape;
    }
    m_allShapes.clear();
    m_selectedShapes.clear();
    m_currentShape = nullptr;

    QJsonArray shapesArray = doc.array();
    for (const QJsonValue &val : shapesArray) {
        QJsonObject obj = val.toObject();
        QString type = obj["type"].toString();

        // Создаём фигуру через фабрику
        Shape *shape = nullptr;
        if (m_createShapeFunc)
            shape = m_createShapeFunc(type);
        if (shape) {
            shape->fromJson(obj);
            m_scene->addItem(shape);
            m_allShapes.append(shape);
        }
    }
    updateLayersList();
    m_propertiesDock->hide();
}
