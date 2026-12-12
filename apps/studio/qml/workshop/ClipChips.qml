import QtQuick
import QtQuick.Controls.Basic

// The animations of a set by name; clicking one shows it in the preview.
Flow {
    id: root

    required property ClipPreview preview

    spacing: 5
    Repeater {
        model: root.preview.clips
        AbstractButton {
            id: chip
            required property var modelData
            required property int index
            readonly property bool current: root.preview.performing && root.preview.index === index
            leftPadding: 9
            rightPadding: 9
            implicitHeight: 24
            hoverEnabled: true
            text: modelData.label
            onClicked: root.preview.show(index)
            contentItem: TextLabel { text: chip.text; font.pixelSize: Theme.small; color: chip.current ? Theme.accentText : Theme.secondary }
            background: Rectangle {
                radius: 12
                color: chip.current ? Theme.accentSoft : chip.hovered ? Theme.hover : Theme.field
                border.color: chip.current ? Qt.alpha(Theme.accent, 0.5) : Theme.border
                Behavior on color { ColorAnimation { duration: Theme.quick } }
                FocusRing { control: chip; radius: 15 }
            }
        }
    }
}
