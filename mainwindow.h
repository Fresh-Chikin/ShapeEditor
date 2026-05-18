#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#include "pluginloader.h"
#include "circleshape.h"
#include "polygonshape.h"
#include "groupshape.h"
#include <QMainWindow>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QSpinBox>
#include <QLabel>
#include <QCheckBox>
#include <QPushButton>
#include <QMap>
#include <QGraphicsLineItem>
#include <QMenu>
#include <QToolButton>
#include <QTreeWidget>
#include <QTextStream> 
#include <functional>

#include "shapelib.h"


class QToolBar;
class QDockWidget;
class QButtonGroup;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

 QTreeWidgetItem* createTreeItem(Shape *shape, QTreeWidgetItem *parent);


private slots:
    
    void saveSelectedShapes();
    void loadShapesFromFile();
    void saveScene();                     // добавить
    void loadScene();                     // добавить
    void onLayersItemChanged(QTreeWidgetItem *item, int column);
    void onLayersItemDoubleClicked(QTreeWidgetItem *item, int column);
    void createShapeFromMenu();
    void showProperties();
    void updatePropertiesPanel();
    void deleteSelectedShape();
    void applyAnchorPoint();
    void mergeSelectedShapes();
    void addShapeToMenu(Shape *shape);
    void createRegularPolygon();
    void bringToFront();
void sendToBack();
void bringForward();
void sendBackward();

    void groupSelectedShapes();
    void createGroupFromSelection();
    void ungroupSelectedShape();
    void createNewGroupFromSelected();

   
    

private:

QVector<Shape*> m_allShapes;          // все фигуры на сцене
    QDockWidget *m_layersDock;
    QTreeWidget *m_layersTree;
    bool m_updatingList;                  // флаг для предотвращения рекурсии
QMap<QString, QAction*> m_menuActions;
GroupShape* findParentGroup(Shape *shape) const;
void startRubberBand(const QPoint &pos, Qt::KeyboardModifiers modifiers);
void updateRubberBand(const QPoint &pos);
void finishRubberBand(Qt::KeyboardModifiers modifiers);
void handleGroupSelection(GroupShape *group, const QPointF &scenePos, Qt::KeyboardModifiers modifiers);
void handleShapeSelection(Shape *shape, const QPointF &scenePos, Qt::KeyboardModifiers modifiers);
void clearSelection();
void updateCurrentFromSelection();
void finishTransform();
void updateCursor(const QPointF &scenePos);
void handleMoveOperations(QMouseEvent *me, const QPointF &scenePos);
void handlePolylinePress(const QPointF &scenePos);
void handlePolylineMove(const QPointF &scenePos);

    void updateLayersList();              // обновить список слоёв
    void syncSelectionFromScene();        // синхронизировать чекбоксы по выделению
    

    void setupUi();
    void createToolBars();
    void createDockWindows();
    void addShape(Shape *shape);
    void updatePropertyValues();
    void finishPolylineAndAskName(); // завершает рисование ломаной и запрашивает имя
    
bool m_rubberBandActive;           // активен ли режим резинового выделения
QPointF m_rubberBandStart;         // начальная точка прямоугольника
QGraphicsRectItem *m_rubberBandRect; // сам прямоугольник

    QGraphicsScene *m_scene;
    QGraphicsView *m_view;
    QDockWidget *m_propertiesDock;
    QWidget *m_propertiesPanel;
    QToolButton *m_shapeMenuButton;
    QMenu *m_shapeMenu;
    

    Shape *m_currentShape;
    QVector<Shape*> m_selectedShapes;

    bool m_isDragging;
    bool m_isResizing;
    bool m_isDraggingAnchor;
    int m_activeVertex;
    QPointF m_lastMousePos;
    QPointF m_resizeStartPos;

    Shape::Handle m_resizeSide;
bool m_isResizingSide;

    // Для рисования ломаной
    bool m_drawingPolyline;
    QVector<QPointF> m_tempPolylinePoints;
    QGraphicsLineItem *m_tempLine;

    // Виджеты панели свойств
    QSpinBox *m_anchorXSpin;
    QSpinBox *m_anchorYSpin;
    QLabel *m_anchorCoordsLabel;
    QLabel *m_centerCoordsLabel;
    QCheckBox *m_fillCheck;
    QPushButton *m_fillColorBtn;

    PluginLoader m_plugin;
    bool m_pluginLoaded;

    void loadPlugin(); 
    void rebuildShapeMenu();
};

#endif // MAINWINDOW_H