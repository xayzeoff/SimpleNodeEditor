#include <QApplication>
#include <QGraphicsView>
#include <time.h>
#include "nodegraphicsview.h"
#include <QMainWindow>
#include <QPushButton>
#include "nodeitem.h"
#include <QSlider>
#include <QSpinBox>
#include <QCheckBox>
#include <QLabel>
#include <QLineEdit>
#include <QGridLayout>
#include <QColorDialog>
#include <QPixmap>

int main(int argc, char *argv[]) {

    QApplication a(argc, argv);
    srand(time(0));

    QMainWindow mainWindow;
    mainWindow.resize(800, 600);

    NodeGraphicsView* view = new NodeGraphicsView(&mainWindow);

    view->setSceneSize(5000, 3000);
    view->setBackgroundPattern(NodeScene::BackgroundPattern::Dots);

    NodeEditorAppearance colors = view->appearance(); // настройки всех цветов

    //Настройки глобальны для примера

    /*colors.nodeBody = QColor("#242834");
    colors.nodeHeader = QColor("#30394d");
    colors.selection = QColor("#ffb454");
    colors.connection = QColor("#8b9cff") ;*/


    /*NodeItemAppearance look; настройки до создания ноды

    look.body = QColor("#263449");      // тело
    look.header = QColor("#315b83");    // заголовок
    look.text = QColor("#ffffff");      // текст
    look.border = QColor("#5b8db8");    // рамка
    look.selection = QColor("#ffd166"); // выделение
    look.accent = QColor("#7bdff2");    // акцентная точка

    auto* node = new NodeItem("Моя нода", nullptr, look); */

    // После создания ноды

    /*node->setBodyColor(QColor("#263449"));
    node->setHeaderColor(Qt::blue);
    node->setTextColor(Qt::white);
    node->setBorderColor(Qt::cyan);
    node->setSelectionColor(Qt::yellow);
    node->setAccentColor(Qt::green);
    node->resetAppearance(); -  cбросить до глобальных настроек */

    view->setAppearance(colors);

    mainWindow.setCentralWidget(view);

    view->registerNodeType("Источники", "Добавить генератор", [](QGraphicsScene* s, const QPointF& pos){

        NodeItemAppearance look;
        look.body = QColor("#263449");      // тело
        look.header = QColor("#315b83");    // заголовок
        look.text = QColor("#ffffff");      // текст
        look.border = QColor("#5b8db8");    // рамка
        look.selection = QColor("#ffd166"); // выделение
        look.accent = QColor("#7bdff2");    // акцентная точка


        auto* btn = new QPushButton("Отправить сигнал");
        auto* node = new NodeItem("Генератор", btn, look);
        node->addOutputPin("Out");

        /*  Суть этого "сложного коннекта" простая:
            Берём нашу ноду и "пробрасываем её в лямбда-функцию через список захвата [node]
            Получаем указатель на выхдодной PinItem (выходной коннектор).
            Устанавливаем для него значение.
        */

        QObject::connect(btn, &QPushButton::clicked, [node]() {
            if (PinItem* outPin = node->outputPin(0)) {
                outPin->sendValue(rand() % 101);
            }
        });

        s->addItem(node);
        node->setPos(pos);

    });

    view->registerNodeType("Приемники", "Добавить Slider", [](QGraphicsScene* s, const QPointF& pos){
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

        s->addItem(node);
        node->setPos(pos);

    });

    view->registerNodeType("Приемники", "Добавить Frame", [](QGraphicsScene* s, const QPointF& pos){

        // Пример ноды  с Frame

        QFrame* frame = new QFrame;
        QGridLayout* layout = new QGridLayout;
        frame->setLayout(layout);
        QLabel* lb1 = new QLabel("Текст",frame);
        QLineEdit *ln1 = new QLineEdit("0", frame);

        layout->addWidget(ln1,0,1);
        layout->addWidget(lb1,0,0);

        QLabel* lb2 = new QLabel("Текст",frame);
        QLineEdit *ln2 = new QLineEdit("0", frame);

        layout->addWidget(ln2,1,1);
        layout->addWidget(lb2,1,0);


        auto* node = new NodeItem("Frame", frame);
        node->addInputPin("In");
        node->addOutputPin("Out");

        auto updateSum = [ln1, ln2, node]() {

            int result = ln1->text().toInt() + ln2->text().toInt();

            // Передаем результат на единственный выходной пин (индекс 0)
            if (PinItem* outPin = node->outputPin(0)) {
                outPin->sendValue(result);
            }
        };
        QObject::connect(ln1, &QLineEdit::textEdited, updateSum);
        QObject::connect(ln2, &QLineEdit::textEdited, updateSum);



        s->addItem(node);
        node->setPos(pos);

    });



    view->registerNodeType("Источники","Добавить число", [](QGraphicsScene* s, const QPointF& pos){
        // В качестве виджета используем QSpinBox, чтобы видеть проходящее значение
        auto* lineEdit = new QLineEdit();
        auto* node = new NodeItem("Число", lineEdit);

        node->addInputPin("In");
        node->addOutputPin("Out");

        // Настраиваем логику прохождения данных сквозь ноду
        if (PinItem* inPin = node->inputPin(0)) {
            inPin->setCallback([lineEdit, node](int value) {
                // Принимаем значение на вход
                int result = lineEdit->text().toInt();

                // Обновляем внутренний виджет
                lineEdit->setText(lineEdit->text());

                // Сбрасываем на выходной пин
                if (PinItem* outPin = node->outputPin(0)) {
                    outPin->sendValue(result);
                }
            });
        }
        QObject::connect(lineEdit, &QLineEdit::textEdited, [node](QString val) {
            if (PinItem* outPin = node->outputPin(0)) {
                outPin->sendValue(val.toInt());
            }
        });
        node->setConnectCallback([node, lineEdit](){
            qDebug()<< "Callback";
            if (PinItem* outPin = node->outputPin(0)) {
                outPin->sendValue(lineEdit->text().toInt());
            }
        });

        s->addItem(node);
        node->setPos(pos);
    });


    view->registerNodeType("Источники","Добавить цвет", [](QGraphicsScene* s, const QPointF& pos){

        auto* lineEdit = new QLineEdit();
        auto* btn = new QPushButton();
        QFrame* frame = new QFrame;
        QGridLayout* layout = new QGridLayout();
        frame->setLayout(layout);
        layout->addWidget(lineEdit, 0, 0);
        layout->addWidget(btn,0, 1);

        auto* node = new NodeItem("Цвет", frame);

        node->addInputPin("In");
        node->addOutputPin("Out");

        // Настраиваем логику прохождения данных сквозь ноду
        if (PinItem* inPin = node->inputPin(0)) {
            inPin->setCallback([lineEdit, node](int value) {
                // Принимаем значение на вход
                int result = lineEdit->text().toInt();

                // Обновляем внутренний виджет
                lineEdit->setText(lineEdit->text());

                // Сбрасываем на выходной пин
                if (PinItem* outPin = node->outputPin(0)) {
                    outPin->sendValue(result);
                }
            });
        }
        QObject::connect(lineEdit, &QLineEdit::textEdited, [node](QString val) {
            if (PinItem* outPin = node->outputPin(0)) {
                outPin->sendValue(val.toInt());
            }
        });
        QObject::connect(btn, &QPushButton::clicked, [btn, lineEdit]() {
            QColor color = QColorDialog::getColor(Qt::white);
            if(color.isValid()){
                lineEdit->setText(color.name());
            }
        });


        node->setConnectCallback([node, lineEdit](){
            qDebug()<< "Callback";
            if (PinItem* outPin = node->outputPin(0)) {
                outPin->sendValue(lineEdit->text().toInt());
            }
        });

        s->addItem(node);
        node->setPos(pos);
    });



    view->registerNodeType("Приемники", "Результат", [](QGraphicsScene* s, const QPointF& pos){
        // В качестве виджета используем QSpinBox, чтобы видеть проходящее значение
        auto* spinBox = new QSpinBox();
        spinBox->setRange(0, 1000);
        spinBox->setReadOnly(true); // Запретим пока вводить руками, только из Соединителя
        spinBox->setButtonSymbols(QAbstractSpinBox::NoButtons); // Скроем стрелочки (пока)

        auto* node = new NodeItem("Результат", spinBox);

        node->addInputPin("In");
        node->addOutputPin("Out");

        // Настраиваем логику прохождения данных сквозь ноду
        if (PinItem* inPin = node->inputPin(0)) {
            inPin->setCallback([spinBox, node](int value) {
                qDebug() << value;
                // Принимаем значение на вход
                int result = value;

                // Обновляем внутренний виджет
                spinBox->setValue(result);

                // Сбрасываем на выходной пин
                if (PinItem* outPin = node->outputPin(0)) {
                    outPin->sendValue(result);
                }
            });
        }
        QObject::connect(spinBox, &QSpinBox::valueChanged, [node](int val) {
            if (PinItem* outPin = node->outputPin(0)) {
                outPin->sendValue(val);
            }
        });

        s->addItem(node);
        node->setPos(pos);
    });



    view->registerNodeType("Приемники","Добавить Сумму", [](QGraphicsScene* s, const QPointF& pos){
        auto* label = new QLabel("0 + 0 = 0");
        label->setAlignment(Qt::AlignCenter);
        //label->setStyleSheet("QLabel { color : #2e71cc; font-weight: bold; font-size: 14px; }");

        auto* node = new NodeItem("Сумма A + B", label);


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

        s->addItem(node);
        node->setPos(pos);
    });

    view->registerNodeType("Приемники", "Добавить Разность", [](QGraphicsScene* s, const QPointF& pos){
        auto* label = new QLabel("0 - 0 = 0");
        label->setAlignment(Qt::AlignCenter);
        //label->setStyleSheet("QLabel { color : #2e71cc; font-weight: bold; font-size: 14px; }");

        auto* node = new NodeItem("Разность A - B", label);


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
            int result = state->valA - state->valB;

            // Обновляем текст в виджете, используя для удобства arg()
            label->setText(QString("%1 - %2 = %3").arg(state->valA).arg(state->valB).arg(result));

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

        s->addItem(node);
        node->setPos(pos);
    });


    view->registerNodeType("Добавить checkBox", [](QGraphicsScene* s, const QPointF& pos){
        QCheckBox* checkBox = new QCheckBox("Пропускать данные");
        checkBox->setChecked(true); // По умолчанию включен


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
        QObject::connect(checkBox, &QCheckBox::toggled, [checkBox, state, node](bool checked) {
            //checkBox тянем на всякий случай...
            if (checked) {
                if (PinItem* outPin = node->outputPin(0)) {
                    outPin->sendValue(state->lastValue);
                }
            }
        });

        s->addItem(node);
        node->setPos(pos);
    });

    /* Добавляем батарейку
     * В Ноду добавляем метод, который принимает копию QPixmap
     */
    view->registerNodeType("Электрика", "Батарейка", [](QGraphicsScene* s, const QPointF& pos) {
        auto* node = new NodeItem("Батарейка");
        QPixmap pix(":/resources/images/battery.png");
        node->setPixmap(pix);
        node->setSelectionOutline(NodeItem::SelectionOutline::Contour);   // по контуру
        //node->setSelectionOutline(NodeItem::SelectionOutline::Rectangle); // пунктирный квадрат, как было

        auto* plusPin  = node->addOutputPin("+", QPointF(pix.width()-15, 0));
        auto* minusPin = node->addInputPin("-", QPointF(15,0));
        plusPin->setShowLabel(false);
        minusPin->setShowLabel(false);

        /* Защита от бесконечного повторения */
        auto isClosed = std::make_shared<bool>(false);

        /* Пробный импульс */
        node->setConnectCallback([plusPin, isClosed]() {
            *isClosed = false;
            plusPin->sendValue(1);
        });

        minusPin->setCallback([plusPin, isClosed](int value) {
            if (value == 1 && !(*isClosed)) {
                *isClosed = true;
                //Пока в качестве тока число 100
                plusPin->sendValue(100);
            } else if (value == 0) {
                *isClosed = false;
                plusPin->sendValue(0);
            }
        });

        s->addItem(node);
        node->setPos(pos);
    });

    view->registerNodeType("Электрика", "Лампочка", [](QGraphicsScene* s, const QPointF& pos) {
        auto* node = new NodeItem("Лампочка");
        QPixmap pixOff(":/resources/images/lamp_off.png");
        QPixmap pixOn(":/resources/images/lamp_on.png");
        QPixmap pixLow(":/resources/images/lamp_low.png");
        node->setPixmap(pixOff);

         auto* inPin  = node->addInputPin("In", QPointF(15, pixOff.height() / 2 + 10));
        auto* outPin = node->addOutputPin("Out", QPointF(pixOff.width()-20, pixOff.height() / 2+10));
        inPin->setShowLabel(false);
        outPin->setShowLabel(false);


        inPin->setCallback([node, outPin, pixOff, pixLow, pixOn](int value) {
            if (value >= 80) {
                node->setPixmap(pixOn);
            } else if (value >= 2) {
                node->setPixmap(pixLow);
            } else {
                node->setPixmap(pixOff);
            }
            outPin->sendValue(value);
        });


        node->setConnectCallback([outPin, pixOff, pixOn, node]() {
            outPin->sendValue(1);
        });

        s->addItem(node);
        node->setPos(pos);
    });
    view->registerNodeType("Электрика", "Резистор", [](QGraphicsScene* s, const QPointF& pos) {
        auto* node = new NodeItem("Резистор");
        QPixmap pix(":/resources/images/resistor.png");
        node->setPixmap(pix);

        auto* inPin  = node->addInputPin("In", QPointF(0, pix.height() / 2.0));
        auto* outPin = node->addOutputPin("Out", QPointF(pix.width(), pix.height() / 2.0));
        inPin->setShowLabel(false);
        outPin->setShowLabel(false);

        // Состояние резистора: множитель ослабления (или сопротивление) и последний входной сигнал
        struct ResistorState {
            int resistance = 50; // Насколько уменьшаем ток (по умолчанию 50)
            int lastInput = 0;   // Запоминаем последнее пришедшее значение
        };
        auto state = std::make_shared<ResistorState>();

        // Функция пересчета и отправки тока дальше
        auto recalculate = [state, outPin]() {
            int val = state->lastInput;
            if (val == 0 || val == 1) {
                outPin->sendValue(val);
            } else {
                // Уменьшаем рабочий ток на величину сопротивления, но оставляем >= 2 (цепь замкнута)
                int outputCurrent = std::max(2, val - state->resistance);
                outPin->sendValue(outputCurrent);
            }
        };

        // Логика прихода сигнала на вход
        inPin->setCallback([state, recalculate](int value) {
            state->lastInput = value;
            recalculate();
        });

        // Настройка контекстного меню конкретно для резистора
        node->setContextMenuBuilder([state, recalculate](QMenu& menu) {
            menu.addSection("Сопротивление");

            QAction* r10  = menu.addAction("10 Ом (слабое)");
            QAction* r50  = menu.addAction("50 Ом (среднее)");
            QAction* r90  = menu.addAction("90 Ом (сильное)");

            // Ставим галочку напротив текущего выбранного номинала
            r10->setCheckable(true);
            r50->setCheckable(true);
            r90->setCheckable(true);

            r10->setChecked(state->resistance == 10);
            r50->setChecked(state->resistance == 50);
            r90->setChecked(state->resistance == 90);

            QObject::connect(r10, &QAction::triggered, [state, recalculate]() {
                state->resistance = 10;
                recalculate();
            });
            QObject::connect(r50, &QAction::triggered, [state, recalculate]() {
                state->resistance = 50;
                recalculate();
            });
            QObject::connect(r90, &QAction::triggered, [state, recalculate]() {
                state->resistance = 90;
                recalculate();
            });
        });

        s->addItem(node);
        node->setPos(pos);
    });

    mainWindow.show();

    return a.exec();
}
