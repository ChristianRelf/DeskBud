import QtQuick
import QtQuick.Controls.Basic

// A few exclusive options side by side, from a model of { label, value } objects.
Rectangle {
    id: root

    property var options: []
    property var source

    signal chosen(var value)

    implicitWidth: row.implicitWidth + 6
    implicitHeight: Theme.controlHeight
    radius: Theme.radius
    color: Theme.field
    border.color: Theme.border

    Row {
        id: row
        anchors.centerIn: parent
        spacing: 2
        Repeater {
            model: root.options
            AbstractButton {
                id: segment
                required property var modelData
                readonly property bool current: modelData.value === root.source
                height: 30
                leftPadding: 12
                rightPadding: 12
                text: modelData.label
                onClicked: root.chosen(modelData.value)
                contentItem: TextLabel { text: segment.text; color: segment.current ? Theme.text : Theme.secondary; font.weight: segment.current ? Font.Medium : Font.Normal }
                background: Rectangle {
                    radius: 8
                    color: segment.current ? Theme.dark ? "#33353c" : "#ffffff" : segment.hovered ? Theme.hover : "transparent"
                    border.width: segment.current && !Theme.dark ? 1 : 0
                    border.color: Theme.border
                    FocusRing { control: segment }
                }
            }
        }
    }
}
