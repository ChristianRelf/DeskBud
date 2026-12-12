import QtQuick
import QtQuick.Layouts

// A named setting with an explanation, and its control on the right.
RowLayout {
    id: root

    property string title
    property string note
    default property alias control: slot.data

    Layout.fillWidth: true
    spacing: 20
    ColumnLayout {
        Layout.fillWidth: true
        spacing: 2
        opacity: root.enabled ? 1 : 0.5
        Label { text: root.title; Layout.fillWidth: true }
        Label { visible: root.note; text: root.note; color: Theme.secondary; font.pixelSize: Theme.small; wrapMode: Text.WordWrap; Layout.fillWidth: true }
    }
    RowLayout { id: slot; Layout.alignment: Qt.AlignVCenter | Qt.AlignRight; spacing: 8 }
}
