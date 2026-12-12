import QtQuick
import QtQuick.Layouts

// A titled group of controls.
Rectangle {
    id: root

    property string title
    property string note
    default property alias content: column.data
    property alias spacing: column.spacing

    Layout.fillWidth: true
    implicitHeight: column.implicitHeight + 36
    radius: Theme.radiusLarge
    color: Theme.panel
    border.color: Theme.border

    ColumnLayout {
        id: column
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 18 }
        spacing: 14
        ColumnLayout {
            visible: root.title
            spacing: 3
            Layout.fillWidth: true
            TextLabel { text: root.title; font.pixelSize: Theme.heading; font.weight: Font.DemiBold; Layout.fillWidth: true }
            TextLabel { visible: root.note; text: root.note; color: Theme.secondary; font.pixelSize: Theme.small; wrapMode: Text.WordWrap; Layout.fillWidth: true }
        }
    }
}
