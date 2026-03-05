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
 #include <QGuiApplication>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include <cmath>

#include "polygonshape.h"
#include "circleshape.h"
#include "customshape.h"
#include "polylineshape.h"

// Вспомогательная функция для построения выпуклой оболочки
static QVector<QPointF> convexHull(QVector<QPointF> points)
{
    if (points.size() < 3) return points;
    auto bottomMost = std::min_element(points.begin(), points.end(),
        [](const QPointF &a, const QPointF &b) {
            return a.y() < b.y() || (a.y() == b.y() && a.x() < b.x());
        });
    std::swap(*points.begin(), *bottomMost);
    QPointF start = points.first();
    std::sort(points.begin() + 1, points.end(),
        [start](const QPointF &a, const QPointF &b) {
            double dx1 = a.x() - start.x(), dy1 = a.y() - start.y();
            double dx2 = b.x() - start.x(), dy2 = b.y() - start.y();
            double cross = dx1 * dy2 - dy1 * dx2;
            if (cross == 0)
                return dx1*dx1 + dy1*dy1 < dx2*dx2 + dy2*dy2;
            return cross > 0;
        });
    QVector<QPointF> hull;
    hull.push_back(points[0]);
    hull.push_back(points[1]);
    for (int i = 2; i < points.size(); ++i) {
        while (hull.size() >= 2) {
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
    : QMainWindow(parent)
    , m_scene(new QGraphicsScene(this))
    , m_view(new QGraphicsView(m_scene, this))
    , m_currentShape(nullptr)
    , m_isDragging(false)
    , m_isResizing(false)
    , m_isDraggingAnchor(false)
    , m_activeVertex(-1)
    , m_drawingPolyline(false)
    , m_tempPolyline(nullptr)
    , m_tempLine(nullptr)
{
    setupUi();
    createToolBars();
    createDockWindows();

// Получаем размер экрана
QScreen *screen = QGuiApplication::primaryScreen();
QRect screenGeometry = screen->geometry();
m_scene->setSceneRect(0, 0, screenGeometry.width(), screenGeometry.height());
    
    // Улучшение перерисовки панели свойств
    if (m_propertiesPanel) {
        m_propertiesPanel->setAttribute(Qt::WA_OpaquePaintEvent, false);
        m_propertiesPanel->setAutoFillBackground(true);
    }

    showFullScreen();

   // m_scene->setSceneRect(0, 0, 800, 600);
    m_view->setRenderHint(QPainter::Antialiasing);
    m_view->setDragMode(QGraphicsView::NoDrag);
    setCentralWidget(m_view);

    m_view->viewport()->installEventFilter(this);
    m_view->setMouseTracking(true);

    m_view->setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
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
    auto addStandardShape = [this](const QString &name, std::function<Shape*(const QPointF&)> creator) {
        QAction *action = m_shapeMenu->addAction(name);
        connect(action, &QAction::triggered, this, &MainWindow::createShapeFromMenu);
        m_shapeCreators[name] = creator;
    };

    addStandardShape("Прямоугольник", [](const QPointF &c) {
        return new PolygonShape(c, {QPointF(-60,-40), QPointF(60,-40), QPointF(60,40), QPointF(-60,40)});
    });
    addStandardShape("Треугольник", [](const QPointF &c) {
        return new PolygonShape(c, {QPointF(0,-52), QPointF(60,26), QPointF(-60,26)});
    });
    addStandardShape("Круг", [](const QPointF &c) {
        return new CircleShape(c, 60);
    });
    addStandardShape("Пятиугольник", [](const QPointF &c) {
        QVector<QPointF> verts;
        for (int i = 0; i < 5; ++i) {
            qreal angle = i * 2 * M_PI / 5 - M_PI / 2;
            verts.append(QPointF(70 * cos(angle), 70 * sin(angle)));
        }
        return new PolygonShape(c, verts);
    });
    addStandardShape("Трапеция", [](const QPointF &c) {
        return new PolygonShape(c, {QPointF(-40,-40), QPointF(40,-40), QPointF(60,40), QPointF(-60,40)});
    });

    // Кнопка "Ломаная"
    QPushButton *polylineBtn = new QPushButton("Ломаная");
    polylineBtn->setCheckable(true);
    shapeBar->addWidget(polylineBtn);
    connect(polylineBtn, &QPushButton::toggled, [this](bool checked) {
        m_drawingPolyline = checked;
        if (!checked && m_tempPolyline) {
            m_scene->removeItem(m_tempPolyline);
            delete m_tempPolyline;
            m_tempPolyline = nullptr;
            if (m_tempLine) {
                m_scene->removeItem(m_tempLine);
                delete m_tempLine;
                m_tempLine = nullptr;
            }
        }
    });

    // Кнопка "Замкнуть"
    QPushButton *closeBtn = new QPushButton("Замкнуть");
    shapeBar->addWidget(closeBtn);
    connect(closeBtn, &QPushButton::clicked, [this]() {
        if (m_currentShape && dynamic_cast<PolylineShape*>(m_currentShape)) {
            PolylineShape *p = static_cast<PolylineShape*>(m_currentShape);
            if (!p->isClosed()) {
                p->closePolyline();
                updatePropertiesPanel();
            }
        }
    });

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
}

void MainWindow::createShapeFromMenu()
{
    QAction *action = qobject_cast<QAction*>(sender());
    if (!action) return;
    QString name = action->text();
    if (!m_shapeCreators.contains(name)) return;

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
}

bool MainWindow::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == m_view->viewport()) {
        QMouseEvent *me = dynamic_cast<QMouseEvent*>(event);
        if (!me) return false;

        QPointF scenePos = m_view->mapToScene(me->pos());

        switch (event->type()) {
        case QEvent::MouseButtonPress:
            if (m_drawingPolyline && me->button() == Qt::LeftButton) {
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
                return true;
            }

            if (me->button() == Qt::LeftButton) {
                QGraphicsItem *item = m_scene->itemAt(scenePos, m_view->transform());
                Shape *clickedShape = dynamic_cast<Shape*>(item);

                if (clickedShape) {
                    // Множественное выделение с Shift
                    if (me->modifiers() & Qt::ShiftModifier) {
                        if (m_selectedShapes.contains(clickedShape)) {
                            m_selectedShapes.removeOne(clickedShape);
                            clickedShape->setSelected(false);
                        } else {
                            m_selectedShapes.append(clickedShape);
                            clickedShape->setSelected(true);
                        }
                        if (!m_selectedShapes.isEmpty()) {
                            if (m_currentShape)
                                m_currentShape->setSelected(false);
                            m_currentShape = m_selectedShapes.first();
                            m_currentShape->setSelected(true);
                        } else {
                            m_currentShape = nullptr;
                        }
                    } else {
                        // Обычный клик
                        for (Shape *s : m_selectedShapes)
                            s->setSelected(false);
                        m_selectedShapes.clear();
                        if (m_currentShape)
                            m_currentShape->setSelected(false);
                        m_currentShape = clickedShape;
                        m_currentShape->setSelected(true);
                    }
                    m_propertiesDock->show();
                    updatePropertiesPanel();

                    m_activeVertex = m_currentShape->hitTestVertex(scenePos);
                    if (m_activeVertex >= 0) {
                        m_isResizing = true;
                        m_resizeStartPos = scenePos;
                    } else if (m_currentShape->hitTestAnchor(scenePos)) {
                        m_isDraggingAnchor = true;
                        m_lastMousePos = scenePos;
                    } else {
                        m_isDragging = true;
                        m_lastMousePos = scenePos;
                    }
                    return true;
                } else {
                    // Клик по пустому месту
                    for (Shape *s : m_selectedShapes)
                        s->setSelected(false);
                    m_selectedShapes.clear();
                    if (m_currentShape) {
                        m_currentShape->setSelected(false);
                        m_currentShape = nullptr;
                        m_propertiesDock->hide();
                    }
                    return false;
                }
            }
            break;

        case QEvent::MouseMove:
            if (m_drawingPolyline && m_tempPolyline) {
                QPointF last = m_tempPolyline->points().last();
                if (!m_tempLine) {
                    m_tempLine = m_scene->addLine(QLineF(last, scenePos),
                                                  QPen(Qt::gray, 1, Qt::DashLine));
                } else {
                    m_tempLine->setLine(QLineF(last, scenePos));
                }
                return true;
            }
            if (m_isResizing && m_currentShape && m_activeVertex >= 0) {
                m_currentShape->moveVertex(m_activeVertex, scenePos);
                // Не обновляем панель во время движения
                return true;
            } else if (m_isDraggingAnchor && m_currentShape) {
                m_currentShape->moveAnchor(scenePos);
                m_lastMousePos = scenePos;
                return true;
            } else if (m_isDragging && m_currentShape) {
                QPointF delta = scenePos - m_lastMousePos;
                m_currentShape->moveBy(delta.x(), delta.y());
                m_lastMousePos = scenePos;
                return true;
            }
            break;

        case QEvent::MouseButtonRelease:
            if (me->button() == Qt::LeftButton) {
                if (m_isResizing || m_isDragging || m_isDraggingAnchor) {
                    if (m_currentShape)
                        m_currentShape->updateRelativePoints();
                    m_isResizing = false;
                    m_isDragging = false;
                    m_isDraggingAnchor = false;
                    m_activeVertex = -1;
                    if (m_propertiesDock->isVisible())
                        updatePropertiesPanel();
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

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        close();
    } else if (event->key() == Qt::Key_F1) {
        showProperties();
    } else if (event->key() == Qt::Key_Delete && m_currentShape) {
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
    QMainWindow::mouseDoubleClickEvent(event);
}

/*void MainWindow::finishPolylineAndAskName()
{
    // Завершаем рисование ломаной
    m_drawingPolyline = false;
    // Снимаем выделение с кнопки "Ломаная"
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
    if (!m_tempPolyline) return;

    // Запрашиваем имя новой фигуры
    QString name = QInputDialog::getText(this, "Имя фигуры", "Введите название новой фигуры:");
    if (name.isEmpty()) {
        // Если имя не введено, удаляем временную ломаную
        m_scene->removeItem(m_tempPolyline);
        delete m_tempPolyline;
        m_tempPolyline = nullptr;
        return;
    }

    // Преобразуем ломаную в пользовательскую фигуру
    QVector<QPointF> points = m_tempPolyline->points();
    // Если фигура не замкнута, замкнём её автоматически
    if (!m_tempPolyline->isClosed() && points.size() >= 3) {
        // Добавляем первую точку в конец для замыкания
        points.append(points.first());
    }
    if (points.size() < 3) {
        QMessageBox::warning(this, "Ошибка", "Недостаточно точек для создания фигуры.");
        m_scene->removeItem(m_tempPolyline);
        delete m_tempPolyline;
        m_tempPolyline = nullptr;
        return;
    }

    // Вычисляем центр
    QPointF center(0,0);
    for (const QPointF &p : points) center += p;
    center /= points.size();

    // Локальные координаты
    QVector<QPointF> localVerts;
    for (const QPointF &p : points) localVerts.append(p - center);

    // Создаём пользовательскую фигуру
    CustomShape *newShape = new CustomShape(center, localVerts, name);

    // Удаляем временную ломаную со сцены
    m_scene->removeItem(m_tempPolyline);
    delete m_tempPolyline;
    m_tempPolyline = nullptr;

    // Добавляем новую фигуру на сцену
    addShape(newShape);

    // Добавляем её в меню
    addUserShapeToMenu(newShape);
}*/

void MainWindow::finishPolylineAndAskName()
{
    // Завершаем рисование
    m_drawingPolyline = false;
    // Снимаем выделение с кнопки "Ломаная"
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
    if (!m_tempPolyline) return;

    QVector<QPointF> points = m_tempPolyline->points();
    if (points.size() < 2) { // нужно хотя бы 2 точки для отрезка
        m_scene->removeItem(m_tempPolyline);
        delete m_tempPolyline;
        m_tempPolyline = nullptr;
        return;
    }

    // Если фигура уже замкнута или имеет минимум 3 точки, предлагаем имя
    if (points.size() >= 3) {
        QString name = QInputDialog::getText(this, "Имя фигуры",
                                             "Введите название новой фигуры (или оставьте пустым для обычной ломаной):");
        if (!name.isEmpty()) {
            // Преобразуем в CustomShape
            // Вычисляем центр
            QPointF center(0,0);
            for (const QPointF &p : points) center += p;
            center /= points.size();

            QVector<QPointF> localVerts;
            for (const QPointF &p : points) localVerts.append(p - center);

            CustomShape *newShape = new CustomShape(center, localVerts, name);
            m_scene->removeItem(m_tempPolyline);
            delete m_tempPolyline;
            m_tempPolyline = nullptr;

            addShape(newShape);
            addUserShapeToMenu(newShape);
            return;
        }
    }

    // Если имя не введено или точек мало, оставляем как обычную ломаную
    if (m_currentShape)
        m_currentShape->setSelected(false);
    m_currentShape = m_tempPolyline;
    m_currentShape->setSelected(true);
    m_propertiesDock->show();
    updatePropertiesPanel();
    m_tempPolyline = nullptr;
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
    m_propertiesDock->show();
    updatePropertiesPanel();
}

void MainWindow::showProperties()
{
    if (m_currentShape) {
        m_propertiesDock->setVisible(!m_propertiesDock->isVisible());
        if (m_propertiesDock->isVisible())
            updatePropertiesPanel();
    }
}

void MainWindow::updatePropertiesPanel()
{
    if (!m_currentShape || !m_propertiesPanel) return;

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
    connect(m_fillCheck, &QCheckBox::toggled, [this](bool checked) {
        if (m_currentShape) { m_currentShape->fill = checked; m_currentShape->update(); }
    });
    fillLayout->addWidget(m_fillCheck);
    QHBoxLayout *colorLayout = new QHBoxLayout;
    colorLayout->addWidget(new QLabel("Цвет:"));
    m_fillColorBtn = new QPushButton;
    m_fillColorBtn->setFixedSize(60, 25);
    m_fillColorBtn->setStyleSheet(QString("background-color: %1").arg(m_currentShape->fillColor.name()));
    connect(m_fillColorBtn, &QPushButton::clicked, [this]() {
        if (!m_currentShape) return;
        QColor color = QColorDialog::getColor(m_currentShape->fillColor, this, "Цвет заливки");
        if (color.isValid()) {
            m_currentShape->fillColor = color;
            m_fillColorBtn->setStyleSheet(QString("background-color: %1").arg(color.name()));
            m_currentShape->update();
        }
    });
    colorLayout->addWidget(m_fillColorBtn);
    colorLayout->addStretch();
    fillLayout->addLayout(colorLayout);
    fillBox->setLayout(fillLayout);
    mainLayout->addWidget(fillBox);

    // Стороны
    int sides = m_currentShape->sideCount();
for (int i = 0; i < sides; ++i) {
    QGroupBox *sideBox = new QGroupBox(QString("Сторона %1").arg(i + 1));
    QFormLayout *sideLayout = new QFormLayout;

    // Проверяем, является ли фигура кругом
    if (CircleShape *circle = dynamic_cast<CircleShape*>(m_currentShape)) {
        // Для круга: радиус и длина окружности
        QDoubleSpinBox *radiusSpin = new QDoubleSpinBox;
        radiusSpin->setRange(1, 1000);
        radiusSpin->setValue(circle->radius());
        connect(radiusSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [circle](double val) {
            circle->setRadius(val);
        });
        sideLayout->addRow("Радиус:", radiusSpin);

        QDoubleSpinBox *circumSpin = new QDoubleSpinBox;
        circumSpin->setRange(1, 10000);
        circumSpin->setValue(2 * M_PI * circle->radius());
        circumSpin->setSingleStep(1);
        connect(circumSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [circle, radiusSpin](double val) {
            qreal newR = val / (2 * M_PI);
            if (newR > 0) {
                circle->setRadius(newR);
                radiusSpin->setValue(newR); // синхронизация
            }
        });
        sideLayout->addRow("Длина окр.:", circumSpin);

        // Толщина линии
        QSpinBox *widthSpin = new QSpinBox;
        widthSpin->setRange(1, 30);
        widthSpin->setValue(circle->edgeWidths[0]);
        connect(widthSpin, QOverload<int>::of(&QSpinBox::valueChanged), [circle](int val) {
            circle->edgeWidths[0] = val;
            circle->update();
        });
        sideLayout->addRow("Толщина:", widthSpin);

        // Цвет линии
        QPushButton *colorBtn = new QPushButton;
        colorBtn->setFixedSize(60, 25);
        colorBtn->setStyleSheet(QString("background-color: %1").arg(circle->edgeColors[0].name()));
        connect(colorBtn, &QPushButton::clicked, [circle, colorBtn]() {
            QColor c = QColorDialog::getColor(circle->edgeColors[0], nullptr, "Цвет линии");
            if (c.isValid()) {
                circle->edgeColors[0] = c;
                colorBtn->setStyleSheet(QString("background-color: %1").arg(c.name()));
                circle->update();
            }
        });
        sideLayout->addRow("Цвет:", colorBtn);

        // Координаты центра (для информации)
        QPointF center = circle->anchorPoint() + circle->centerOffset();
        QLabel *centerLabel = new QLabel(QString("Центр: (%1, %2)")
                                         .arg(center.x(), 0, 'f', 0)
                                         .arg(center.y(), 0, 'f', 0));
        sideLayout->addRow("Позиция:", centerLabel);

    } else {
        // Для остальных фигур (многоугольников)
        // Толщина
        QSpinBox *widthSpin = new QSpinBox;
        widthSpin->setRange(1, 30);
        widthSpin->setValue(m_currentShape->edgeWidths[i]);
        connect(widthSpin, QOverload<int>::of(&QSpinBox::valueChanged), [this, i](int val) {
            if (m_currentShape) {
                m_currentShape->edgeWidths[i] = val;
                m_currentShape->update();
            }
        });
        sideLayout->addRow("Толщина:", widthSpin);

        // Цвет
        QPushButton *colorBtn = new QPushButton;
        colorBtn->setFixedSize(60, 25);
        colorBtn->setStyleSheet(QString("background-color: %1").arg(m_currentShape->edgeColors[i].name()));
        connect(colorBtn, &QPushButton::clicked, [this, i, colorBtn]() {
            QColor c = QColorDialog::getColor(m_currentShape->edgeColors[i], this,
                                              QString("Цвет стороны %1").arg(i+1));
            if (c.isValid()) {
                m_currentShape->edgeColors[i] = c;
                colorBtn->setStyleSheet(QString("background-color: %1").arg(c.name()));
                m_currentShape->update();
            }
        });
        sideLayout->addRow("Цвет:", colorBtn);

        // Длина
        QDoubleSpinBox *lengthSpin = new QDoubleSpinBox;
        lengthSpin->setRange(1, 1000);
        lengthSpin->setValue(m_currentShape->sideLength(i));
        connect(lengthSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [this, i](double val) {
            if (m_currentShape) {
                m_currentShape->setSideLength(i, val);
                updatePropertyValues();
            }
        });
        sideLayout->addRow("Длина:", lengthSpin);

        // Угол при следующей вершине
        int n = m_currentShape->sideCount();
        QDoubleSpinBox *angleSpin = new QDoubleSpinBox;
        angleSpin->setRange(0, 360);
        angleSpin->setValue(m_currentShape->vertexAngle((i + 1) % n));
        connect(angleSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [this, i, n](double val) {
            if (m_currentShape) {
                m_currentShape->setVertexAngle((i+1) % n, val);
                updatePropertyValues();
            }
        });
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
    }

    sideBox->setLayout(sideLayout);
    mainLayout->addWidget(sideBox);
}
    mainLayout->addStretch();
}

void MainWindow::updatePropertyValues()
{
    if (!m_currentShape || !m_propertiesPanel) return;
    if (m_anchorCoordsLabel)
        m_anchorCoordsLabel->setText(QString("Текущая: X=%1 Y=%2")
                                         .arg(m_currentShape->anchorPoint().x())
                                         .arg(m_currentShape->anchorPoint().y()));
    if (m_centerCoordsLabel) {
        QPointF c = m_currentShape->center();
        m_centerCoordsLabel->setText(QString("Центр: X=%1 Y=%2").arg(c.x()).arg(c.y()));
    }
    if (m_anchorXSpin && m_anchorYSpin) {
        m_anchorXSpin->setValue(m_currentShape->anchorPoint().x());
        m_anchorYSpin->setValue(m_currentShape->anchorPoint().y());
    }
}

void MainWindow::applyAnchorPoint()
{
    if (!m_currentShape) return;
    int x = m_anchorXSpin->value();
    int y = m_anchorYSpin->value();
    QPointF newAnchor(x, y);
    // Проверка, что точка внутри фигуры (можно оставить)
    if (m_currentShape->hitTest(newAnchor)) {
        m_currentShape->moveAnchor(newAnchor);
        updatePropertiesPanel(); // обновить метки
    } else {
        QMessageBox::warning(this, "Ошибка", "Точка привязки должна находиться внутри фигуры.");
    }
}

void MainWindow::deleteSelectedShape()
{
    if (m_currentShape) {
        m_scene->removeItem(m_currentShape);
        delete m_currentShape;
        m_currentShape = nullptr;
        m_selectedShapes.clear();
        m_propertiesDock->hide();
    }
}

void MainWindow::addUserShapeToMenu(CustomShape *shape)
{
    if (!shape) return;
    QString name = shape->getName();
    if (name.isEmpty()) return;
    // Проверяем, нет ли уже такого имени в меню (можно добавить проверку)
    QAction *action = m_shapeMenu->addAction(name);
    connect(action, &QAction::triggered, this, &MainWindow::createShapeFromMenu);
    // Сохраняем фабрику для этого имени
    m_shapeCreators[name] = [shape](const QPointF &c) -> Shape* {
        // Используем относительные координаты исходной фигуры
        return new CustomShape(c, shape->relativePoints(), shape->getName());
    };
}

void MainWindow::mergeSelectedShapes()
{
    if (m_selectedShapes.size() < 2) {
        QMessageBox::warning(this, "Объединение", "Выделите как минимум две фигуры (с Shift).");
        return;
    }

    QVector<QPointF> allPoints;
for (Shape *shape : m_selectedShapes) {
    if (dynamic_cast<CircleShape*>(shape)) {
        CircleShape *circle = static_cast<CircleShape*>(shape);
        QPointF center = circle->anchorPoint() + circle->centerOffset(); // абсолютный центр
        qreal r = circle->radius();
        int numPoints = 16; // количество точек аппроксимации
        for (int j = 0; j < numPoints; ++j) {
            qreal angle = 2 * M_PI * j / numPoints;
            allPoints.append(center + QPointF(r * cos(angle), r * sin(angle)));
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

    QPointF center(0,0);
    for (const QPointF &p : hull) center += p;
    center /= hull.size();

    QVector<QPointF> localVerts;
    for (const QPointF &p : hull) localVerts.append(p - center);

    CustomShape *newShape = new CustomShape(center, localVerts, name);

    // Удаляем старые фигуры
    for (Shape *shape : m_selectedShapes) {
        m_scene->removeItem(shape);
        delete shape;
    }
    m_selectedShapes.clear();

    addShape(newShape);
    addUserShapeToMenu(newShape);
}