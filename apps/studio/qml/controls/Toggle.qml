import QtQuick
import QtQuick.Controls.Basic

Switch {
    id: control

    padding: 0
    implicitWidth: 38
    implicitHeight: 22
    opacity: enabled ? 1 : 0.4

    indicator: Rectangle {
        width: 38
        height: 22
        radius: 11
        color: control.checked ? Theme.accent : Theme.dark ? "#3a3c44" : "#c9cbd4"
        Behavior on color { ColorAnimation { duration: Theme.quick } }
        Rectangle {
            width: 16
            height: 16
            radius: 8
            y: 3
            x: control.checked ? 19 : 3
            color: control.checked ? Theme.onAccent : "#ffffff"
            Behavior on x { NumberAnimation { duration: Theme.quick; easing.type: Easing.OutCubic } }
        }
        FocusRing { control: control; radius: 14 }
    }
    contentItem: Item { }
}
