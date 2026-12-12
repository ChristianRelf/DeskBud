import QtQuick
import QtQuick.Controls.Basic

// A small picture of a Bud with its name, for choosing between several.
AbstractButton {
    id: tile

    property var character
    property bool current: false
    property string note

    implicitWidth: 112
    implicitHeight: note ? 138 : 122
    hoverEnabled: true
    Accessible.name: text
    background: Rectangle {
        radius: Theme.radiusLarge
        color: tile.current ? Theme.accentSoft : tile.hovered ? Theme.elevated : Theme.panel
        border.width: tile.current ? 1.5 : 1
        border.color: tile.current ? Qt.alpha(Theme.accent, 0.7) : Theme.border
        Behavior on color { ColorAnimation { duration: Theme.quick } }
        Behavior on border.color { ColorAnimation { duration: Theme.quick } }
        FocusRing { control: tile; radius: Theme.radiusLarge + 3 }
    }
    contentItem: Item {
        PartCanvas {
            y: 4
            width: parent.width
            height: 80
            character: tile.character
            fitArtwork: true
            maximumScale: 0.95
            scale: tile.down ? 0.94 : tile.hovered ? 1.06 : 1
            Behavior on scale { NumberAnimation { duration: Theme.soft; easing.type: Easing.OutBack } }
        }
        TextLabel { y: 88; width: parent.width; horizontalAlignment: Text.AlignHCenter; text: tile.text; font.weight: tile.current ? Font.Medium : Font.Normal }
        TextLabel { y: 106; width: parent.width; horizontalAlignment: Text.AlignHCenter; text: tile.note; color: Theme.secondary; font.pixelSize: Theme.caption }
    }
}
