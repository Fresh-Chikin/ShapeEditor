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

#include "groupshape.h" 
#include "shape.h"
#include "polylineshape.h"
#include "customshape.h"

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

private slots:
    
    void createShapeFromMenu();
    void showProperties();
    void updatePropertiesPanel();
    void deleteSelectedShape();
    void applyAnchorPoint();
    void mergeSelectedShapes();
    void addShapeToMenu(Shape *shape);
    void createRegularPolygon();

    void groupSelectedShapes();
    void ungroupSelectedShape();

private:
    void setupUi();
    void createToolBars();
    void createDockWindows();
    void addShape(Shape *shape);
    void updatePropertyValues();
    void finishPolylineAndAskName(); // завершает рисование ломаной и запрашивает имя
    

    QGraphicsScene *m_scene;
    QGraphicsView *m_view;
    QDockWidget *m_propertiesDock;
    QWidget *m_propertiesPanel;
    QToolButton *m_shapeMenuButton;
    QMenu *m_shapeMenu;
    QMap<QString, std::function<Shape*(const QPointF&)>> m_shapeCreators; // фабрика фигур по имени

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
    PolylineShape *m_tempPolyline;
    QGraphicsLineItem *m_tempLine;

    // Виджеты панели свойств
    QSpinBox *m_anchorXSpin;
    QSpinBox *m_anchorYSpin;
    QLabel *m_anchorCoordsLabel;
    QLabel *m_centerCoordsLabel;
    QCheckBox *m_fillCheck;
    QPushButton *m_fillColorBtn;
};

#endif // MAINWINDOW_H