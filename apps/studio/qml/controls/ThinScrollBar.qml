import QtQuick
import QtQuick.Controls.Basic

ScrollBar {
    id: bar
    padding: 3
    policy: ScrollBar.AsNeeded
    contentItem: Rectangle {
        implicitWidth: 5
        implicitHeight: 5
        radius: 2.5
        visible: bar.size < 1
        color: bar.pressed || bar.hovered ? Qt.alpha(Theme.secondary, 0.7) : Qt.alpha(Theme.secondary, 0.35)
    }
    background: null
}
