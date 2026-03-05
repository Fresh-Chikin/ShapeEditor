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

#include "shape.h"
#include "polylineshape.h"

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
    void createStandardShape(int id);
    void showProperties();
    void updatePropertiesPanel();
    void deleteSelectedShape();
    void applyAnchorPoint();
    void mergeSelectedShapes();

private:
    void setupUi();
    void createToolBars();
    void createDockWindows();
    void addShape(Shape *shape);
    void updatePropertyValues();

    QGraphicsScene *m_scene;
    QGraphicsView *m_view;
    QDockWidget *m_propertiesDock;
    QWidget *m_propertiesPanel;
    
    QButtonGroup *m_shapeButtons;

    Shape *m_currentShape;
    QVector<Shape*> m_selectedShapes;          // для множественного выделения

    bool m_isDragging;
    bool m_isResizing;
    bool m_isDraggingAnchor;
    int m_activeVertex;
    QPointF m_lastMousePos;
    QPointF m_resizeStartPos;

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