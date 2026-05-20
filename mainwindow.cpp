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
#include "shapelib.h" 
#include "shape_interface.h"
#include <QPluginLoader>
#include <QCoreApplication>


void MainWindow::loadShapePlugin()
{
    QString pluginPath = QCoreApplication::applicationDirPath() + "/libShapeLib.so";
    QPluginLoader loader(pluginPath);
    QObject *pluginObj = loader.instance();
    if (!pluginObj) {
        qWarning() << "Cannot load plugin:" << loader.errorString();
        QMessageBox::warning(this, "Ошибка", "Не удалось загрузить библиотеку фигур.\n" + loader.errorString());
        return;
    }
    m_factory = qobject_cast<ShapeFactoryInterface*>(pluginObj);
    if (!m_factory) {
        qWarning() << "Plugin does not implement ShapeFactoryInterface";
        QMessageBox::warning(this, "Ошибка", "Библиотека не реализует нужный интерфейс.");
        return;
    }
    qDebug() << "Loaded shapes plugin, supported types:" << m_factory->supportedTypes();
    QMessageBox::information(this, "Успех", "Библиотека фигур загружена.");
    initShapeMenu(); // заполнить меню фигурами из плагина
}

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
    m_activeVertex(-1), m_drawingPolyline(false), m_tempLine(nullptr), 
    m_resizeSide(ShapeInterface::HandleNone), m_isResizingSide(false)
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


    
    m_view->setRenderHint(QPainter::Antialiasing);
    m_view->setDragMode(QGraphicsView::NoDrag);
    setCentralWidget(m_view);

    m_view->viewport()->installEventFilter(this);
    m_view->setMouseTracking(true);
    

    m_view->setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
    // Убираем заголовок и рамки окна
setWindowFlags(Qt::Window | Qt::FramelessWindowHint);


    showFullScreen();
    initShapeMenu();
}

MainWindow::~MainWindow() {}

