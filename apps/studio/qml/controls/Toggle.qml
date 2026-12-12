import QtQuick
import QtQuick.Controls.Basic

Switch {
    id: control

    padding: 0
    implicitWidth: 42
    implicitHeight: 24
    opacity: enabled ? 1 : 0.4

    indicator: Rectangle {
        width: 42
        height: 24
        radius: 12
        color: control.checked ? Theme.accent : Theme.dark ? "#3a3c44" : "#c9cbd4"
        Behavior on color { ColorAnimation { duration: Theme.quick } }
        Rectangle {
            width: control.down ? 22 : 18
            height: 18
            radius: 9
            y: 3
            x: control.checked ? 42 - width - 3 : 3
            color: control.checked ? Theme.onAccent : "#ffffff"
            Behavior on width { NumberAnimation { duration: Theme.quick } }
            Behavior on x { NumberAnimation { duration: Theme.quick; easing.type: Easing.OutCubic } }
        }
        FocusRing { control: control; radius: 14 }
    }
    contentItem: Item { }
}
