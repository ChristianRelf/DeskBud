import QtQuick
import QtQuick.Controls.Basic

MenuItem {
    id: item

    property string iconName
    property bool danger: false

    implicitHeight: visible ? 36 : 0
    padding: 0
    opacity: enabled ? 1 : 0.4
    contentItem: Item {
        Icon { id: icon; x: 9; anchors.verticalCenter: parent.verticalCenter; name: item.iconName; size: 20; visible: item.iconName; colour: item.danger ? Theme.error : Theme.secondary }
        TextLabel { x: item.iconName ? 39 : 11; anchors.verticalCenter: parent.verticalCenter; width: parent.width - x - 10; text: item.text; color: item.danger ? Theme.error : Theme.text }
    }
    background: Rectangle { radius: 8; color: item.highlighted ? Theme.hover : "transparent" }
}