void MainWindow::initShapeMenu()
{
    if (!m_shapeMenu) return;
    m_shapeMenu->clear();
    if (!m_factory) {
        QAction *action = m_shapeMenu->addAction("Библиотека не загружена");
        action->setEnabled(false);
        return;
    }
    QStringList types = m_factory->supportedTypes();
    for (const QString &type : types) {
        QAction *action = m_shapeMenu->addAction(type);
        connect(action, &QAction::triggered, [this, type]() {
            if (!m_factory) return;
            QPointF center = m_scene->sceneRect().center();
            ShapeInterface *shape = m_factory->createShape(type, center);
            if (shape) addShape(shape);
        });
    }
    m_shapeMenu->addSeparator();
    QAction *regularPolyAction = m_shapeMenu->addAction("Правильный многоугольник...");
    connect(regularPolyAction, &QAction::triggered, this, &MainWindow::createRegularPolygon);
}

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

    // Вспомогательная лямбда для добавления пункта меню
    auto addShapeAction = [this](const QString &name, const QString &type, const QJsonObject &params) {
        QAction *action = m_shapeMenu->addAction(name);
        connect(action, &QAction::triggered, [this, type, params]() {
            QPointF center = m_scene->sceneRect().center();
            
            ShapeInterface *shape = m_factory->createShape(type, center, params);
            if (shape) addShape(shape);
        });
    };

    // Прямоугольник
    QJsonObject rectParams;
    QJsonArray rectPoints;
    for (const auto &p : {QPointF(-60,-40), QPointF(60,-40), QPointF(60,40), QPointF(-60,40)})
        rectPoints.append(QJsonArray({p.x(), p.y()}));
    rectParams["points"] = rectPoints;
    addShapeAction("Прямоугольник", "PolygonShape", rectParams);

    // Треугольник
    QJsonObject triParams;
    QJsonArray triPoints;
    for (const auto &p : {QPointF(0,-52), QPointF(60,26), QPointF(-60,26)})
        triPoints.append(QJsonArray({p.x(), p.y()}));
    triParams["points"] = triPoints;
    addShapeAction("Треугольник", "PolygonShape", triParams);

    // Эллипс
    QJsonObject ellipseParams;
    ellipseParams["width"] = 100;
    ellipseParams["height"] = 60;
    addShapeAction("Эллипс", "CircleShape", ellipseParams);

    // Пятиугольник
    QJsonArray pentPoints;
    for (int i = 0; i < 5; ++i) {
        double angle = i * 2 * M_PI / 5 - M_PI / 2;
        pentPoints.append(QJsonArray({70 * cos(angle), 70 * sin(angle)}));
    }
    QJsonObject pentParams;
    pentParams["points"] = pentPoints;
    addShapeAction("Пятиугольник", "PolygonShape", pentParams);

    // Трапеция
    QJsonArray trapPoints;
    for (const auto &p : {QPointF(-40,-40), QPointF(40,-40), QPointF(60,40), QPointF(-60,40)})
        trapPoints.append(QJsonArray({p.x(), p.y()}));
    QJsonObject trapParams;
    trapParams["points"] = trapPoints;
    addShapeAction("Трапеция", "PolygonShape", trapParams);

    QAction *regularPolyAction = m_shapeMenu->addAction("Правильный многоугольник...");
    m_shapeMenu->addSeparator();
    connect(regularPolyAction, &QAction::triggered, this, &MainWindow::createRegularPolygon);

    // Кнопка "Ломаная" (без изменений)
    QPushButton *polylineBtn = new QPushButton("Ломаная");
    polylineBtn->setCheckable(true);
    shapeBar->addWidget(polylineBtn);
    connect(polylineBtn, &QPushButton::toggled, [this](bool checked) {
        m_drawingPolyline = checked;
        if (!checked && !m_tempPolylinePoints.isEmpty()) {
            m_tempPolylinePoints.clear();
            if (m_tempLine) {
                m_scene->removeItem(m_tempLine);
                delete m_tempLine;
                m_tempLine = nullptr;
            }
        }
    });

    shapeBar->addSeparator();

    // Остальные кнопки (без изменений)
    QPushButton *groupBtn = new QPushButton("Сгруппировать");
    shapeBar->addWidget(groupBtn);
    connect(groupBtn, &QPushButton::clicked, this, &MainWindow::groupSelectedShapes);

    QPushButton *ungroupBtn = new QPushButton("Разгруппировать");
    shapeBar->addWidget(ungroupBtn);
    connect(ungroupBtn, &QPushButton::clicked, this, &MainWindow::ungroupSelectedShape);

    QPushButton *mergeBtn = new QPushButton("Объединить");
    shapeBar->addWidget(mergeBtn);
    connect(mergeBtn, &QPushButton::clicked, this, &MainWindow::mergeSelectedShapes);

    QAction *deleteAction = new QAction("Удалить", this);
    deleteAction->setShortcut(QKeySequence::Delete);
    connect(deleteAction, &QAction::triggered, this, &MainWindow::deleteSelectedShape);
    shapeBar->addAction(deleteAction);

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

    shapeBar->addSeparator();
    QAction *saveSelAct = new QAction("Сохранить выделенные", this);
    connect(saveSelAct, &QAction::triggered, this, &MainWindow::saveSelectedShapes);
    shapeBar->addAction(saveSelAct);

    QAction *loadShapesAct = new QAction("Загрузить фигуры", this);
    connect(loadShapesAct, &QAction::triggered, this, &MainWindow::loadShapesFromFile);
    shapeBar->addAction(loadShapesAct);

    QPushButton *loadLibBtn = new QPushButton("Загрузить библиотеку");
shapeBar->addWidget(loadLibBtn);
connect(loadLibBtn, &QPushButton::clicked, this, &MainWindow::loadLibrary);
}

void MainWindow::loadLibrary()
{
    loadShapePlugin();
}

