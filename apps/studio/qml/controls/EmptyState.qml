import QtQuick
import QtQuick.Layouts

ColumnLayout {
    id: root

    property string iconName
    property string title
    property string note
    default property alias actions: slot.data

    spacing: 8
    Rectangle {
        Layout.alignment: Qt.AlignHCenter
        width: 72
        height: 72
        radius: 22
        color: Theme.accentSoft
        Icon { anchors.centerIn: parent; name: root.iconName; size: 38; colour: Theme.accentText }
    }
    TextLabel { Layout.alignment: Qt.AlignHCenter; Layout.topMargin: 6; text: root.title; font.pixelSize: Theme.heading; font.weight: Font.DemiBold }
    TextLabel { Layout.alignment: Qt.AlignHCenter; Layout.maximumWidth: 380; text: root.note; color: Theme.secondary; wrapMode: Text.WordWrap; horizontalAlignment: Text.AlignHCenter; lineHeight: 1.25 }
    RowLayout { id: slot; Layout.alignment: Qt.AlignHCenter; Layout.topMargin: 8; spacing: 8 }
}
