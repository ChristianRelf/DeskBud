import QtQuick
import QtQuick.Controls.Basic

AbstractButton {
    id: item

    property string iconName
    property bool current: false
    property string badge

    implicitHeight: 34
    hoverEnabled: true
    Accessible.role: Accessible.PageTab
    Accessible.name: text
    background: Rectangle {
        radius: Theme.radius
        color: item.current ? Theme.dark ? "#26282e" : "#dfe0e6" : item.hovered ? Theme.hover : "transparent"
        FocusRing { control: item; anchors.margins: 0; radius: Theme.radius }
    }
    contentItem: Item {
        Icon { x: 10; anchors.verticalCenter: parent.verticalCenter; name: item.iconName; colour: item.current ? Theme.accentText : Theme.secondary }
        Label { x: 38; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 74; text: item.text; color: item.current ? Theme.text : Theme.secondary; font.weight: item.current ? Font.Medium : Font.Normal }
        Rectangle {
            visible: item.badge
            anchors { right: parent.right; rightMargin: 9; verticalCenter: parent.verticalCenter }
            width: Math.max(20, count.implicitWidth + 12)
            height: 18
            radius: 9
            color: Theme.dark ? "#33353c" : "#d2d4dc"
            Label { id: count; anchors.centerIn: parent; text: item.badge; font.pixelSize: Theme.caption; color: Theme.secondary }
        }
    }
}
