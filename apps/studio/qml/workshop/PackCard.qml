import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import DeskBud.Backend

// A set of animations, performed while the pointer is on it.
Rectangle {
    id: card

    required property string packId
    required property string name
    required property string creator
    required property string description
    required property bool builtIn
    required property var clips
    required property var character

    signal removeRequested

    implicitHeight: content.implicitHeight + 16
    radius: Theme.radiusLarge
    color: Theme.panel
    border.color: over.hovered ? Qt.alpha(Theme.accent, 0.5) : Theme.border
    Behavior on border.color { ColorAnimation { duration: Theme.quick } }
    HoverHandler { id: over }

    ColumnLayout {
        id: content
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 1 }
        spacing: 10

        ClipPreview {
            id: preview
            Layout.fillWidth: true
            Layout.preferredHeight: 156
            border.width: 0
            radius: Theme.radiusLarge - 1
            bottomLeftRadius: 0
            bottomRightRadius: 0
            character: card.character
            clips: card.clips
            playing: over.hovered
        }
        ColumnLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 16
            Layout.rightMargin: 16
            spacing: 2
            TextLabel { text: card.name; font.weight: Font.DemiBold; font.pixelSize: 14; Layout.fillWidth: true }
            TextLabel { visible: text; text: card.description || card.creator; color: Theme.secondary; font.pixelSize: Theme.small; Layout.fillWidth: true }
        }
        ClipChips { preview: preview; Layout.fillWidth: true; Layout.leftMargin: 16; Layout.rightMargin: 16 }
        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 16
            Layout.rightMargin: 8
            ActionButton { text: qsTr("Add to a Bud"); iconName: "spawn"; onClicked: buds.popup(this, 0, height + 4); BudMenu { id: buds; onChosen: (characterId) => Nav.addPackRequested(card.packId, characterId) } }
            Item { Layout.fillWidth: true }
            IconButton {
                iconName: "more"
                hint: qsTr("More")
                onClicked: more.popup(this, width - more.width, height + 4)
                ActionMenu {
                    id: more
                    ActionItem { text: qsTr("Save as file…"); iconName: "share"; onTriggered: Nav.shareRequested("animations", card.packId, card.name) }
                    ActionItem { text: qsTr("Delete"); iconName: "trash"; danger: true; visible: !card.builtIn; onTriggered: card.removeRequested() }
                }
            }
        }
    }
}
