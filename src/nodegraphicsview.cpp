#include "nodegraphicsview.h"
#include "nodeitem.h"

/*!
    \class NodeGraphicsView
    \brief Основной класс для взаимодействия с пользователем.
    \inmodule SimpleNodeEditor
 */


/*!
    Конструктор класса. В качестве аргумента \a parent принимает
    указатель на родительский виджет.
*/
NodeGraphicsView::NodeGraphicsView(QWidget *parent):QGraphicsView(parent) {
    m_nodeScene = new NodeScene;
    setScene(m_nodeScene);
    setTransformationAnchor(NodeGraphicsView::AnchorUnderMouse);
    setDragMode(NodeGraphicsView::RubberBandDrag);
    setFocusPolicy(Qt::StrongFocus);
    setOptimizationFlag(QGraphicsView::DontAdjustForAntialiasing);
    setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
    setRenderHint(QPainter::Antialiasing);
}

/*!
    \reimp
    Обрабатывает события колеса мыши \a event, изменяя масштаб сцены.

    \note Колесо мыши работает вместе с \b{ctrl}.
*/
void NodeGraphicsView::wheelEvent(QWheelEvent *event)
{
    if(!(event->modifiers() & Qt::ControlModifier)){
        QGraphicsView::wheelEvent(event);
        return;
    }
    const qreal scaleFactor = 1.15;

    if(event->angleDelta().y()>0){
        scale(scaleFactor, scaleFactor);
    }else{
        scale(1.0 / scaleFactor, 1.0 / scaleFactor);
    }

    event->accept();
}

/*!
    \reimp

    Пока зажат пробел (\a event), сцену можно перетаскивать мышью.
*/
void NodeGraphicsView::keyPressEvent(QKeyEvent *event)
{
    qDebug()<< "2222";
    if(event->key() == Qt::Key_Space && !event->isAutoRepeat()){
        setDragMode(NodeGraphicsView::ScrollHandDrag);
        event->accept();
        return;
    }
    QGraphicsView::keyPressEvent(event);
}

/*!
    \reimp

    При отпускании пробела (\a event) возвращает выделение рамкой.
*/
void NodeGraphicsView::keyReleaseEvent(QKeyEvent *event)
{
    if(event->key() == Qt::Key_Space && !event->isAutoRepeat()){
        setDragMode(NodeGraphicsView::RubberBandDrag);
        event->accept();
        return;
    }
    QGraphicsView::keyReleaseEvent(event);
}

/*!
    Регистрирует пункт \a menuName в группе \a groupMenuName; ноду создаёт \a creator.
*/
void NodeGraphicsView::registerNodeType(const QString &groupMenuName, const QString &menuName, NodeScene::NodeCreator creator)
{
    m_nodeScene->registerNodeType(menuName, creator, groupMenuName);
}

/*!
    Регистрирует пункт \a menuName без группы; ноду создаёт \a creator.
*/
void NodeGraphicsView::registerNodeType(const QString& menuName, NodeScene::NodeCreator creator){
    m_nodeScene->registerNodeType(menuName, creator);
}



/*!
    \brief Устанавливает размер рабочей области сцены.
    \a width и \a height задают ширину и высоту в координатах сцены.
*/
void NodeGraphicsView::setSceneSize(qreal width, qreal height)
{
    m_nodeScene->setSceneSize(width, height);
}

/*!
    \brief Задаёт рисунок фона сцены \a pattern.
*/
void NodeGraphicsView::setBackgroundPattern(NodeScene::BackgroundPattern pattern)
{
    m_nodeScene->setBackgroundPattern(pattern);
}

/*!
    \brief Применяет цвета \a appearance ко всем нодам и соединениям.
*/
void NodeGraphicsView::setAppearance(const NodeEditorAppearance &appearance)
{
    nodeEditorAppearance() = appearance;
    for (QGraphicsItem *item : m_nodeScene->items()) {
        if (auto *node = dynamic_cast<NodeItem *>(item))
            node->applyAppearance();
        else
            item->update();
    }
    m_nodeScene->update();
}

/*!
    \brief Возвращает текущую цветовую схему редактора.
*/
NodeEditorAppearance NodeGraphicsView::appearance() const
{
    return nodeEditorAppearance();
}
