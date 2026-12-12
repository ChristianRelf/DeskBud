import QtQuick
import QtQuick.Layouts

RowLayout {
    id: root

    property string label
    property real value: 0
    property color colour: Theme.accent

    spacing: 8
    TextLabel { text: root.label; color: Theme.secondary; font.pixelSize: Theme.small; Layout.preferredWidth: 58 }
    Rectangle {
        Layout.fillWidth: true
        height: 5
        radius: 2.5
        color: Theme.dark ? "#34363d" : "#dddee5"
        Rectangle {
            width: Math.max(5, parent.width * Math.min(1, root.value))
            height: 5
            radius: 2.5
            color: root.colour
            Behavior on width { NumberAnimation { duration: 250; easing.type: Easing.OutCubic } }
        }
    }
    Accessible.role: Accessible.ProgressBar
    Accessible.name: label + " " + Math.round(value * 100) + "%"
}
