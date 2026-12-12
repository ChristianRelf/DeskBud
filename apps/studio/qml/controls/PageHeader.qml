import QtQuick
import QtQuick.Layouts

RowLayout {
    id: root

    property string title
    property string note
    default property alias actions: slot.data

    Layout.fillWidth: true
    spacing: 16
    ColumnLayout {
        Layout.fillWidth: true
        spacing: 4
        Label { text: root.title; font.pixelSize: Theme.title; font.weight: Font.DemiBold; font.letterSpacing: -0.4; Layout.fillWidth: true }
        Label { text: root.note; visible: root.note; color: Theme.secondary; Layout.fillWidth: true }
    }
    RowLayout { id: slot; spacing: 8; Layout.alignment: Qt.AlignTop }
}
