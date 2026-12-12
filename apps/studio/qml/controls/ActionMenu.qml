import QtQuick
import QtQuick.Controls.Basic

Menu {
    padding: 5
    background: Rectangle { implicitWidth: 210; radius: 14; color: Theme.elevated; border.color: Theme.border }
    enter: Transition {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.quick }
        NumberAnimation { property: "scale"; from: 0.94; to: 1; duration: Theme.quick; easing.type: Easing.OutCubic }
    }
    exit: Transition { NumberAnimation { property: "opacity"; to: 0; duration: Theme.quick / 2 } }
}
