#include "nodescene.h"
#include "nodeitem.h"
#include <QMenu>
#include <QPushButton>
#include <QSlider>
#include <QObject>
#include <QSpinBox>
#include <QLabel>
#include <QKeyEvent>
#include <QCheckBox>
#include "connectionitem.h"
#include "defines.h"
#include <QPainter>
#include <QtMath>

/*!
    \class NodeScene
    \inmodule SimpleNodeEditor
    \brief Графическая сцена редактора нодов: контекстное меню, клавиши, фон.
*/

/*!
    \typealias NodeScene::NodeCreator

    Функция, создающая ноду на сцене в заданной точке.
*/
/*!
    \enum NodeScene::BackgroundPattern

    Тип фонового рисунка сцены.

    \value None Без рисунка.
    \value Dots Точки.
    \value Grid Сетка.
*/

/*!
    Создаёт сцену с родителем \a parent.
*/
NodeScene::NodeScene(QObject *parent) : QGraphicsScene(parent) {
    // Размер сцены побольше, чтобы можно было её прокручивать
    setSceneRect(-2000, -2000, 4000, 4000);


    // QGraphicsPathItem* pathItem = new QGraphicsPathItem;
    // QPainterPath path;
    // path.moveTo(0,0);
    // path.cubicTo(10, -10, 90, -50, 100, 0);
    // pathItem->setPath(path);
    // pathItem->setPen(QPen(Qt::red, 2));
    // pathItem->setBrush(Qt::NoBrush);
    // this->addItem(pathItem);

}


/*!
    Устанавливает размер рабочей области: \a width на \a height.
*/
void NodeScene::setSceneSize(qreal width, qreal height)
{
    width = qMax(qreal(1), width);
    height = qMax(qreal(1), height);
    setSceneRect(-width / 2.0, -height / 2.0, width, height);
}

/*!
    Устанавливает рисунок фона \a pattern.
*/
void NodeScene::setBackgroundPattern(BackgroundPattern pattern)
{
    m_backgroundPattern = pattern;
    update();
}

/*!
    Возвращает текущий рисунок фона.
*/
NodeScene::BackgroundPattern NodeScene::backgroundPattern() const
{
    return m_backgroundPattern;
}

/*!
    \reimp

    Рисует фон области \a rect с помощью \a painter.
*/
void NodeScene::drawBackground(QPainter *painter, const QRectF &rect)
{
    const auto &appearance = nodeEditorAppearance();
    painter->fillRect(rect, appearance.sceneBackground);
    if (m_backgroundPattern == BackgroundPattern::None)
        return;

    constexpr qreal spacing = 24.0;
    const QRectF area = rect.intersected(sceneRect());
    const qreal left = qFloor(area.left() / spacing) * spacing;
    const qreal top = qFloor(area.top() / spacing) * spacing;
    painter->save();

    if (m_backgroundPattern == BackgroundPattern::Dots) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(appearance.nodeText.red(), appearance.nodeText.green(),
                                 appearance.nodeText.blue(), 55));
        for (qreal x = left; x <= area.right(); x += spacing)
            for (qreal y = top; y <= area.bottom(); y += spacing)
                painter->drawEllipse(QPointF(x, y), 1.2, 1.2);
    } else {
        painter->setPen(QPen(QColor(appearance.nodeText.red(), appearance.nodeText.green(),
                                    appearance.nodeText.blue(), 28), 1));
        for (qreal x = left; x <= area.right(); x += spacing)
            painter->drawLine(QPointF(x, area.top()), QPointF(x, area.bottom()));
        for (qreal y = top; y <= area.bottom(); y += spacing)
            painter->drawLine(QPointF(area.left(), y), QPointF(area.right(), y));
    }
    painter->restore();
}


/*!
    Регистрирует пункт меню \a menuName, создающий ноду функцией \a creator,
    в группе \a groupMenuName.
*/
void NodeScene::registerNodeType(const QString& menuName, NodeCreator creator, const QString &groupMenuName) {
    m_nodeCreators[menuName] = creator;
    std::map<QString, NodeCreator> tmp;
    tmp[menuName] = creator;
    if(m_groupNodeCreators.count(groupMenuName)==0)
        m_groupNodeCreators.insert({groupMenuName, tmp});
    else
        m_groupNodeCreators[groupMenuName].insert({menuName, creator});
}

/*!
    Снимает выделение со всех элементов сцены.
*/
void NodeScene::deSelectedNodes()
{
    QList<QGraphicsItem*> selected = selectedItems();

    for (QGraphicsItem* item : selected){
        item->setSelected(false);
    }
}



