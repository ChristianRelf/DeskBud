import QtQuick
import QtQuick.Layouts

// Content that unfolds smoothly when `open` changes.
Item {
    id: root

    property bool open: false
    default property alias content: column.data
    property alias spacing: column.spacing

    Layout.fillWidth: true
    implicitHeight: open ? column.implicitHeight : 0
    visible: height > 0
    opacity: open ? 1 : 0
    clip: true
    Behavior on implicitHeight { NumberAnimation { duration: Theme.soft; easing.type: Easing.OutCubic } }
    Behavior on opacity { NumberAnimation { duration: Theme.soft } }

    ColumnLayout { id: column; width: parent.width; spacing: 2 }
}
