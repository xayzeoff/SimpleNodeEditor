#include "nodeitem.h"
#include <QPainter>
#include <QVBoxLayout>
#include <QGraphicsSceneMouseEvent>
#include <QGraphicsScene>
#include "connectionitem.h"
#include <QPalette>
#include "defines.h"
#include "nodescene.h"
#include <QPixmap>
#include <QTimer>
#include <QImage>
#include <QtMath>

namespace {
constexpr qreal kContourWidth = 2.0; // толщина обводки по контуру
}

/*!
    \class NodeItem
    \inmodule SimpleNodeEditor
    \brief Графический элемент-нода редактора.
*/

/*!
    \class NodeItemAppearance
    \inmodule SimpleNodeEditor
    \brief Индивидуальные цвета одной ноды.

    Не заданный цвет (QColor по умолчанию) наследуется из глобальной темы.
*/
/*!
    \variable NodeItemAppearance::body
    \brief Цвет тела.
*/
/*!
    \variable NodeItemAppearance::header
    \brief Цвет заголовка.
*/
/*!
    \variable NodeItemAppearance::text
    \brief Цвет текста.
*/
/*!
    \variable NodeItemAppearance::border
    \brief Цвет рамки.
*/
/*!
    \variable NodeItemAppearance::selection
    \brief Цвет выделения.
*/
/*!
    \variable NodeItemAppearance::accent
    \brief Цвет акцентной точки.
*/
/*!
    \variable NodeItemAppearance::widgetBase
    \brief Цвет фона полей ввода.
*/
/*!
    \variable NodeItemAppearance::widgetWindow
    \brief Цвет фона встроенного виджета.
*/
/*!
    \variable NodeItemAppearance::widgetText
    \brief Цвет текста в полях ввода.
*/
/*!
    \variable NodeItemAppearance::widgetWindowText
    \brief Цвет текста на фоне виджета.
*/
/*!
    \variable NodeItemAppearance::widgetButton
    \brief Цвет кнопок.
*/
/*!
    \variable NodeItemAppearance::widgetButtonText
    \brief Цвет текста кнопок.
*/
/*!
    \enum NodeItem::SelectionOutline

    Способ обводки выделенной ноды с картинкой.

    \value Rectangle Пунктирный прямоугольник вокруг картинки.
    \value Contour Линия по контуру непрозрачной части картинки (по умолчанию).
*/
/*!
    \typealias NodeItem::ContextMenuBuilder

    Функция, добавляющая свои пункты в контекстное меню ноды.
*/

/*!
    \reimp

    При перемещении ноды (\a change, \a value) перестраивает её соединения.
*/
QVariant NodeItem::itemChange(GraphicsItemChange change, const QVariant& value) {
    // Проверяем, что сдвинулась именно позиция ноды
    if (change == ItemPositionHasChanged) {
        // Перерисовываем все Соединители
        auto updateNodeConnections = [](const QVector<PinItem*>& pins) {
            for (PinItem* pin : pins) {
                for (ConnectionItem* conn : pin->connections()) {
                    conn->updatePath();
                }
            }
        };

        // Обновляем связи для всех входных и выходных пинов этой ноды
        updateNodeConnections(m_inputs);
        updateNodeConnections(m_outputs);
    }

    return QGraphicsItem::itemChange(change, value);
}



/*!
    Создаёт ноду с заголовком \a title и глобальной темой редактора.
    \a embeddedWidget встраивается в ноду, \a parent задаёт родительский элемент.
*/
NodeItem::NodeItem(const QString& title, QWidget* embeddedWidget, QGraphicsItem* parent)
    : NodeItem(title, embeddedWidget, NodeItemAppearance{}, parent)
{}

