#ifndef NODESCENE_H
#define NODESCENE_H

#include <QGraphicsScene>
#include <QGraphicsSceneContextMenuEvent>
#include <QMenu>
#include <functional>
#include <map>
#include <QString>
#include <QGraphicsSceneMouseEvent>
#include <QPainter>

class NodeScene : public QGraphicsScene {
    Q_OBJECT
public:
    using NodeCreator = std::function<void(QGraphicsScene* scene, const QPointF& pos)>;
    explicit NodeScene(QObject *parent = nullptr);
    void registerNodeType(const QString& menuName, NodeCreator creator, const QString& groupMenuName = "__noname__");
    void deSelectedNodes();

    enum class BackgroundPattern { None, Dots, Grid };
    Q_ENUM(BackgroundPattern)

    void setSceneSize(qreal width, qreal height);
    void setBackgroundPattern(BackgroundPattern pattern);
    BackgroundPattern backgroundPattern() const;
protected:
    void drawBackground(QPainter *painter, const QRectF &rect) override;
    void contextMenuEvent(QGraphicsSceneContextMenuEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;

private:
    void createButtonNode(const QPointF& pos);
    void createSliderNode(const QPointF& pos);
    void createOperatorNode(const QPointF& pos);
    void createSumNode(const QPointF& pos);
    void createSwitchNode(const QPointF& pos);
    std::map<QString, NodeCreator> m_nodeCreators;
    std::map<QString, std::map<QString, NodeCreator>> m_groupNodeCreators;
    bool useMenuGroup = true;
    BackgroundPattern m_backgroundPattern = BackgroundPattern::Dots;

};

#endif
