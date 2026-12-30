#include "pinitem.h"
#include "connectionitem.h"
#include <QGraphicsSceneMouseEvent>
#include <QGraphicsScene>
#include "connectionitem.h"
#include <QPainter>
#include <QDebug>
#include "nodeitem.h"
#include "defines.h"

/*!
    \class PinItem
    \inmodule SimpleNodeEditor
    \brief Входной или выходной пин ноды, принимающий и передающий данные.
*/

/*!
    Создаёт пин с именем \a name и родителем \a parent.
    Если \a isOutput равен \c true, пин выходной, иначе входной.
*/
PinItem::PinItem(bool isOutput, const QString& name, QGraphicsItem* parent)
    : QGraphicsItem(parent), m_isOutput(isOutput), m_name(name)
{
    //Включаем реакцию на появление указателя мыши в пределах айтема
    setAcceptHoverEvents(true);

}

/*!
    \reimp
*/
QRectF PinItem::boundingRect() const {
    QFontMetricsF metrics(QFont("Segoe UI", 8));
    qreal textWidth = metrics.horizontalAdvance(m_name);
    if (m_isOutput)
        return QRectF(-textWidth - 16, -9, textWidth + 25, 18);
    return QRectF(-9, -9, textWidth + 25, 18);
}

/*!
    \reimp

    Область реакции на мышь ограничена кружком пина без подписи.
*/
QPainterPath PinItem::shape() const
{
    QPainterPath path;
    path.addRect(-8, -8, 16, 16);
    return path;
}

/*!
    \reimp

    Рисует пин и его подпись с помощью \a painter.
*/
void PinItem::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) {
    painter->setRenderHint(QPainter::Antialiasing);

    const QColor color = m_isOutput ? nodeEditorAppearance().sourcePin : nodeEditorAppearance().inputPin;
    const QColor bodyColor = nodeEditorAppearance().pinBody;
    const bool connected = !m_connections.isEmpty();

    // Мягкое свечение при наведении
    if (m_hovered) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(color.red(), color.green(), color.blue(), 50));
        painter->drawEllipse(QRectF(-9, -9, 18, 18));
    }

    // Кольцо; заполнено, если пин подключён
    painter->setPen(QPen(color, 2));
    painter->setBrush(connected ? color : bodyColor);
    painter->drawEllipse(QRectF(-5, -5, 10, 10));

    // Подпись
    if (m_showLabel && !m_name.isEmpty()) {
        QFont font("Segoe UI", 8);
        painter->setFont(font);
        painter->setPen(nodeEditorAppearance().pinText);

        QFontMetricsF metrics(font);
        qreal textWidth = metrics.horizontalAdvance(m_name);
        qreal textHeight = metrics.height();
        NodeItem* node = qgraphicsitem_cast<NodeItem*>(this->parentItem());
        QRectF textRect;
        if(!node->fliped()){
            textRect = m_isOutput
                ? QRectF(-textWidth - 14, -textHeight / 2, textWidth, textHeight)  // слева от выходного пина
                : QRectF(14, -textHeight / 2, textWidth, textHeight);              // справа от входного
        }else{
            textRect = m_isOutput
                ? QRectF(14, -textHeight / 2, textWidth, textHeight)                // справа от выходного пина
                : QRectF(-textWidth - 14, -textHeight / 2, textWidth, textHeight);  // слева от входного пина

        }
        painter->drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, m_name);
    }
}

/*!
    \reimp

    Включает подсветку пина.
*/
void PinItem::hoverEnterEvent(QGraphicsSceneHoverEvent*) { m_hovered = true;  update(); }
/*!
    \reimp

    Выключает подсветку пина.
*/
void PinItem::hoverLeaveEvent(QGraphicsSceneHoverEvent*) { m_hovered = false; update(); }

/*!
    Возвращает \c true для выходного пина.
*/
bool PinItem::isOutput() const
{
    return m_isOutput;
}

/*!
    Добавляет соединение \a conn в список пина.
*/
void PinItem::addConnection(ConnectionItem *conn)
{
    m_connections.append(conn);
    update();
}