/*!
    \reimp

    Клавиша Delete (\a event) удаляет выделенные соединения и ноды.
*/
void NodeScene::keyPressEvent(QKeyEvent *event) {

    /* Проверяем нажатие клавиш Delete или Backspace.
       Удаление реализовано для соединителей и нод, но ноды я удаляю без соединителей (надо исправить). */
    if (event->key() == Qt::Key_Delete) {

        //Список выделенных айтемов (для соединительных линий и нодов разрешено выделение)
        QList<QGraphicsItem*> selected = selectedItems();

        // for (QGraphicsItem* item : selected) {

        //     if (ConnectionItem* conn = dynamic_cast<ConnectionItem*>(item)) {
        //         //Если удаётся привести item к  типу Соединителя, то удаляем
        //         //При удалениии "потерявшегося" Соединителя, программа крашится (нет нод)
        //         removeItem(conn);  //Удаляем со сцены
        //         delete conn;       //Освобождаем память
        //     }else if (NodeItem* node = dynamic_cast<NodeItem*>(item)) {
        //         //Если удаётся привести item к  типу Нод, то удаляем
        //         //Но удаляем без Соединителя. Надо удалить все подключённые соединители.
        //         node->removeConnections();
        //         removeItem(node);
        //         delete node;
        //     }

        // }

        for (QGraphicsItem* item : selected) {
            if (auto* conn = dynamic_cast<ConnectionItem*>(item)) {
                removeItem(conn);
                delete conn;
            }
        }

        for (QGraphicsItem* item : selectedItems()) {
            if (auto* node = dynamic_cast<NodeItem*>(item)) {
                node->removeConnections();
                removeItem(node);
                delete node;
            }
        }
        event->accept();
        QGraphicsScene::keyPressEvent(event);
    } else {
        QGraphicsScene::keyPressEvent(event);
    }
}

/*!
    \reimp

    Передаёт дальше только нажатия левой кнопки (\a event).
*/
void NodeScene::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
    if(event->button() != Qt::LeftButton){
        event->accept();
        return;
    }
    QGraphicsScene::mousePressEvent(event);
}



/*!
    \reimp

    По событию \a event показывает меню создания нод и очистки сцены.
*/
void NodeScene::contextMenuEvent(QGraphicsSceneContextMenuEvent *event) {

    QGraphicsScene::contextMenuEvent(event);

    if (event->isAccepted()) {
        return;
    }

    if (m_groupNodeCreators.empty()) return;

    QMenu menu;
    QPointF scenePos = event->scenePos();
    if(m_groupNodeCreators.size() == 1){
        useMenuGroup = false;
    }
    if(useMenuGroup){
        for (const auto& group : m_groupNodeCreators) {
            // Ноды без группы добавляем прямо в контекстное меню
            QMenu* groupMenu = group.first == "__noname__" ? &menu : menu.addMenu(group.first);
            for (const auto& nodeCreator : group.second) {
                auto name = nodeCreator.first;
                auto creator = nodeCreator.second;
                QAction* action = groupMenu->addAction(name);
                connect(action, &QAction::triggered, this, [this, creator, scenePos]() {
                    creator(this, scenePos);
                });
            }
        }
    }else{
        for (const auto& group : m_groupNodeCreators) {
            for (const auto& nodeCreator : group.second) {
                auto name = nodeCreator.first;
                auto creator = nodeCreator.second;
                QAction* action = menu.addAction(name);
                connect(action, &QAction::triggered, this, [this, creator, scenePos]() {
                    creator(this, scenePos);
                });
            }
        }
    }
    menu.addSeparator();
    QAction* clear = menu.addAction("Очистить");
    connect(clear, &QAction::triggered, this,[this](){
        for (QGraphicsItem* item : this->items()) {
            if (auto* conn = dynamic_cast<ConnectionItem*>(item)) {
                removeItem(conn);
                delete conn;
            }
        }

        for (QGraphicsItem* item : this->items()) {
            if (auto* node = dynamic_cast<NodeItem*>(item)) {
                node->removeConnections();
                removeItem(node);
                delete node;
            }
        }
    });

    menu.exec(event->screenPos());
}

/* Встроенные примеры нод. */

// Кнопка: по нажатию выдаёт случайное число
void NodeScene::createButtonNode(const QPointF& pos) {
    auto* btn = new QPushButton("Отправить сигнал");
    auto* node = new NodeItem("Генератор", btn);
    node->addOutputPin("Out");

    /* Суть этого "сложного коннекта" простая:
       Берём нашу ноду и "пробрасываем её в лямбда-функцию через список захвата [node]
       Получаем указатель на выхдодной PinItem (выходной коннектор).
       Устанавливаем для него значение.
     */

    QObject::connect(btn, &QPushButton::clicked, [node]() {
        if (PinItem* outPin = node->outputPin(0)) {
            outPin->sendValue(rand() % 101);
        }
    });

    addItem(node);
    node->setPos(pos);
}