/*!
    Создаёт ноду с заголовком \a title, виджетом \a embeddedWidget,
    индивидуальными цветами \a appearance и родителем \a parent.
*/
NodeItem::NodeItem(const QString& title, QWidget* embeddedWidget,
                   const NodeItemAppearance& appearance, QGraphicsItem* parent)
    : QObject(nullptr), QGraphicsItem(parent), m_title(title), m_appearance(appearance)
{
    //QGraphicsItem::ItemSendsGeometryChanges - очень удобная штука!
    //Мы автоматом говорим, что оповещаем сцену и другие элементы, что изменилась геометрия (положение, размеры) айтема.
    //Он автоматом вызвает itemChange()
    setFlags(QGraphicsItem::ItemIsMovable |
             QGraphicsItem::ItemIsSelectable |
             QGraphicsItem::ItemSendsGeometryChanges);

    if (embeddedWidget) {
        m_proxyWidget = new QGraphicsProxyWidget(this);
        QPalette pal = m_proxyWidget->palette();
        const auto &appearance = nodeEditorAppearance();
        pal.setColor(QPalette::Base, appearance.widgetBase);
        pal.setColor(QPalette::Window, appearance.widgetWindow);
        pal.setColor(QPalette::WindowText, appearance.widgetWindowText);
        pal.setColor(QPalette::Text, appearance.widgetText);
        pal.setColor(QPalette::ButtonText, appearance.widgetButtonText);
        pal.setColor(QPalette::Button, appearance.widgetButton);
        QFont font("Segoe UI", 9);
        font.setWeight(QFont::DemiBold);
        embeddedWidget->setFont(font);
        embeddedWidget->setPalette(pal);
        m_proxyWidget->setWidget(embeddedWidget);
        embeddedWidget->installEventFilter(this);

    }
    updateLayout();
    applyAppearance();
}

/*!
    Уничтожает ноду.
*/
NodeItem::~NodeItem()
{

}

/*!
    \reimp

    Включает запас вокруг ноды под тень и обводку.
*/
QRectF NodeItem::boundingRect() const {
    const qreal m = 14; // запас вокруг ноды под мягкую тень
    return QRectF(-m, -m, m_width + 2 * m, m_height + 2 * m);
}

/*!
    \reimp

    Рисует ноду с помощью \a painter. Если задана картинка, рисуется только она
    и, для выделенной ноды, обводка согласно selectionOutline().
*/
void NodeItem::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) {
    painter->setRenderHint(QPainter::Antialiasing);

    /* Для работы с картинками.
       Если нода содержит изображение, то рисуем её иначе. Показываем
       картинку, а остальное не рисуем.
    */
    if (!m_pixmap.isNull()) {
        painter->drawPixmap(0, 0, m_pixmap);

        // Выделение: по контуру непрозрачной части картинки или прямоугольником
        if (isSelected()) {
            const QColor color = resolvedColor(m_appearance.selection, nodeEditorAppearance().selection);
            if (m_selectionOutline == SelectionOutline::Contour) {
                painter->setRenderHint(QPainter::SmoothPixmapTransform);
                painter->drawPixmap(QPointF(-kContourWidth, -kContourWidth), contourPixmap(color));
            } else {
                painter->setPen(QPen(color, 2, Qt::DashLine));
                painter->setBrush(Qt::NoBrush);
                painter->drawRoundedRect(QRectF(0, 0, m_width, m_height), 6, 6);
            }
        }
        return;
    }

    //--------------------------------------------------------------------
    const QRectF body(0, 0, m_width, m_height);
    const qreal radius = 10;

    // Акцентный цвет зависит от роли ноды: источник / приёмник / обработчик
    QColor accent = m_appearance.accent.isValid()
                        ? m_appearance.accent
                        : resolvedColor(m_appearance.selection, nodeEditorAppearance().selection);
    if (!m_appearance.accent.isValid()) {
        if (m_inputs.isEmpty() && !m_outputs.isEmpty()) accent = nodeEditorAppearance().sourcePin;
        if (!m_inputs.isEmpty() && m_outputs.isEmpty()) accent = nodeEditorAppearance().inputPin;
    }

    // Мягкая тень: несколько полупрозрачных слоёв
    painter->setPen(Qt::NoPen);
    for (int i = 0; i < 6; ++i) {
        qreal g = i * 2;
        painter->setBrush(QColor(0, 0, 0, 14));
        painter->drawRoundedRect(body.adjusted(-g, -g + 4, g, g + 4), radius + g, radius + g);
    }

    // Тело
    QPainterPath bodyPath;
    bodyPath.addRoundedRect(body, radius, radius);
    painter->setBrush(resolvedColor(m_appearance.body, nodeEditorAppearance().nodeBody));
    painter->drawPath(bodyPath);

    // Заголовок (плоская заливка, обрезанная по скруглённому телу)
    painter->save();
    painter->setClipPath(bodyPath);
    painter->fillRect(QRectF(0, 0, m_width, m_headerHeight), resolvedColor(m_appearance.header, nodeEditorAppearance().nodeHeader));
    painter->setPen(QPen(QColor(255, 255, 255, 14), 1));
    painter->drawLine(QPointF(0, m_headerHeight), QPointF(m_width, m_headerHeight));
    painter->restore();

    // Тонкая обводка; при выделении — акцентная
    painter->setBrush(Qt::NoBrush);
    painter->setPen(isSelected() ? QPen(resolvedColor(m_appearance.selection, nodeEditorAppearance().selection), 1.6) : QPen(resolvedColor(m_appearance.border, nodeEditorAppearance().nodeBorder), 1));
    painter->drawRoundedRect(body, radius, radius);

    // Акцентная точка + заголовок
    painter->setPen(Qt::NoPen);
    painter->setBrush(accent);
    painter->drawEllipse(QPointF(16, m_headerHeight / 2), 3.5, 3.5);

    QFont font("Segoe UI", 9);
    font.setWeight(QFont::DemiBold);
    painter->setFont(font);
    painter->setPen(resolvedColor(m_appearance.text, nodeEditorAppearance().nodeText));
    QString text = QFontMetricsF(font).elidedText(m_title, Qt::ElideRight, m_width - 40);
    painter->drawText(QRectF(28, 0, m_width - 40, m_headerHeight), Qt::AlignVCenter | Qt::AlignLeft, text);
}

