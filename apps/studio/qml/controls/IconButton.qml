import QtQuick
import QtQuick.Controls.Basic

// A square button with only an icon. `hint` names it for tooltips and screen readers.
AbstractButton {
    id: button

    property string iconName
    property string hint
    property bool active: false
    property color colour: active ? Theme.accentText : Theme.secondary
    property int iconSize: 17

    implicitWidth: 30
    implicitHeight: 30
    hoverEnabled: true
    opacity: enabled ? 1 : 0.35
    Accessible.name: hint

    contentItem: Item { Icon { anchors.centerIn: parent; name: button.iconName; size: button.iconSize; colour: button.hovered && !button.active ? Theme.text : button.colour } }
    background: Rectangle {
        radius: 7
        color: button.active ? Theme.accentSoft : button.down ? Theme.pressed : button.hovered ? Theme.hover : "transparent"
        FocusRing { control: button }
    }
    Tip { text: button.hint; visible: button.hovered && button.hint && !button.down }
}
