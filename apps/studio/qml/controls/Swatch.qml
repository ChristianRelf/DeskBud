import QtQuick
import QtQuick.Controls.Basic

AbstractButton {
    id: swatch

    property color colour: "#ffffff"
    property bool current: false
    property string hint

    implicitWidth: 28
    implicitHeight: 28
    Accessible.name: hint || colour.toString()
    background: Rectangle {
        radius: 8
        color: "transparent"
        border.width: swatch.current ? 2 : 0
        border.color: Theme.accentText
        FocusRing { control: swatch }
    }
    contentItem: Item {
        Rectangle {
            anchors { fill: parent; margins: swatch.current ? 4 : swatch.hovered ? 1 : 2 }
            radius: 6
            color: swatch.colour
            border.color: Theme.dark ? Qt.rgba(1, 1, 1, 0.18) : Qt.rgba(0, 0, 0, 0.15)
            Behavior on anchors.margins { NumberAnimation { duration: 80 } }
        }
    }
    Tip { text: swatch.hint; visible: swatch.hovered && swatch.hint }
}
