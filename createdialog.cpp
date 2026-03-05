#include "createdialog.h"
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGraphicsLineItem>
#include <QMouseEvent>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QMessageBox>
#include <cmath>

CreateDialog::CreateDialog(QWidget *parent)
    : QDialog(parent), m_drawing(false)
{
    setWindowTitle("Создание новой фигуры");
    resize(600, 400);

    // Создаём сцену и вид
    m_scene = new QGraphicsScene(this);
    m_view = new QGraphicsView(m_scene, this);
    m_view->setRenderHint(QPainter::Antialiasing);
    m_view->setSceneRect(0, 0, 400, 300);

    // Поле для имени фигуры
    m_nameEdit = new QLineEdit;
    m_nameEdit->setPlaceholderText("Введите имя фигуры");

    // Кнопки
    m_okButton = new QPushButton("Готово");
    m_cancelButton = new QPushButton("Отмена");
    connect(m_okButton, &QPushButton::clicked, this, &CreateDialog::accept);
    connect(m_cancelButton, &QPushButton::clicked, this, &CreateDialog::cancel);

    // Индикатор угла
    m_angleLabel = new QLabel("Угол: --");

    // Компоновка
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(m_view);

    QHBoxLayout *angleLayout = new QHBoxLayout;
    angleLayout->addWidget(new QLabel("Текущий угол:"));
    angleLayout->addWidget(m_angleLabel);
    angleLayout->addStretch();
    mainLayout->addLayout(angleLayout);

    QHBoxLayout *nameLayout = new QHBoxLayout;
    nameLayout->addWidget(new QLabel("Имя:"));
    nameLayout->addWidget(m_nameEdit);
    mainLayout->addLayout(nameLayout);

    QHBoxLayout *buttonLayout = new QHBoxLayout;
    buttonLayout->addStretch();
    buttonLayout->addWidget(m_okButton);
    buttonLayout->addWidget(m_cancelButton);
    mainLayout->addLayout(buttonLayout);

    setLayout(mainLayout);
}

CreateDialog::~CreateDialog() {}

void CreateDialog::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        QPointF scenePos = m_view->mapToScene(event->pos());
        if (!m_view->sceneRect().contains(scenePos)) return;

        if (!m_drawing) {
            // Первый клик — начинаем рисование
            m_drawing = true;
            m_vertices.clear();
            m_vertices.append(scenePos);
            m_currentPos = scenePos;
        } else {
            // Добавляем новую вершину
            m_vertices.append(scenePos);
            m_currentPos = scenePos;

            // Рисуем линию между последней и предпоследней вершиной
            if (m_vertices.size() >= 2) {
                m_scene->addLine(QLineF(m_vertices[m_vertices.size()-2],
                                        m_vertices.last()),
                                 QPen(Qt::black, 2));
            }
        }
        updatePreview();
    }
    QDialog::mousePressEvent(event);
}

void CreateDialog::mouseMoveEvent(QMouseEvent *event)
{
    if (m_drawing) {
        m_currentPos = m_view->mapToScene(event->pos());
        updatePreview();
    }
    QDialog::mouseMoveEvent(event);
}

void CreateDialog::mouseDoubleClickEvent(QMouseEvent *event)
{
    // Двойной клик завершает рисование (замыкает фигуру, если вернулись в начало)
    QPointF scenePos = m_view->mapToScene(event->pos());
    if (m_vertices.size() >= 2) {
        // Проверяем, близко ли к первой вершине
        QPointF first = m_vertices.first();
        if (QLineF(scenePos, first).length() < 10) {
            // Замыкаем фигуру
            m_vertices.append(first);
            m_scene->addLine(QLineF(m_vertices.last(), first), QPen(Qt::black, 2));
            m_drawing = false;
            updatePreview();
        } else {
            // Иначе просто завершаем на текущей позиции
            m_vertices.append(scenePos);
            m_scene->addLine(QLineF(m_vertices[m_vertices.size()-2],
                                    m_vertices.last()),
                             QPen(Qt::black, 2));
            m_drawing = false;
            updatePreview();
        }
    }
    QDialog::mouseDoubleClickEvent(event);
}

void CreateDialog::updatePreview()
{
    // Очищаем предыдущие временные линии
    // (мы не очищаем, потому что постоянные линии уже добавлены)
    // Можно просто перерисовать, но для простоты будем добавлять временную линию как отдельный элемент
    // и удалять её перед обновлением. Упростим: не будем удалять, пусть висит.
    if (m_drawing && m_vertices.size() > 0) {
        // Рисуем линию от последней вершины до текущей позиции мыши
        static QGraphicsLineItem *tempLine = nullptr;
        if (tempLine) {
            m_scene->removeItem(tempLine);
            delete tempLine;
        }
        tempLine = m_scene->addLine(QLineF(m_vertices.last(), m_currentPos),
                                    QPen(Qt::gray, 1, Qt::DashLine));

        // Вычисляем угол между последним отрезком и текущим направлением
        if (m_vertices.size() >= 2) {
            QLineF lastSegment(m_vertices[m_vertices.size()-2], m_vertices.last());
            QLineF currentSegment(m_vertices.last(), m_currentPos);
            qreal angle = lastSegment.angleTo(currentSegment);
            m_angleLabel->setText(QString("Угол: %1°").arg(angle, 0, 'f', 1));
        } else {
            m_angleLabel->setText("Угол: --");
        }
    }
}

void CreateDialog::accept()
{
    if (m_vertices.size() < 3) {
        QMessageBox::warning(this, "Ошибка", "Фигура должна иметь хотя бы 3 точки.");
        return;
    }
    if (m_nameEdit->text().isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Введите имя фигуры.");
        return;
    }
    m_name = m_nameEdit->text();
    QDialog::accept();
}

void CreateDialog::cancel()
{
    reject();
}