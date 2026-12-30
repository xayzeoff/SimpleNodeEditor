#include "connectionitem.h"
#include "nodeitem.h"
#include "defines.h"
#include <QPainter>
#include <QGraphicsSceneContextMenuEvent>
#include <QMenu>
#include <QGraphicsScene>
#include <QTimer>

/*!
    \class ConnectionItem
    \inmodule SimpleNodeEditor
    \brief Соединение между выходным и входным пинами.
*/

/*!
    Начинает соединение от пина \a startPin с родителем \a parent.
*/
ConnectionItem::ConnectionItem(PinItem* startPin, QGraphicsItem* parent)
    : QGraphicsPathItem(parent), m_startPin(startPin)
{
    setPen(QPen(nodeEditorAppearance().connection, 2.5, Qt::SolidLine, Qt::RoundCap));
    setZValue(-1);

    //setFlags(QGraphicsItem::ItemIsSelectable | QGraphicsItem::ItemIsFocusable);
    // Оставляем только флаг выделения (ItemIsSelectable), чтобы убрать пунктирную рамку вокруг при выделении
    setFlags(QGraphicsItem::ItemIsSelectable);
    m_endPos = m_startPin->scenePos();
    updatePath();
}

/*!
    Отсоединяет оба пина и передаёт на бывший входной пин значение 0.
*/
ConnectionItem::~ConnectionItem() {
    PinItem* target = m_endPin;

    if (m_startPin) {
        m_startPin->removeConnection(this);
        m_startPin = nullptr;
    }
    if (m_endPin) {
        m_endPin->removeConnection(this);
        m_endPin = nullptr;
    }

    // Отправляем сигнал разрыва цепи уже после того, как связь полностью удалена
    if (target) {
        target->sendValue(0);
    }
}

/*!
    Задаёт конечный пин \a endPin.
*/
void ConnectionItem::setEndPin(PinItem* endPin) {
    m_endPin = endPin;
    updatePath();
}

/*!
    Задаёт позицию свободного конца \a pos в координатах сцены.
*/
void ConnectionItem::setEndPos(const QPointF& pos) {
    m_endPos = pos;
    updatePath();
}


/*!
    Перестраивает кривую по текущим позициям концов.
*/
void ConnectionItem::updatePath() {
    QPointF start = m_startPin->scenePos();
    QPointF end = m_endPin ? m_endPin->scenePos() : m_endPos;

    QPainterPath path;
    path.moveTo(start);

    //Рисуем кривую
    NodeItem* nodeStart = qgraphicsitem_cast<NodeItem*>(m_startPin->parentItem());
    NodeItem* nodeEnd = nullptr;
    if(m_endPin){
        nodeEnd = qgraphicsitem_cast<NodeItem*>(m_endPin->parentItem());
    }

    if(!nodeEnd || nodeStart->fliped() == nodeEnd->fliped()){
        qreal dx = qAbs(end.x() - start.x()) * 0.5;
        path.cubicTo(start.x() + dx, start.y(),
                     end.x() - dx, end.y(),
                     end.x(), end.y());
    }else {
        //Дуга слева
        if(nodeEnd->fliped()){
            qreal dx = qAbs(end.x() - start.x()) * 0.5;
            path.cubicTo(start.x() + dx, start.y(),
                         end.x() + dx, end.y(),
                         end.x(), end.y());
        }else{
            qreal dx = qAbs(end.x() - start.x()) * 0.5;
            path.cubicTo(start.x() - dx, start.y(),
                         end.x() - dx, end.y(),
                         end.x(), end.y());

        }
        //Дуга справа
    }
    setPath(path); //Установка нового пути приведёт к его перерисовке
}

/*!
    Возвращает начальный пин.
*/
PinItem *ConnectionItem::startPin() const
{
    return m_startPin;
}

/*!
    Возвращает конечный пин или \c nullptr.
*/
PinItem *ConnectionItem::endPin() const
{
    return m_endPin;
}
// Расширяем область клика вокруг тонкой кривой линии
/*!
    \reimp

    Расширяет область клика вокруг тонкой линии.
*/
QPainterPath ConnectionItem::shape() const {
    QPainterPathStroker stroker;
    stroker.setWidth(10); // Попадание мышкой в радиусе 10 пикселей от Соединителя
    return stroker.createStroke(path());
}

// Контекстное меню самого Соединителя. Надо домыслить эту часть, чтобы она не конфликтовала с другими контекстными меню на сцене.
/*!
    \reimp

    По событию \a event показывает меню удаления связи.
*/
void ConnectionItem::contextMenuEvent(QGraphicsSceneContextMenuEvent* event) {
    QMenu menu;
    QAction* deleteAction = menu.addAction("Удалить связь");

    event->accept();

    if (menu.exec(event->screenPos()) == deleteAction) {
        if (scene()) {
            scene()->removeItem(this);
        }
        // Откладываем удаление до завершения обработки события меню
        QTimer::singleShot(0, [this]() {
            delete this;
        });
    }
}
//Перерисовыем при смене фокуса
/*!
    \reimp

    Перестраивает кривую при изменении выделения (\a change, \a value).
*/
QVariant ConnectionItem::itemChange(GraphicsItemChange change, const QVariant& value) {
    if (change == ItemSelectedHasChanged) {
        updatePath();
    }
    return QGraphicsPathItem::itemChange(change, value);
}

/*!
    \reimp

    Рисует соединение с помощью \a painter; параметры \a option и \a widget не используются.
*/
void ConnectionItem::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) {
    Q_UNUSED(option);
    Q_UNUSED(widget);

    painter->setRenderHint(QPainter::Antialiasing);

    // Настраиваем перо (цвет и толщину) напрямую перед отрисовкой
    if (isSelected()) {
        // Меняем толщину выделенного Соединителя
        painter->setPen(QPen(nodeEditorAppearance().selectedConnection, 3.5, Qt::SolidLine, Qt::RoundCap));
    } else {
        // Обычное состояние
        painter->setPen(QPen(nodeEditorAppearance().connection, 2.5, Qt::SolidLine, Qt::RoundCap));
    }

    // Рисуем кривую
    painter->drawPath(path());
}
