import QtQuick
import QtQuick.Controls.Basic

// A square button with only an icon. `hint` names it for tooltips and screen readers.
AbstractButton {
    id: button

    property string iconName
    property string hint
    property bool active: false
    property color colour: active ? Theme.accentText : Theme.secondary
    property int iconSize: Theme.icon

    implicitWidth: Theme.controlHeight
    implicitHeight: Theme.controlHeight
    hoverEnabled: true
    opacity: enabled ? 1 : 0.35
    Accessible.name: hint

    contentItem: Item { Icon { anchors.centerIn: parent; name: button.iconName; size: button.iconSize; colour: button.hovered && !button.active ? Theme.text : button.colour } }
    background: Rectangle {
        radius: Theme.radius
        color: button.active ? Theme.accentSoft : button.down ? Theme.pressed : button.hovered ? Theme.hover : "transparent"
        Behavior on color { ColorAnimation { duration: Theme.quick } }
        FocusRing { control: button }
    }
    scale: down ? 0.9 : 1
    Behavior on scale { NumberAnimation { duration: Theme.quick; easing.type: Easing.OutBack } }
    // Once clicked, the hint stays away until the pointer comes back.
    property bool used: false
    onPressed: used = true
    onHoveredChanged: if (!hovered) used = false
    Tip { text: button.hint; visible: button.hovered && button.hint && !button.used }
}
