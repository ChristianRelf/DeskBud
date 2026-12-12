import QtQuick
import QtQuick.Layouts

// Title on the left and actions on the right, or below it when there is little room.
GridLayout {
    id: root

    property string title
    property string note
    default property alias actions: slot.data

    Layout.fillWidth: true
    columns: width < slot.implicitWidth + 300 ? 1 : 2
    columnSpacing: 16
    rowSpacing: 14
    ColumnLayout {
        Layout.fillWidth: true
        spacing: 4
        TextLabel { text: root.title; font.pixelSize: Theme.title; font.weight: Font.DemiBold; font.letterSpacing: -0.5; Layout.fillWidth: true }
        TextLabel { text: root.note; visible: root.note; color: Theme.secondary; Layout.fillWidth: true; wrapMode: Text.WordWrap }
    }
    RowLayout { id: slot; Layout.fillWidth: false; spacing: 8; Layout.alignment: Qt.AlignTop }
}
