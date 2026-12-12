import QtQuick
import QtQuick.Layouts

// A named setting with an explanation. Its control sits on the right, or below when there is little room.
GridLayout {
    id: root

    property string title
    property string note
    default property alias control: slot.data

    Layout.fillWidth: true
    columns: width < slot.implicitWidth + 190 ? 1 : 2
    columnSpacing: 20
    rowSpacing: 8
    ColumnLayout {
        Layout.fillWidth: true
        spacing: 2
        opacity: root.enabled ? 1 : 0.5
        TextLabel { text: root.title; Layout.fillWidth: true }
        TextLabel { visible: root.note; text: root.note; color: Theme.secondary; font.pixelSize: Theme.small; wrapMode: Text.WordWrap; Layout.fillWidth: true }
    }
    RowLayout { id: slot; Layout.fillWidth: false; Layout.alignment: Qt.AlignVCenter | (root.columns === 1 ? Qt.AlignLeft : Qt.AlignRight); spacing: 8 }
}
