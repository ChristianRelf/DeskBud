import QtQuick
import QtQuick.Controls.Basic

Menu {
    padding: 5
    background: Rectangle { implicitWidth: 190; radius: 10; color: Theme.elevated; border.color: Theme.border }
    enter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 90 } }
    exit: Transition { NumberAnimation { property: "opacity"; to: 0; duration: 70 } }
}
