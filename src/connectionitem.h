#pragma once
#include <QGraphicsPathItem>

class PinItem;

class ConnectionItem : public QGraphicsPathItem {
public:
    ConnectionItem(PinItem* startPin, QGraphicsItem* parent = nullptr);
    ~ConnectionItem();

    void setEndPin(PinItem* endPin);
    void setEndPos(const QPointF& pos);
    void updatePath();

    PinItem* startPin() const;
    PinItem* endPin() const;
    void contextMenuEvent(QGraphicsSceneContextMenuEvent* event) override;

    QPainterPath shape() const override;
     QVariant itemChange(GraphicsItemChange change, const QVariant& value) override;
     void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

private:
    PinItem* m_startPin = nullptr;
    PinItem* m_endPin = nullptr;
    QPointF m_endPos;
};