/* Возвращает individual, если он задан, иначе global. */
QColor NodeItem::resolvedColor(const QColor& individual, const QColor& global) const
{
    return individual.isValid() ? individual : global;
}

/*!
    Заменяет индивидуальную палитру ноды на \a appearance и обновляет отображение.
*/
void NodeItem::setAppearance(const NodeItemAppearance& appearance)
{
    m_appearance = appearance;
    applyAppearance();
}

/*!
    Возвращает индивидуальные переопределения цветов ноды.
*/
NodeItemAppearance NodeItem::appearance() const { return m_appearance; }

/*!
    Задаёт индивидуальный цвет тела: \a color.
*/
void NodeItem::setBodyColor(const QColor& color) { m_appearance.body = color; update(); }
/*!
    Задаёт индивидуальный цвет заголовка: \a color.
*/
void NodeItem::setHeaderColor(const QColor& color) { m_appearance.header = color; update(); }
/*!
    Задаёт индивидуальный цвет текста: \a color.
*/
void NodeItem::setTextColor(const QColor& color) { m_appearance.text = color; update(); }
/*!
    Задаёт индивидуальный цвет рамки: \a color.
*/
void NodeItem::setBorderColor(const QColor& color) { m_appearance.border = color; update(); }
/*!
    Задаёт индивидуальный цвет выделения: \a color.
*/
void NodeItem::setSelectionColor(const QColor& color) { m_appearance.selection = color; update(); }
/*!
    Задаёт индивидуальный цвет акцентной точки: \a color.
*/
void NodeItem::setAccentColor(const QColor& color) { m_appearance.accent = color; update(); }

/*!
    Сбрасывает индивидуальные цвета: нода снова наследует глобальную тему.
*/
void NodeItem::resetAppearance()
{
    m_appearance = NodeItemAppearance{};
    applyAppearance();
}

