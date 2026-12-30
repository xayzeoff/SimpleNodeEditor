#ifndef DEFINES_H
#define DEFINES_H

#include <QColor>

struct NodeEditorAppearance
{
    QColor sceneBackground = QColor(27, 30, 40);
    QColor nodeBody = QColor(36, 40, 52);
    QColor nodeHeader = QColor(44, 49, 63);
    QColor nodeText = QColor(232, 236, 244);
    QColor nodeBorder = QColor(255, 255, 255, 22);
    QColor selection = QColor(99, 140, 255);
    QColor sourcePin = QColor(129, 140, 248);
    QColor inputPin = QColor(52, 211, 153);
    QColor pinBody = QColor(36, 40, 52);
    QColor pinText = QColor(165, 173, 192);
    QColor connection = QColor(129, 140, 248);
    QColor selectedConnection = QColor(190, 200, 255);
    QColor widgetBase = QColor(232, 236, 244);
    QColor widgetWindow = QColor(36, 40, 52);
    QColor widgetText = QColor(30, 30, 30);
    QColor widgetWindowText = QColor(232, 236, 244);
    QColor widgetButton = QColor(54, 59, 73);
    QColor widgetButtonText = QColor(232, 236, 244);
};

inline NodeEditorAppearance &nodeEditorAppearance()
{
    static NodeEditorAppearance appearance;
    return appearance;
}

#endif
