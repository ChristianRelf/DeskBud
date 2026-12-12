import QtQuick
import QtQuick.Layouts

// A named setting with an explanation. Its control sits on the right, or below when there is little room.
GridLayout {
    id: root

    property string title
    property string note
    property bool changed: false    // Differs from its default.
    property bool resettable: false // Offers a button that goes back to the default.
    default property alias control: slot.data

    signal reset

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
    RowLayout {
        Layout.fillWidth: false
        Layout.alignment: Qt.AlignVCenter | (root.columns === 1 ? Qt.AlignLeft : Qt.AlignRight)
        spacing: 4
        // Keeps its place while there is nothing to undo, so the control does not move.
        IconButton {
            visible: root.resettable
            implicitWidth: 26
            implicitHeight: 26
            iconSize: 16
            iconName: "undo"
            hint: qsTr("Back to default")
            opacity: root.changed && root.enabled ? 1 : 0
            enabled: root.changed && root.enabled
            onClicked: root.reset()
        }
        RowLayout { id: slot; spacing: 8 }
    }
}