/*!
    Применяет текущие цвета к встроенному QWidget и перерисовывает ноду.
*/
void NodeItem::applyAppearance()
{
    if (m_proxyWidget && m_proxyWidget->widget()) {
        QPalette palette = m_proxyWidget->widget()->palette();
        const auto& global = nodeEditorAppearance();
        palette.setColor(QPalette::Base, resolvedColor(m_appearance.widgetBase, global.widgetBase));
        palette.setColor(QPalette::Window, resolvedColor(m_appearance.widgetWindow, global.widgetWindow));
        palette.setColor(QPalette::WindowText, resolvedColor(m_appearance.widgetWindowText, global.widgetWindowText));
        palette.setColor(QPalette::Text, resolvedColor(m_appearance.widgetText, global.widgetText));
        palette.setColor(QPalette::ButtonText, resolvedColor(m_appearance.widgetButtonText, global.widgetButtonText));
        palette.setColor(QPalette::Button, resolvedColor(m_appearance.widgetButton, global.widgetButton));
        m_proxyWidget->setPalette(palette);
        m_proxyWidget->widget()->setPalette(palette);
    }
    update();
}

/*!
    Добавляет входной пин \a name с автоматическим размещением.
*/
void NodeItem::addInputPin(const QString& name) {
    auto* pin = new PinItem(false, name, this);
    m_inputs.append(pin);
    updateLayout();
}

/*!
    Добавляет выходной пин \a name с автоматическим размещением.
*/
void NodeItem::addOutputPin(const QString& name) {
    auto* pin = new PinItem(true, name, this);
    m_outputs.append(pin);
    updateLayout();
}


/* Перегрузки для расстановки пинов.
   Пину добавляем возможнсоть сообщить, что мы его ставим вручную.
*/
/*!
    Добавляет входной пин \a name в позиции \a pos (координаты ноды) и возвращает его.
    После этого автоматическая расстановка пинов ноды отключается.
*/
PinItem* NodeItem::addInputPin(const QString& name, const QPointF& pos) {
    auto* pin = new PinItem(false, name, this);
    m_customPinLayout = true;
    pin->setHasCustomPos(true);
    pin->setPos(pos);
    m_inputs.append(pin);
    updateLayout();
    return pin;
}

/*!
    Добавляет выходной пин \a name в позиции \a pos (координаты ноды) и возвращает его.
    После этого автоматическая расстановка пинов ноды отключается.
*/
PinItem* NodeItem::addOutputPin(const QString& name, const QPointF& pos) {
    auto* pin = new PinItem(true, name, this);
    m_customPinLayout = true;
    pin->setHasCustomPos(true);
    pin->setPos(pos);
    m_outputs.append(pin);
    updateLayout();
    return pin;
}

/*!
    Удаляет все соединения пинов этой ноды.
*/
void NodeItem::removeConnections()
{
    qDebug()<< "~Node";
    NodeScene* scene = qobject_cast<NodeScene*>(this->scene());
    qDebug() << "scene" << scene ;
    auto updateNodeConnections = [scene](const QVector<PinItem*>& pins) {
        qDebug() << "scene" << scene ;
        for (PinItem* pin : pins) {
            QVector<ConnectionItem*> conn = pin->connections();
            qDebug()<< conn.size();
            for(ConnectionItem* c : conn){
                scene->removeItem(c);
                pin->removeConnection(c);
                delete c;
            }
        }
    };
    updateNodeConnections(m_inputs);
    updateNodeConnections(m_outputs);
}

/*!
    Возвращает входной пин с номером \a index или \c nullptr.
*/
PinItem *NodeItem::inputPin(int index) const
{
    return m_inputs.value(index, nullptr);
}

/*!
    Возвращает выходной пин с номером \a index или \c nullptr.
*/
PinItem *NodeItem::outputPin(int index) const
{
    return m_outputs.value(index, nullptr);
}

/*!
    \reimp

    Если встроенный виджет \a obj получает фокус (\a event), снимает выделение с элементов сцены.
*/
bool NodeItem::eventFilter(QObject *obj, QEvent *event)
{
    if(obj == m_proxyWidget->widget() && event->type() == QEvent::FocusIn){
        qDebug() << "proxy";
        NodeScene* scene = qobject_cast<NodeScene*>(this->scene());
        scene->deSelectedNodes();
        return true;
    }
    return false;
}

