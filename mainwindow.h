#ifndef MAINWINDOW_H
#define MAINWINDOW_H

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
#include <QJsonObject>

#include "shape_interface.h"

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

private slots:
    void loadLibrary();                    
    void saveSelectedShapes();
    void loadShapesFromFile();
    void saveScene();
    void loadScene();
    void onLayersItemChanged(QTreeWidgetItem *item, int column);
    void onLayersItemDoubleClicked(QTreeWidgetItem *item, int column);
    void createShapeFromMenu();
    void showProperties();
    void updatePropertiesPanel();
    void deleteSelectedShape();
    void applyAnchorPoint();
    void mergeSelectedShapes();
    void addShapeToMenu(ShapeInterface *shape);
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
    void setupUi();
    void createToolBars();
    void createDockWindows();
    void addShape(ShapeInterface *shape);
    void updatePropertyValues();
    void finishPolylineAndAskName();
    void startRubberBand(const QPoint &pos, Qt::KeyboardModifiers modifiers);
    void updateRubberBand(const QPoint &pos);
    void finishRubberBand(Qt::KeyboardModifiers modifiers);
    void handleGroupSelection(ShapeInterface *group, const QPointF &scenePos, Qt::KeyboardModifiers modifiers);
    void handleShapeSelection(ShapeInterface *shape, const QPointF &scenePos, Qt::KeyboardModifiers modifiers);
    void clearSelection();
    void updateCurrentFromSelection();
    void finishTransform();
    void updateCursor(const QPointF &scenePos);
    void handleMoveOperations(QMouseEvent *me, const QPointF &scenePos);
    void updateLayersList();
    void syncSelectionFromScene();
    ShapeInterface* findParentGroup(ShapeInterface *shape) const;
    QTreeWidgetItem* createTreeItem(ShapeInterface *shape, QTreeWidgetItem *parent);

    QGraphicsScene *m_scene;
    QGraphicsView *m_view;
    QDockWidget *m_propertiesDock;
    QWidget *m_propertiesPanel;
    QDockWidget *m_layersDock;
    QTreeWidget *m_layersTree;
    QToolButton *m_shapeMenuButton;
    QMenu *m_shapeMenu;

    ShapeInterface *m_currentShape;
    QVector<ShapeInterface*> m_selectedShapes;
    QVector<ShapeInterface*> m_allShapes;

    bool m_isDragging, m_isResizing, m_isDraggingAnchor, m_isResizingSide;
    int m_activeVertex;
    QPointF m_lastMousePos, m_resizeStartPos;
    ShapeInterface::Handle m_resizeSide;

    bool m_drawingPolyline;
    QVector<QPointF> m_tempPolylinePoints;
    QGraphicsLineItem *m_tempLine;

    bool m_rubberBandActive;
    QPointF m_rubberBandStart;
    QGraphicsRectItem *m_rubberBandRect;

    bool m_updatingList;

    // Виджеты панели свойств (сохраним указатели)
    QSpinBox *m_anchorXSpin, *m_anchorYSpin;
    QLabel *m_anchorCoordsLabel, *m_centerCoordsLabel;
    QCheckBox *m_fillCheck;
    QPushButton *m_fillColorBtn;

    // Фабрика и загрузка плагина
    ShapeFactoryInterface *m_factory = nullptr;
    void loadShapePlugin();          // загружает плагин
    void initShapeMenu();            // заполняет меню после загрузки плагина

    QMap<QString, std::function<ShapeInterface*(const QPointF&)>> m_shapeCreators;
};

#endif // MAINWINDOW_H