/*!
    Убирает соединение \a conn из списка пина. Сам объект не удаляется.
*/
void PinItem::removeConnection(ConnectionItem *conn)
 {
    m_connections.removeOne(conn);
    update();
 }

/*!
    Возвращает соединения пина.
*/
 QVector<ConnectionItem *> PinItem::connections()
 {
     return m_connections;
 }

/*!
    Задаёт функцию \a callback, которую входной пин вызывает при получении данных.
*/
 void PinItem::setCallback(std::function<void (int)> callback)
 {
     m_callback = callback;
 }

/*!
    \reimp

    Левая кнопка на выходном пине (\a event) начинает новое соединение.
*/
void PinItem::mousePressEvent(QGraphicsSceneMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        // Начинаем тянуть Соединитель
        if (m_isOutput) {
            m_tempConnection = new ConnectionItem(this);
            scene()->addItem(m_tempConnection);
        }
    } else {
        QGraphicsItem::mousePressEvent(event);
    }
}

/*!
    \reimp

    Тянет временное соединение за курсором (\a event).
*/
void PinItem::mouseMoveEvent(QGraphicsSceneMouseEvent* event) {
    if (m_tempConnection) {
        // Обновляем позицию конца Соединителя под указателем мыши
        m_tempConnection->setEndPos(event->scenePos());
    } else {
        QGraphicsItem::mouseMoveEvent(event);
    }
}

/*!
    \reimp

    Если кнопка отпущена (\a event) над входным пином другой ноды, фиксирует
    соединение, иначе удаляет временное.
*/
void PinItem::mouseReleaseEvent(QGraphicsSceneMouseEvent* event) {
    if (m_tempConnection) {
        // Ищем, есть ли пин в точке отпускания мыши
        QList<QGraphicsItem*> items = scene()->items(event->scenePos());
        PinItem* targetPin = nullptr;

        for (QGraphicsItem* item : items) {
            if (auto* pin = dynamic_cast<PinItem*>(item)) {
                // Если это Другой пин и он из другой ноды
                if (!pin->isOutput() && pin->parentItem() != this->parentItem()) {
                    targetPin = pin;
                    break;
                }
            }
        }

        if (targetPin) {
            // Если нашли валидный входной пин, фиксируем связь
            m_tempConnection->setEndPin(targetPin);
            this->addConnection(m_tempConnection);
            targetPin->addConnection(m_tempConnection);
            NodeItem* node = qgraphicsitem_cast<NodeItem*>(this->parentItem());
            node->sendConnectCallback();
        } else {
            // Если отпустили в пустоту, удаляем Соединитель
            delete m_tempConnection;
        }
        m_tempConnection = nullptr;
    } else {
        QGraphicsItem::mouseReleaseEvent(event);
    }
}

/*!
    Возвращает имя пина.
*/
QString PinItem::name() const
{
    return m_name;
}
/*!
    Передаёт \a value. Выходной пин отправляет значение по всем соединениям,
    входной вызывает функцию, заданную setCallback().
*/
void PinItem::sendValue(int value) {
    if (m_isOutput) {
        for (ConnectionItem* conn : m_connections) {
            if (conn->endPin()) {
                conn->endPin()->sendValue(value);
            }
        }
    } else {

        if (m_callback) {
            m_callback(value);
        }
    }
}



/* Методы для котноля флагов ручного и автоматического размещения */
/*!
    Отмечает, размещён ли пин вручную (\a custom).
*/
void PinItem::setHasCustomPos(bool custom) {
    m_hasCustomPos = custom;
}

/*!
    Возвращает \c true, если пин размещён вручную.
*/
bool PinItem::hasCustomPos() const {
    return m_hasCustomPos;
}
/*!
    Включает или выключает подпись пина согласно \a show.
*/
void PinItem::setShowLabel(bool show) {
    if (m_showLabel != show) {
        prepareGeometryChange();
        m_showLabel = show;
        update();
    }
}

/*!
    Возвращает \c true, если подпись пина отображается.
*/
bool PinItem::showLabel() const {
    return m_showLabel;
}
