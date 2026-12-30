#ifndef NODEITEM_H
#define NODEITEM_H

#include <QGraphicsItem>
#include <QGraphicsProxyWidget>
#include <QWidget>
#include <QVector>
#include <QColor>
#include <QEvent>
#include <QObject>
#include <QPixmap>
#include <functional>
#include "pinitem.h"

struct NodeItemAppearance
{
    QColor body;
    QColor header;
    QColor text;
    QColor border;
    QColor selection;
    QColor accent;

    QColor widgetBase;
    QColor widgetWindow;
    QColor widgetText;
    QColor widgetWindowText;
    QColor widgetButton;
    QColor widgetButtonText;
};

class NodeItem : public QObject, public QGraphicsItem {
public:
    enum class SelectionOutline { Rectangle, Contour };

    NodeItem(const QString& title, QWidget* embeddedWidget = nullptr, QGraphicsItem* parent = nullptr);

    NodeItem(const QString& title, QWidget* embeddedWidget,
             const NodeItemAppearance& appearance, QGraphicsItem* parent = nullptr);

    ~NodeItem();
    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

    void addInputPin(const QString& name);
    void addOutputPin(const QString& name);
    PinItem* addOutputPin(const QString& name, const QPointF& pos);
    PinItem* addInputPin(const QString& name, const QPointF& pos);

    void removeConnections();
    PinItem* inputPin(int index) const;
    PinItem* outputPin(int index) const;
    bool eventFilter(QObject* obj, QEvent* event) override;
    void setConnectCallback(const std::function<void ()> &newConnectCallback);
    void sendConnectCallback();
    void setPixmap(const QPixmap& pixmap);
    void setSelectionOutline(SelectionOutline outline);
    SelectionOutline selectionOutline() const;

    using ContextMenuBuilder = std::function<void(QMenu& menu)>;
    void setContextMenuBuilder(ContextMenuBuilder builder);

    bool fliped() const;

    void setAppearance(const NodeItemAppearance& appearance);
    NodeItemAppearance appearance() const;

    void setBodyColor(const QColor& color);
    void setHeaderColor(const QColor& color);
    void setTextColor(const QColor& color);
    void setBorderColor(const QColor& color);
    void setSelectionColor(const QColor& color);
    void setAccentColor(const QColor& color);

    void resetAppearance();
    void applyAppearance();

protected:
    QVariant itemChange(GraphicsItemChange change, const QVariant& value) override;
    void contextMenuEvent(QGraphicsSceneContextMenuEvent* event) override;

private:
    void updateLayout();
    void flipLayout();
    QPixmap contourPixmap(const QColor& color);
    QColor resolvedColor(const QColor& individual, const QColor& global) const;

    QString m_title;
    QGraphicsProxyWidget* m_proxyWidget = nullptr;
    QVector<PinItem*> m_inputs;
    QVector<PinItem*> m_outputs;

    qreal m_width = 300;
    qreal m_height = 120;
    qreal m_headerHeight = 30;
    std::function<void()> m_connectCallback = nullptr;
    QPixmap m_pixmap;
    QPixmap m_contour;
    QColor m_contourColor;
    SelectionOutline m_selectionOutline = SelectionOutline::Contour;
    bool m_fliped = false;
    bool m_customPinLayout = false;
    ContextMenuBuilder m_contextMenuBuilder = nullptr;
    NodeItemAppearance m_appearance;
};

#endif
