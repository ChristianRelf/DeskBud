import QtQuick
import QtQuick.Controls.Basic

// One destination in the sidebar. Nested ones are smaller and indented.
AbstractButton {
    id: item

    property string iconName
    property bool current: false
    property bool nested: false
    property bool compact: false
    property string badge
    property alias picture: picture.data // Shown in place of the icon.

    implicitHeight: nested ? 34 : 42
    hoverEnabled: true
    Accessible.role: Accessible.PageTab
    Accessible.name: text
    background: Rectangle {
        radius: Theme.radius
        color: item.current ? (item.nested ? Theme.hover : Theme.accentSoft) : item.hovered ? Theme.hover : "transparent"
        Behavior on color { ColorAnimation { duration: Theme.quick } }
        FocusRing { control: item; anchors.margins: 0; radius: Theme.radius }
    }
    contentItem: Item {
        Item {
            id: picture
            width: item.nested ? 22 : 26
            height: width
            x: item.compact ? (parent.width - width) / 2 : item.nested ? 25 : 9
            anchors.verticalCenter: parent.verticalCenter
            scale: item.down ? 0.88 : item.hovered ? 1.08 : 1
            Behavior on scale { NumberAnimation { duration: Theme.quick; easing.type: Easing.OutBack } }
            Behavior on x { NumberAnimation { duration: Theme.soft; easing.type: Easing.OutCubic } }
            Icon { anchors.fill: parent; size: parent.width; name: item.iconName; visible: item.iconName; colour: item.current ? Theme.accentText : Theme.secondary }
        }
        TextLabel {
            x: item.nested ? 56 : 48
            anchors.verticalCenter: parent.verticalCenter
            width: Math.max(0, parent.width - x - (item.badge ? 40 : 8))
            opacity: item.compact ? 0 : 1
            visible: opacity > 0
            text: item.text
            color: item.current || item.hovered ? Theme.text : Theme.secondary
            font.pixelSize: item.nested ? Theme.body : 14
            font.weight: item.current ? Font.Medium : Font.Normal
            Behavior on opacity { NumberAnimation { duration: Theme.quick } }
        }
        Rectangle {
            visible: item.badge
            anchors { right: parent.right; rightMargin: item.compact ? 6 : 10; verticalCenter: parent.verticalCenter; verticalCenterOffset: item.compact ? -10 : 0 }
            width: Math.max(height, count.implicitWidth + 10)
            height: item.compact ? 15 : 20
            radius: height / 2
            color: item.compact ? Theme.accent : Theme.dark ? "#33353c" : "#d8dae2"
            TextLabel { id: count; anchors.centerIn: parent; text: item.badge; font.pixelSize: item.compact ? 9 : Theme.caption; color: item.compact ? Theme.onAccent : Theme.secondary }
        }
    }
    Tip { text: item.text; visible: item.compact && item.hovered; delay: 250; x: item.width + 8; y: (item.height - height) / 2 }
}