void MainWindow::createShapeFromMenu()
{
    QAction *action = qobject_cast<QAction*>(sender());
    if (!action) return;
    QString name = action->text();
    if (!m_shapeCreators.contains(name)) return;
    QPointF center = m_scene->sceneRect().center();
    ShapeInterface *shape = m_shapeCreators[name](center);
    if (shape) addShape(shape);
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
            // Рисование ломаной
            if (m_drawingPolyline) {
                m_tempPolylinePoints.append(scenePos);
                if (m_tempPolylinePoints.size() >= 2) {
                    if (m_tempLine) {
                        m_scene->removeItem(m_tempLine);
                        delete m_tempLine;
                        m_tempLine = nullptr;
                    }
                    m_tempLine = m_scene->addLine(QLineF(m_tempPolylinePoints.last(), scenePos),
                                                  QPen(Qt::gray, 1, Qt::DashLine));
                }
                return true;
            }

            QList<QGraphicsItem*> items = m_scene->items(scenePos);
            ShapeInterface *clickedShape = nullptr;
            ShapeInterface *parentGroup = nullptr;

            // Сначала ищем самую верхнюю фигуру, которая не является группой
            for (QGraphicsItem *item : items) {
                ShapeInterface *shape = dynamic_cast<ShapeInterface*>(item);
                if (shape && shape->shapeType() != ST_GROUP) {
                    clickedShape = shape;
                    // Проверяем, является ли эта фигура дочерней для какой-либо группы
                    for (QGraphicsItem *it : items) {
                        ShapeInterface *g = dynamic_cast<ShapeInterface*>(it);
                        
                        if (g && g->shapeType() == ST_GROUP && g->contains(shape)) {
                            parentGroup = g;
                            break;
                        }
                    }
                    break;
                }
            }

            if (!clickedShape) {
                for (QGraphicsItem *item : items) {
                    
                    ShapeInterface *g = dynamic_cast<ShapeInterface*>(item);
                    if (g && g->shapeType() == ST_GROUP) {
                        clickedShape = g;
                        break;
                    }
                }
            }

            if (clickedShape) {
                if (parentGroup) {
                    handleShapeSelection(clickedShape, scenePos, me->modifiers());
                } else if (clickedShape->shapeType() == ST_GROUP) {
                    handleGroupSelection(clickedShape, scenePos, me->modifiers());
                } else {
                    handleShapeSelection(clickedShape, scenePos, me->modifiers());
                }
                return true;
            } else {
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
        // Рисование ломаной (временная линия)
        if (m_drawingPolyline && !m_tempPolylinePoints.isEmpty()) {
            QPointF last = m_tempPolylinePoints.last();
            if (m_tempLine) {
                m_tempLine->setLine(QLineF(last, scenePos));
            } else {
                m_tempLine = m_scene->addLine(QLineF(last, scenePos), QPen(Qt::gray, 1, Qt::DashLine));
            }
            return true;
        }
        // Остальные операции 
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
                    updatePropertiesPanel();
                }
                return true;
            }
            // Завершение операций перемещения/изменения
            if (m_isResizing || m_isDragging || m_isDraggingAnchor || m_isResizingSide) {
                finishTransform();
                if (m_currentShape && !m_currentShape->hitTest(m_currentShape->anchorPoint())) {
                    QPointF center = m_currentShape->center();
                    m_currentShape->moveAnchor(center);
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
    if (m_drawingPolyline && !m_tempPolylinePoints.isEmpty()) {
        finishPolylineAndAskName();
        return;
    }

    QPointF scenePos = m_view->mapToScene(event->pos());
    QList<QGraphicsItem*> items = m_scene->items(scenePos);
    ShapeInterface *clickedShape = nullptr;
    ShapeInterface *group = nullptr;  

    // Ищем группу среди объектов под курсором
    for (QGraphicsItem *item : items) {
        ShapeInterface *shape = dynamic_cast<ShapeInterface*>(item);
        
        if (shape && shape->shapeType() == ST_GROUP) {
            group = shape;
            break;
        }
    }

    if (group) {
        // Если нашли группу, ищем дочернюю фигуру в этой точке
        ShapeInterface *child = group->childAt(scenePos);
        if (child) {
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
            clickedShape = dynamic_cast<ShapeInterface*>(item);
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
    if (m_tempPolylinePoints.size() < 2) {
        m_tempPolylinePoints.clear();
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

    QVector<QPointF> points = m_tempPolylinePoints;
    // Замыкаем фигуру (добавляем первую точку в конец)
    if (points.size() >= 3) {
        points.append(points.first());
    }

    QString name = QInputDialog::getText(this, "Имя фигуры",
                                         "Введите название новой фигуры (или оставьте пустым для обычного многоугольника):");

    // Вычисляем центр
    QPointF center(0,0);
    for (const QPointF &p : points) center += p;
    center /= points.size();

    QVector<QPointF> localVerts;
    for (const QPointF &p : points) localVerts.append(p - center);

    QJsonArray pointsArray;
    for (const QPointF &p : localVerts) {
        pointsArray.append(QJsonArray({p.x(), p.y()}));
    }
    QJsonObject params;
    params["points"] = pointsArray;
    params["name"] = name;

    
    ShapeInterface *newShape = m_factory->createShape("polygon", center, params);
    if (newShape) {
        if (!name.isEmpty()) newShape->setName(name);
        addShape(newShape);
        addShapeToMenu(newShape);
    }

    m_tempPolylinePoints.clear();
}

void MainWindow::addShape(ShapeInterface *shape)
{
    m_scene->addItem(shape);
    shape->setSelected(true);
    if (m_currentShape) m_currentShape->setSelected(false);
    m_currentShape = shape;
    for (ShapeInterface *s : m_selectedShapes) s->setSelected(false);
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

    qDeleteAll(m_propertiesPanel->children());

    QVBoxLayout *mainLayout = new QVBoxLayout(m_propertiesPanel);
    m_propertiesPanel->setLayout(mainLayout);

    // --- Точка привязки ---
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

    // --- Заливка ---
    QGroupBox *fillBox = new QGroupBox("Заливка");
    QVBoxLayout *fillLayout = new QVBoxLayout;

    QCheckBox *fillCheck = new QCheckBox("Включить заливку");
    fillCheck->setChecked(m_currentShape->fill());
    fillLayout->addWidget(fillCheck);

    QHBoxLayout *colorLayout = new QHBoxLayout;
    colorLayout->addWidget(new QLabel("Цвет:"));
    QPushButton *fillColorBtn = new QPushButton;
    fillColorBtn->setFixedSize(60, 25);
    fillColorBtn->setStyleSheet(QString("background-color: %1").arg(m_currentShape->fillColor().name()));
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

    // --- Определяем тип фигуры и создаём поля ---
    struct SideWidgets {
        int index;
        QSpinBox *widthSpin;
        QPushButton *colorBtn;
        QDoubleSpinBox *lengthSpin;
        QDoubleSpinBox *angleSpin;
    };
    QVector<SideWidgets> sideWidgets;

    // Переменные для эллипса
    QDoubleSpinBox *widthSpin = nullptr;
    QDoubleSpinBox *heightSpin = nullptr;
    QSpinBox *ellipseWidthSpin = nullptr;
    QDoubleSpinBox *rotationSpin = nullptr;
    QPushButton *ellipseColorBtn = nullptr;
    QDoubleSpinBox *focusX = new QDoubleSpinBox;
    QDoubleSpinBox *focusY = new QDoubleSpinBox;

    if (m_currentShape->shapeType() == SHAPE_TYPE_CIRCLE) {
        // -------------------- Эллипс --------------------
        QGroupBox *ellipseBox = new QGroupBox("Параметры эллипса");
        QFormLayout *ellipseLayout = new QFormLayout;

        widthSpin = new QDoubleSpinBox;
        widthSpin->setRange(1, 10000);
        widthSpin->setValue(m_currentShape->width());
        ellipseLayout->addRow("Ширина:", widthSpin);

        heightSpin = new QDoubleSpinBox;
        heightSpin->setRange(1, 10000);
        heightSpin->setValue(m_currentShape->height());
        ellipseLayout->addRow("Высота:", heightSpin);

        ellipseWidthSpin = new QSpinBox;
        ellipseWidthSpin->setRange(1, 100);
        ellipseWidthSpin->setValue(m_currentShape->edgeWidth(0));
        ellipseLayout->addRow("Толщина линии:", ellipseWidthSpin);

        ellipseColorBtn = new QPushButton;
        ellipseColorBtn->setFixedSize(60, 25);
        ellipseColorBtn->setStyleSheet(QString("background-color: %1").arg(m_currentShape->edgeColor(0).name()));
        connect(ellipseColorBtn, &QPushButton::clicked, [ellipseColorBtn]() {
            QColor c = QColorDialog::getColor(ellipseColorBtn->palette().color(QPalette::Button), nullptr, "Цвет линии");
            if (c.isValid()) {
                ellipseColorBtn->setStyleSheet(QString("background-color: %1").arg(c.name()));
            }
        });
        ellipseLayout->addRow("Цвет:", ellipseColorBtn);

        rotationSpin = new QDoubleSpinBox;
        rotationSpin->setRange(0, 360);
        rotationSpin->setValue(m_currentShape->rotationAngle());
        ellipseLayout->addRow("Угол поворота:", rotationSpin);

        ellipseBox->setLayout(ellipseLayout);
        mainLayout->addWidget(ellipseBox);

        // Фокус (отн. якоря)
        QGroupBox *focusBox = new QGroupBox("Фокус (отн. якоря)");
        QFormLayout *focusLayout = new QFormLayout;

        focusX->setRange(-10000, 10000);
        focusY->setRange(-10000, 10000);
        focusX->setValue(m_currentShape->relativeWorldFocus1().x());
        focusY->setValue(m_currentShape->relativeWorldFocus1().y());

        focusLayout->addRow("Фокус X:", focusX);
        focusLayout->addRow("Фокус Y:", focusY);

        QPushButton *applyFocusBtn = new QPushButton("Применить фокусы");
        applyFocusBtn->setStyleSheet("QPushButton { background-color: lightblue; }");
        connect(applyFocusBtn, &QPushButton::clicked, [this, widthSpin, heightSpin, rotationSpin, focusX, focusY]() {
            if (m_currentShape->shapeType() != SHAPE_TYPE_CIRCLE) return;
            m_currentShape->setRelativeWorldFocus1(QPointF(focusX->value(), focusY->value()));
            widthSpin->setValue(m_currentShape->width());
            heightSpin->setValue(m_currentShape->height());
            rotationSpin->setValue(m_currentShape->rotationAngle());
            m_currentShape->update();
            m_view->viewport()->update();
        });
        focusLayout->addRow(applyFocusBtn);
        focusBox->setLayout(focusLayout);
        mainLayout->addWidget(focusBox);
    }
    else {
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
            widthSpin->setValue(m_currentShape->edgeWidth(i));
            sideLayout->addRow("Толщина:", widthSpin);

            QPushButton *colorBtn = new QPushButton;
            colorBtn->setFixedSize(60, 25);
            colorBtn->setStyleSheet(QString("background-color: %1").arg(m_currentShape->edgeColor(i).name()));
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

    // --- Кнопка "Применить" ---
    QPushButton *applyBtn = new QPushButton("Применить");
    applyBtn->setStyleSheet("QPushButton { background-color: lightgreen; font-weight: bold; }");
    QObject::connect(applyBtn, &QPushButton::clicked,
        [this, widthSpin, heightSpin, ellipseWidthSpin, ellipseColorBtn,
         anchorXSpin, anchorYSpin, fillCheck, fillColorBtn, rotationSpin,
         focusX, focusY, sideWidgets]()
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
        bool fillChanged = fillCheck->isChecked() != m_currentShape->fill();
        QColor newFillColor = fillColorBtn->palette().color(QPalette::Button);
        bool fillColorChanged = newFillColor != m_currentShape->fillColor();
        if (fillChanged || fillColorChanged) {
            m_currentShape->setFill(fillCheck->isChecked());
            m_currentShape->setFillColor(newFillColor);
            m_currentShape->update();
        }

        // Параметры в зависимости от типа
        if (m_currentShape->shapeType() == SHAPE_TYPE_CIRCLE) {
            m_currentShape->setRotationAngle(rotationSpin->value());
            m_currentShape->setWidth(widthSpin->value());
            m_currentShape->setHeight(heightSpin->value());
            m_currentShape->setLineWidth(ellipseWidthSpin->value());
            if (ellipseColorBtn) {
                QColor newColor = ellipseColorBtn->palette().color(QPalette::Button);
                m_currentShape->setEdgeColor(0, newColor);
            }
            m_currentShape->setRelativeWorldFocus1(QPointF(focusX->value(), focusY->value()));
            m_currentShape->update();
            m_view->viewport()->update();
        } else {
            for (const auto &sw : sideWidgets) {
                if (sw.widthSpin->value() != m_currentShape->edgeWidth(sw.index)) {
                    m_currentShape->setEdgeWidth(sw.index, sw.widthSpin->value());
                }
                QColor newColor = sw.colorBtn->palette().color(QPalette::Button);
                if (newColor != m_currentShape->edgeColor(sw.index)) {
                    m_currentShape->setEdgeColor(sw.index, newColor);
                }
                qreal newLen = sw.lengthSpin->value();
                qreal oldLen = m_currentShape->sideLength(sw.index);
                if (qAbs(newLen - oldLen) > 0.01) {
                    m_currentShape->setSideLength(sw.index, newLen);
                }
                int n = m_currentShape->sideCount();
                qreal newAng = sw.angleSpin->value();
                qreal oldAng = m_currentShape->vertexAngle((sw.index + 1) % n);
                if (qAbs(newAng - oldAng) > 0.01) {
                    m_currentShape->setVertexAngle((sw.index + 1) % n, newAng);
                }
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

    // Проверяем, находится ли фигура внутри группы
    ShapeInterface *parentGroup = nullptr;
    for (QGraphicsItem *item : m_scene->items()) {
        ShapeInterface *shape = dynamic_cast<ShapeInterface*>(item);
        if (shape && shape->shapeType() == ST_GROUP && shape->contains(m_currentShape)) {
            parentGroup = shape;
            break;
        }
    }

    if (parentGroup) {
        QMessageBox msgBox;
        msgBox.setWindowTitle("Удаление");
        msgBox.setText("Фигура находится в группе. Что сделать?");
        QPushButton *removeFromGroupBtn = msgBox.addButton("Удалить из группы", QMessageBox::ActionRole);
        QPushButton *deleteFromSceneBtn = msgBox.addButton("Удалить с холста", QMessageBox::ActionRole);
        msgBox.addButton(QMessageBox::Cancel);

        msgBox.exec();

        if (msgBox.clickedButton() == removeFromGroupBtn) {
            parentGroup->removeChild(m_currentShape);
            m_scene->addItem(m_currentShape);
            if (!m_allShapes.contains(m_currentShape))
                m_allShapes.append(m_currentShape);

            QString groupName = parentGroup->getName();
            if (m_shapeCreators.contains(groupName)) {
                ShapeInterface *newPrototype = parentGroup->clone(parentGroup->anchorPoint());
                m_shapeCreators[groupName] = [newPrototype](const QPointF &c) {
                    return newPrototype->clone(c);
                };
            }

            clearSelection();
            m_selectedShapes.append(m_currentShape);
            m_currentShape->setSelected(true);
            m_propertiesDock->show();
            updatePropertiesPanel();
            updateLayersList();
            return;
        }
        else if (msgBox.clickedButton() == deleteFromSceneBtn) {
            parentGroup->removeChild(m_currentShape);
            m_scene->removeItem(m_currentShape);
            m_allShapes.removeOne(m_currentShape);
            delete m_currentShape;
            m_currentShape = nullptr;

            clearSelection();
            if (parentGroup) {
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
        else {
            return;
        }
    }

    // Обычное удаление
    m_scene->removeItem(m_currentShape);
    m_allShapes.removeOne(m_currentShape);
    delete m_currentShape;
    m_currentShape = nullptr;
    m_selectedShapes.clear();
    m_propertiesDock->hide();
    updateLayersList();
}

void MainWindow::addShapeToMenu(ShapeInterface *shape)
{
    if (!shape) return;
    QString name = shape->getName();
    if (name.isEmpty()) return;
    ShapeInterface *prototype = shape->clone();
    QAction *action = m_shapeMenu->addAction(name);
    connect(action, &QAction::triggered, this, &MainWindow::createShapeFromMenu);
    m_shapeCreators[name] = [prototype](const QPointF &c) -> ShapeInterface* {
        return prototype->clone(c);
    };
}


void MainWindow::mergeSelectedShapes()
{
    if (m_selectedShapes.size() < 2) {
        QMessageBox::warning(this, "Объединение", "Выделите как минимум две фигуры (с Shift).");
        return;
    }

    QVector<QPointF> allPoints;
    
    for (ShapeInterface *shape : m_selectedShapes) {
        if (shape->shapeType() == ST_CIRCLE) {
            QPointF center = shape->center();
            qreal rx = shape->width() / 2.0;
            qreal ry = shape->height() / 2.0;
            int numPoints = 16;
            for (int j = 0; j < numPoints; ++j) {
                qreal angle = 2 * M_PI * j / numPoints;
                allPoints.append(center + QPointF(rx * cos(angle), ry * sin(angle)));
            }
        } else {
            allPoints.append(shape->points());
        }
    }

    QVector<QPointF> hull = convexHull(allPoints);
    if (hull.size() < 3) {
        QMessageBox::warning(this, "Ошибка", "Не удалось построить фигуру (менее 3 точек).");
        return;
    }

    QString name = QInputDialog::getText(this, "Имя фигуры", "Введите название новой фигуры:");
    if (name.isEmpty()) return;

    QPointF center(0, 0);
    for (const QPointF &p : hull) center += p;
    center /= hull.size();

    QVector<QPointF> localVerts;
    for (const QPointF &p : hull) localVerts.append(p - center);

    QJsonArray pointsArray;
    for (const QPointF &p : localVerts) {
        pointsArray.append(QJsonArray({p.x(), p.y()}));
    }
    QJsonObject params;
    params["points"] = pointsArray;
    params["name"] = name;

    ShapeInterface *newShape = m_factory->createShape("polygon", center, params);
    if (!newShape) return;
    newShape->setName(name);

    for (ShapeInterface *shape : m_selectedShapes) {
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
    if (m_currentShape->shapeType() != ST_GROUP) {
        QMessageBox::information(this, "Разгруппировка", "Выделенная фигура не является группой.");
        return;
    }

    QVector<ShapeInterface*> children = m_currentShape->takeChildren();

    for (ShapeInterface *child : children) {
        m_scene->addItem(child);
        if (!m_allShapes.contains(child))
            m_allShapes.append(child);
        child->setSelected(false);
    }

    m_allShapes.removeOne(m_currentShape);
    m_scene->removeItem(m_currentShape);
    delete m_currentShape;

    for (ShapeInterface *s : m_selectedShapes)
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

    // Проверяем, есть ли среди выделенных группа
    ShapeInterface *existingGroup = nullptr;
    QVector<ShapeInterface*> otherShapes;
    for (ShapeInterface *shape : m_selectedShapes) {
        if (shape->shapeType() == SHAPE_TYPE_GROUP) {  // используем строковое сравнение
            existingGroup = shape;
        } else {
            otherShapes.append(shape);
        }
    }

    if (existingGroup && !otherShapes.isEmpty()) {
        QMessageBox msgBox;
        msgBox.setWindowTitle("Группировка");
        msgBox.setText("Выделены группа и другие фигуры. Что сделать?");
        QPushButton *addBtn = msgBox.addButton("Добавить в группу", QMessageBox::ActionRole);
        QPushButton *newGroupBtn = msgBox.addButton("Создать новую группу", QMessageBox::ActionRole);
        msgBox.addButton(QMessageBox::Cancel);

        msgBox.exec();

        if (msgBox.clickedButton() == addBtn) {
            for (ShapeInterface *shape : otherShapes) {
                existingGroup->addChild(shape);
                m_scene->removeItem(shape);
                m_allShapes.removeOne(shape);
            }
            // Обновляем прототип группы в меню, если используется
            QString name = existingGroup->getName();
            if (m_shapeCreators.contains(name)) {
                ShapeInterface *newPrototype = existingGroup->clone();
                m_shapeCreators[name] = [newPrototype](const QPointF &c) -> ShapeInterface* {
                    ShapeInterface *cloned = newPrototype->clone();
                    cloned->setAnchorPoint(c);
                    return cloned;
                };
            }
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

    createNewGroupFromSelected();
    updateLayersList();
}

void MainWindow::createNewGroupFromSelected()
{
    if (m_selectedShapes.size() < 2) return;

    QPointF center(0,0);
    for (ShapeInterface *shape : m_selectedShapes)
        center += shape->boundingRect().center();
    center /= m_selectedShapes.size();

    QString name = QInputDialog::getText(this, "Имя группы", "Введите название новой группы:");
    if (name.isEmpty()) return;

    QVector<ShapeInterface*> selected = m_selectedShapes;
    for (ShapeInterface *shape : selected) {
        m_scene->removeItem(shape);
        m_allShapes.removeOne(shape);
    }

    QJsonArray childrenArray;
    for (ShapeInterface *shape : selected) {
        childrenArray.append(shape->toJson());
    }
    QJsonObject params;
    params["name"] = name;
    params["children"] = childrenArray;

    if (!m_factory) {
        QMessageBox::warning(this, "Ошибка", "Библиотека фигур не загружена.");
        return;
    }
    ShapeInterface *group = m_factory->createShape(SHAPE_TYPE_GROUP, center, params);
    if (!group) return;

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
    for (ShapeInterface *shape : m_selectedShapes)
        center += shape->boundingRect().center();
    center /= m_selectedShapes.size();

    QString name = QInputDialog::getText(this, "Имя группы", "Введите название новой группы:");
    if (name.isEmpty()) return;

    QVector<ShapeInterface*> selected = m_selectedShapes; // копия

    for (ShapeInterface *shape : selected) {
        m_scene->removeItem(shape);
        m_allShapes.removeOne(shape);
    }

    // Создаём JSON для группы
    QJsonArray childrenArray;
    for (ShapeInterface *shape : selected) {
        childrenArray.append(shape->toJson());
    }
    QJsonObject params;
    params["name"] = name;
    params["children"] = childrenArray;

    ShapeInterface *group = m_factory->createShape("GroupShape", center, params);
    
    if (!group) return;

    m_scene->addItem(group);
    m_allShapes.append(group);

    clearSelection(); // сброс выделения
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
    QJsonArray pointsArray;
    for (int i = 0; i < sides; ++i) {
        double angle = 2 * M_PI * i / sides - M_PI / 2;
        verts.append(QPointF(radius * cos(angle), radius * sin(angle)));
        pointsArray.append(QJsonArray({radius * cos(angle), radius * sin(angle)}));
    }
    QJsonObject params;
    params["points"] = pointsArray;

    ShapeInterface *newShape = m_factory->createShape("polygon", center, params);
    
    if (newShape) addShape(newShape);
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
        QList<QGraphicsItem*> items = m_scene->items(rect, Qt::IntersectsItemBoundingRect);
        QVector<ShapeInterface*> shapesInRect;
        for (QGraphicsItem *item : items) {
            ShapeInterface *shape = dynamic_cast<ShapeInterface*>(item);
            if (shape) shapesInRect.append(shape);
        }

        if (!(modifiers & Qt::ShiftModifier)) {
            clearSelection();
        }
        for (ShapeInterface *shape : shapesInRect) {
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
void MainWindow::handleGroupSelection(ShapeInterface *group, const QPointF &scenePos, Qt::KeyboardModifiers modifiers)
{
    if (modifiers & Qt::ShiftModifier) {
        if (m_selectedShapes.contains(group)) {
            m_selectedShapes.removeOne(group);
            group->setSelected(false);
        } else {
            m_selectedShapes.append(group);
            group->setSelected(true);
        }
        updateCurrentFromSelection();
    } else {
        clearSelection();
        m_selectedShapes.append(group);
        group->setSelected(true);
        m_currentShape = group;
    }
    m_propertiesDock->show();
    updatePropertiesPanel();

    m_activeVertex = group->hitTestVertex(scenePos);
    if (m_activeVertex >= 0) {
        m_isResizing = true;
        m_resizeStartPos = scenePos;
    } else if (group->hitTestAnchor(scenePos)) {
        m_isDraggingAnchor = true;
        m_lastMousePos = scenePos;
    } else {
        ShapeInterface::Handle side = group->hitTestHandle(scenePos);
        if (side != ShapeInterface::HandleNone) {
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
void MainWindow::handleShapeSelection(ShapeInterface *shape, const QPointF &scenePos, Qt::KeyboardModifiers modifiers)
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
        ShapeInterface::Handle side = shape->hitTestHandle(scenePos);
        if (side != ShapeInterface::HandleNone) {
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
    for (ShapeInterface *s : m_selectedShapes)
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
    m_resizeSide = ShapeInterface::HandleNone;
    m_activeVertex = -1;
    if (m_propertiesDock->isVisible())
        updatePropertiesPanel();
}

// Обновление курсора при наведении на хендлы
void MainWindow::updateCursor(const QPointF &scenePos)
{
    ShapeInterface::Handle h = m_currentShape->hitTestHandle(scenePos);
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

void MainWindow::handleMoveOperations(QMouseEvent *me, const QPointF &scenePos)
{
    if (m_isResizing && m_currentShape && m_activeVertex >= 0) {
        m_currentShape->moveVertex(m_activeVertex, scenePos);
    } else if (m_isDraggingAnchor && m_currentShape) {
        m_currentShape->moveAnchor(scenePos);
        m_lastMousePos = scenePos;
    } else if (m_isResizingSide && m_currentShape && m_resizeSide != ShapeInterface::HandleNone) {
        bool keepAspect = me->modifiers() & Qt::ShiftModifier;
        m_currentShape->scaleBySide(m_resizeSide, m_resizeStartPos, scenePos, keepAspect);
    } else if (m_isDragging && m_currentShape) {
        QPointF delta = scenePos - m_lastMousePos;
        m_currentShape->moveBy(delta.x(), delta.y());
        m_lastMousePos = scenePos;
    }
}



void MainWindow::contextMenuEvent(QContextMenuEvent *event)
{
    QPointF scenePos = m_view->mapToScene(event->pos());
    QGraphicsItem *item = m_scene->itemAt(scenePos, m_view->transform());
    ShapeInterface *clickedShape = dynamic_cast<ShapeInterface*>(item);
    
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
    for (ShapeInterface *shape : m_allShapes) {
        createTreeItem(shape, nullptr);
    }
    m_updatingList = false;
}

QTreeWidgetItem* MainWindow::createTreeItem(ShapeInterface *shape, QTreeWidgetItem *parent)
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

    // Проверяем, является ли фигура группой (по строковому типу)
    if (shape->shapeType() == SHAPE_TYPE_GROUP) {
        QList<ShapeInterface*> children = shape->children();
        for (ShapeInterface *child : children) {
            createTreeItem(child, item);
        }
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
            for (ShapeInterface *s : m_selectedShapes) s->setSelected(false);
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
    for (ShapeInterface *shape : m_allShapes) {
        shapesArray.append(shape->toJson());
    }
    QJsonDocument doc(shapesArray);
    QFile file(fileName);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(doc.toJson(QJsonDocument::Indented));
        file.close();
    }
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

    // Очищаем текущую сцену
    for (ShapeInterface *shape : m_allShapes) {
        m_scene->removeItem(shape);
        delete shape;
    }
    m_allShapes.clear();
    m_selectedShapes.clear();
    m_currentShape = nullptr;

    QJsonArray shapesArray = doc.array();
    for (const QJsonValue &val : shapesArray) {
        QJsonObject obj = val.toObject();
        QString type = obj["type"].toString();
        // Создаём фигуру через фабрику (центр временно (0,0), будет восстановлен из JSON)
        
        ShapeInterface *shape = m_factory->createShape(type, QPointF(), obj);
        if (!shape) continue;
        
        m_scene->addItem(shape);
        m_allShapes.append(shape);
    }
    updateLayersList();
    m_propertiesDock->hide();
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

ShapeInterface* MainWindow::findParentGroup(ShapeInterface *shape) const
{
    if (!shape) return nullptr;
    QList<QGraphicsItem*> allItems = m_scene->items();
    for (QGraphicsItem *item : allItems) {
        ShapeInterface *s = dynamic_cast<ShapeInterface*>(item);
        
        if (s && s->shapeType() == ST_GROUP) {
            if (s->contains(shape))
                return s;  
        }
    }
    return nullptr;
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
    for (ShapeInterface *shape : m_selectedShapes) {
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
        QPointF center(0, 0); // центр будет восстановлен из JSON внутри fromJson
        
        ShapeInterface *shape = m_factory->createShape(type, center, obj);
        if (!shape) continue;
        
        m_scene->addItem(shape);
        m_allShapes.append(shape);
    }
    updateLayersList();
}