/* Пересчитывает размеры ноды и расставляет виджет и пины. */
void NodeItem::updateLayout() {
    // Проксивиджет
    if (m_proxyWidget && m_proxyWidget->widget()) {
        QSize widgetSize = m_proxyWidget->widget()->sizeHint();
        m_width = std::max(qreal(200), qreal(widgetSize.width() + 80));

        // Высота зависит от количества пинов и размера виджета
        qreal pinsHeight = std::max(m_inputs.size(), m_outputs.size()) * 20;
        m_height = m_headerHeight + std::max(qreal(widgetSize.height() + 20), pinsHeight + 20);

        m_proxyWidget->setGeometry(QRectF(40, m_headerHeight + 10, m_width - 80, widgetSize.height()));
    }

    if(!m_customPinLayout){
        qDebug() << m_customPinLayout;
    // Пины ввода
        for (int i = 0; i < m_inputs.size(); ++i) {
            m_inputs[i]->setPos(0, m_headerHeight + 20 + i * 20);
        }

        // Пины вывода
        for (int i = 0; i < m_outputs.size(); ++i) {
            m_outputs[i]->setPos(m_width, m_headerHeight + 20 + i * 20);
        }
    }
    prepareGeometryChange();
}

/* Зеркально меняет стороны пинов. */
void NodeItem::flipLayout()
{
    if(!m_customPinLayout){
        if(!m_fliped){
            // Пины ввода наоборот
            for (int i = 0; i < m_inputs.size(); ++i) {
                m_inputs[i]->setPos(m_width, m_headerHeight + 20 + i * 20);
            }
            // Пины вывода наоборот
            for (int i = 0; i < m_outputs.size(); ++i) {
                m_outputs[i]->setPos(0, m_headerHeight + 20 + i * 20);
            }
            m_fliped = true;
        }else{
            // Пины ввода оригинал
            for (int i = 0; i < m_inputs.size(); ++i) {
                m_inputs[i]->setPos(0, m_headerHeight + 20 + i * 20);
            }
            // Пины вывода оригинал
            for (int i = 0; i < m_outputs.size(); ++i) {
                m_outputs[i]->setPos(m_width, m_headerHeight + 20 + i * 20);
            }
            m_fliped = false;
        }

    }else{
        for (int i = 0; i < m_inputs.size(); ++i) {
            qreal centerX = m_width / 2.0;
            QPointF pos = m_inputs[i]->pos();
            pos.setX(2.0 * centerX - pos.x());
            m_inputs[i]->setPos(pos);
        }

        for (int i = 0; i < m_outputs.size(); ++i) {
            qreal centerX = m_width / 2.0;
            QPointF pos = m_outputs[i]->pos();
            pos.setX(2.0 * centerX - pos.x());
            m_outputs[i]->setPos(pos);
        }
    }
    prepareGeometryChange();

}

/*!
    Возвращает \c true, если нода развёрнута.
*/
bool NodeItem::fliped() const
{
    return m_fliped;
}

/*!
    Задаёт функцию \a newConnectCallback, вызываемую при создании соединения
    от выхода этой ноды.
*/
void NodeItem::setConnectCallback(const std::function<void ()> &newConnectCallback)
{
    m_connectCallback = newConnectCallback;
}

/*!
    Вызывает функцию, заданную setConnectCallback(), если она есть.
*/
void NodeItem::sendConnectCallback()
{
    if(m_connectCallback != nullptr){
        m_connectCallback();
    }
}

/*!
    Задаёт картинку \a pixmap. Нода принимает размер картинки и рисуется только ею.
*/
void NodeItem::setPixmap(const QPixmap& pixmap)
{
    m_pixmap = pixmap;
    m_contour = QPixmap(); // контур старой картинки больше не годится
    if (!m_pixmap.isNull()) {
        m_width = m_pixmap.width();
        m_height = m_pixmap.height();
        prepareGeometryChange();
    }
    update();
}


