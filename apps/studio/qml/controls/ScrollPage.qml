import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// A scrolling page whose margins shrink with the window.
Flickable {
    id: root

    property int maximumWidth: 1040
    readonly property int margin: width < 720 ? 20 : 36
    default property alias content: column.data
    property alias spacing: column.spacing

    contentWidth: width
    contentHeight: column.implicitHeight + margin * 2
    boundsBehavior: Flickable.StopAtBounds
    clip: true
    ScrollBar.vertical: ThinScrollBar { }

    ColumnLayout {
        id: column
        x: Math.max(root.margin, (root.width - width) / 2)
        y: root.margin
        width: Math.min(root.width - root.margin * 2, root.maximumWidth)
        spacing: 16
    }
}
