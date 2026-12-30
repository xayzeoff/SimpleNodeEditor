#ifndef PINITEM_H
#define PINITEM_H

#include <QGraphicsItem>
#include <QVector>
#include <functional>

class ConnectionItem;

class PinItem : public QGraphicsItem {
public:
    PinItem(bool isOutput, const QString& name, QGraphicsItem* parent = nullptr);

    QRectF boundingRect() const override;
    QPainterPath shape() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) override;

    bool isOutput() const;
    void addConnection(ConnectionItem* conn);
    void removeConnection(ConnectionItem* conn);
    QVector<ConnectionItem*> connections();

    void setCallback(std::function<void(int)> callback);

    void sendValue(int value);

    QString name() const;

    void setHasCustomPos(bool custom);
    bool hasCustomPos() const;
    void setShowLabel(bool show);
    bool showLabel() const;

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent* event) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent* event) override;
    void hoverEnterEvent(QGraphicsSceneHoverEvent* event) override;
    void hoverLeaveEvent(QGraphicsSceneHoverEvent* event) override;

private:
    bool m_isOutput;
    bool m_hovered = false;
    QString m_name;
    QVector<ConnectionItem*> m_connections;

    ConnectionItem* m_tempConnection = nullptr;

    std::function<void(int)> m_callback;

    bool m_hasCustomPos = false;
    bool m_showLabel = true;

};
#endif
