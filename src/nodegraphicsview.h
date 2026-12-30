#ifndef NODEGRAPHICSVIEW_H
#define NODEGRAPHICSVIEW_H

#include <QGraphicsView>
#include "nodescene.h"
#include "defines.h"
#include <QWheelEvent>
#include <QKeyEvent>

class NodeGraphicsView : public QGraphicsView
{
    Q_OBJECT
public:
    NodeGraphicsView(QWidget *parent = nullptr);
    void wheelEvent(QWheelEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void registerNodeType(const QString& menuName, NodeScene::NodeCreator creator);
    void registerNodeType(const QString& groupMenuName, const QString& menuName, NodeScene::NodeCreator creator);

    void setSceneSize(qreal width, qreal height);
    void setBackgroundPattern(NodeScene::BackgroundPattern pattern);
    void setAppearance(const NodeEditorAppearance &appearance);
    NodeEditorAppearance appearance() const;
private:
    NodeScene* m_nodeScene;
};

#endif
