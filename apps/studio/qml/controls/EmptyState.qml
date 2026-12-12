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
        width: 48
        height: 48
        radius: 14
        color: Theme.accentSoft
        Icon { anchors.centerIn: parent; name: root.iconName; size: 24; colour: Theme.accentText }
    }
    Label { Layout.alignment: Qt.AlignHCenter; Layout.topMargin: 6; text: root.title; font.pixelSize: Theme.heading; font.weight: Font.DemiBold }
    Label { Layout.alignment: Qt.AlignHCenter; Layout.maximumWidth: 380; text: root.note; color: Theme.secondary; wrapMode: Text.WordWrap; horizontalAlignment: Text.AlignHCenter; lineHeight: 1.25 }
    RowLayout { id: slot; Layout.alignment: Qt.AlignHCenter; Layout.topMargin: 8; spacing: 8 }
}
