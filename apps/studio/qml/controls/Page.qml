import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// A scrolling page with the standard margins.
Flickable {
    id: root

    property int maximumWidth: 980
    default property alias content: column.data

    contentWidth: width
    contentHeight: column.implicitHeight + 64
    boundsBehavior: Flickable.StopAtBounds
    clip: true
    ScrollBar.vertical: ThinScrollBar { }

    ColumnLayout {
        id: column
        x: Math.max(32, (root.width - width) / 2)
        y: 30
        width: Math.min(root.width - 64, root.maximumWidth)
        spacing: 16
    }
}
