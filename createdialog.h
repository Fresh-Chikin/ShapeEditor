#ifndef CREATEDIALOG_H
#define CREATEDIALOG_H

#include <QDialog>
#include <QVector>
#include <QPointF>

QT_BEGIN_NAMESPACE
class QGraphicsScene;
class QGraphicsView;
class QLabel;
class QLineEdit;
class QPushButton;
QT_END_NAMESPACE

// Диалог для рисования новой фигуры отрезками
class CreateDialog : public QDialog
{
    Q_OBJECT
public:
    explicit CreateDialog(QWidget *parent = nullptr);
    ~CreateDialog();

    // Возвращает нарисованные вершины (в локальных координатах, центр в (0,0))
    QVector<QPointF> getVertices() const { return m_vertices; }
    QString getShapeName() const { return m_name; }

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;

private slots:
    void accept() override;
    void cancel();

private:
    void updatePreview(); // обновить предварительный просмотр

    QGraphicsScene *m_scene;
    QGraphicsView *m_view;
    QLineEdit *m_nameEdit;
    QPushButton *m_okButton;
    QPushButton *m_cancelButton;
    QString m_name;   // для хранения имени фигуры

    QVector<QPointF> m_vertices;      // уже зафиксированные вершины (абсолютные)
    QPointF m_currentPos;              // текущая позиция мыши (для рисования временной линии)
    bool m_drawing;                    // рисуем ли сейчас (после первого клика)

    // Для отображения угла между последним отрезком и текущим направлением
    QLabel *m_angleLabel;
};

#endif // CREATEDIALOG_H