// Слайдер: значение на входе перемещает ползунок
void NodeScene::createSliderNode(const QPointF& pos) {
    auto* slider = new QSlider(Qt::Horizontal);
    slider->setRange(0, 100);

    auto* node = new NodeItem("Приемник", slider);
    node->addInputPin("In");

    // Логика ползунка
    if (PinItem* inPin = node->inputPin(0)) {
        inPin->setCallback([slider](int value) {
            slider->setValue(value);
        });
    }

    addItem(node);
    node->setPos(pos);
}



// Увеличивает входное значение на 10
void NodeScene::createOperatorNode(const QPointF& pos) {
    // В качестве виджета используем QSpinBox, чтобы видеть проходящее значение
    auto* spinBox = new QSpinBox();
    spinBox->setRange(0, 1000);
    spinBox->setReadOnly(true); // Запретим пока вводить руками, только из Соединителя
    spinBox->setButtonSymbols(QAbstractSpinBox::NoButtons); // Скроем стрелочки (пока)

    auto* node = new NodeItem("Оператор (+10)", spinBox);

    node->addInputPin("In");
    node->addOutputPin("Out");

    // Настраиваем логику прохождения данных сквозь ноду
    if (PinItem* inPin = node->inputPin(0)) {
        inPin->setCallback([spinBox, node](int value) {
            // Принимаем значение на вход
            int result = value + 10;

            // Обновляем внутренний виджет
            spinBox->setValue(result);

            // Сбрасываем на выходной пин
            if (PinItem* outPin = node->outputPin(0)) {
                outPin->sendValue(result);
            }
        });
    }

    addItem(node);
    node->setPos(pos);
}

// Сумматор двух входов
void NodeScene::createSumNode(const QPointF& pos) {
    auto* label = new QLabel("0 + 0 = 0");
    label->setAlignment(Qt::AlignCenter);
    label->setStyleSheet("QLabel { color : #2e71cc; font-weight: bold; font-size: 14px; }");

    auto* node = new NodeItem("Сумматор A + B", label);


    node->addInputPin("A");
    node->addInputPin("B");
    node->addOutputPin("Out");

    struct SumState {
        int valA = 0;
        int valB = 0;
    };
    SumState* state = new SumState; //Тут надо подумать про утечку памяти...

    // Функция пересчета и отправки данных
    auto updateSum = [state, label, node]() {
        int result = state->valA + state->valB;

        // Обновляем текст в виджете, используя для удобства arg()
        label->setText(QString("%1 + %2 = %3").arg(state->valA).arg(state->valB).arg(result));

        // Передаем результат на единственный выходной пин (индекс 0)
        if (PinItem* outPin = node->outputPin(0)) {
            outPin->sendValue(result);
        }
    };

    // Настраиваем логику для первого входа "A" (индекс 0)
    if (PinItem* inPinA = node->inputPin(0)) {
        inPinA->setCallback([state, updateSum](int value) {
            state->valA = value;
            updateSum();
        });
    }

    // Настраиваем логику для второго входа "B" (индекс 1)
    if (PinItem* inPinB = node->inputPin(1)) {
        inPinB->setCallback([state, updateSum](int value) {
            state->valB = value;
            updateSum();
        });
    }

    addItem(node);
    node->setPos(pos);
}
// Переключатель: пропускает значение дальше или нет
void NodeScene::createSwitchNode(const QPointF& pos) {
    QCheckBox* checkBox = new QCheckBox("Пропускать данные");
    checkBox->setChecked(true); // По умолчанию включен
    checkBox->setStyleSheet("QCheckBox { color: white; }");

    auto* node = new NodeItem("Переключатель", checkBox);
    node->addInputPin("In");
    node->addOutputPin("Out");

    // Структура для хранения внутреннего состояния ноды... Тут, наверное, будем много чего, поэтому структура...
    struct SwitchState {
        int lastValue = 0;
    };
    auto* state = new SwitchState();

    // Логика при получении данных на входной пин (индекс 0)
    if (PinItem* inPin = node->inputPin(0)) {
        inPin->setCallback([checkBox, state, node](int value) {
            state->lastValue = value; // Сохраняем последнее пришедшее значение

            // Либо прокидываем данные дальше, либо нет (смотрим состояние)
            if (checkBox->isChecked()) {
                if (PinItem* outPin = node->outputPin(0)) {
                    outPin->sendValue(value);
                }
            }
        });
    }

    // Если пользователь снял-поставил галочку
    connect(checkBox, &QCheckBox::toggled, [checkBox, state, node](bool checked) {
        //checkBox тянем на всякий случай...
        if (checked) {
            if (PinItem* outPin = node->outputPin(0)) {
                outPin->sendValue(state->lastValue);
            }
        }
    });

    addItem(node);
    node->setPos(pos);
}