/*!
    Задаёт способ обводки \a outline для выделенной ноды с картинкой.
    На ноды без картинки не влияет.
*/
void NodeItem::setSelectionOutline(SelectionOutline outline)
{
    m_selectionOutline = outline;
    update();
}

/*!
    Возвращает способ обводки выделенной ноды с картинкой.
*/
NodeItem::SelectionOutline NodeItem::selectionOutline() const
{
    return m_selectionOutline;
}

/* Строит обводку по альфа-каналу картинки: силуэт раздвигается по кругу на
   kContourWidth, затем из него вырезается сам силуэт. Результат кэшируется
   до смены картинки или цвета.
*/
QPixmap NodeItem::contourPixmap(const QColor& color)
{
    if (!m_contour.isNull() && m_contourColor == color)
        return m_contour;

    const qreal ratio = m_pixmap.devicePixelRatio();

    // Силуэт: пиксели хотя бы наполовину непрозрачные (слабые тени и свечение не в счёт)
    QImage silhouette = m_pixmap.toImage().convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < silhouette.height(); ++y) {
        QRgb* line = reinterpret_cast<QRgb*>(silhouette.scanLine(y));
        for (int x = 0; x < silhouette.width(); ++x)
            line[x] = qAlpha(line[x]) >= 128 ? color.rgba() : qRgba(0, 0, 0, 0);
    }
    silhouette.setDevicePixelRatio(ratio);

    const int pad = qCeil(kContourWidth * ratio);
    QImage result(silhouette.size() + QSize(2 * pad, 2 * pad), QImage::Format_ARGB32_Premultiplied);
    result.setDevicePixelRatio(ratio);
    result.fill(Qt::transparent);

    QPainter p(&result);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    const QPointF origin(kContourWidth, kContourWidth);
    constexpr int steps = 32;
    for (int i = 0; i < steps; ++i) {
        const qreal angle = 2.0 * M_PI * i / steps;
        p.drawImage(origin + QPointF(qCos(angle), qSin(angle)) * kContourWidth, silhouette);
    }
    p.setCompositionMode(QPainter::CompositionMode_DestinationOut);
    p.drawImage(origin, silhouette);
    p.end();

    m_contour = QPixmap::fromImage(result);
    m_contourColor = color;
    return m_contour;
}

/*!
    Задаёт функцию \a builder, добавляющую пункты в контекстное меню ноды.
*/
void NodeItem::setContextMenuBuilder(ContextMenuBuilder builder) {
    m_contextMenuBuilder = builder;
}

/*!
    \reimp

    По событию \a event показывает пользовательские пункты, а также удаление и разворот ноды.
*/
void NodeItem::contextMenuEvent(QGraphicsSceneContextMenuEvent* event) {
    QMenu menu;

    // Если программист задал свои пункты меню для этой ноды — вызываем его функцию
    if (m_contextMenuBuilder) {
        m_contextMenuBuilder(menu);
    }

    // Можно также добавить стандартный пункт удаления ноды в конец меню
    if (!menu.isEmpty()) {
        menu.addSeparator();
    }
    QAction* deleteAction = menu.addAction("Удалить элемент");
    QAction* flipAction = menu.addAction("Развернуть элемент");

    event->accept(); // Запрещаем сцене открывать общее меню создания нод

    QAction* chosen = menu.exec(event->screenPos());
    if (chosen == deleteAction) {
        if (auto* nodeScene = qobject_cast<NodeScene*>(scene())) {
            this->removeConnections();
            nodeScene->removeItem(this);
            // Отложенное удаление, чтобы не упасть внутри обработчика события
            QTimer::singleShot(0, [this]() { delete this; });
        }
    }
    else if(chosen == flipAction){
        this->flipLayout();
        auto updateNodeConnections = [](const QVector<PinItem*>& pins) {
            for (PinItem* pin : pins) {
                for (ConnectionItem* conn : pin->connections()) {
                    conn->updatePath();
                }
            }
        };

        // Обновляем связи для всех входных и выходных пинов этой ноды
        updateNodeConnections(m_inputs);
        updateNodeConnections(m_outputs);



    }
}
