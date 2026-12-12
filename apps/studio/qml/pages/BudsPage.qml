import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import DeskBud.Backend

Item {
    id: root

    readonly property var catalog: Studio.catalog
    readonly property int margin: width < 720 ? 20 : 36

    function remove(id, name) {
        const active = Studio.runtime.buds.countOf(id)
        question.ask(qsTr("Delete %1?").arg(name),
                     active > 0 ? qsTr("It moves to the recycle bin and leaves your desktop.") : qsTr("It moves to the recycle bin."), [
            { text: qsTr("Cancel"), kind: ActionButton.Ghost },
            { text: qsTr("Delete"), kind: ActionButton.Danger, act: () => {
                if (!catalog.remove(id)) return
                if (Studio.editor.characterId === id) Studio.editor.closeCharacter()
                Studio.runtime.command("removeCharacter", { character: id })
            } }
        ])
    }

    CharacterFilter { id: filter; sourceModel: root.catalog; text: searchField.text; ownOnly: scope.source === "own" }

    ColumnLayout {
        anchors { fill: parent; margins: root.margin; bottomMargin: 0 }
        spacing: 18

        PageHeader {
            title: qsTr("My Buds")
            ActionButton { iconName: "dice"; text: qsTr("Surprise me"); onClicked: Nav.createRequested(true, "edit") }
            ActionButton { iconName: "spawn"; text: qsTr("New Bud"); kind: ActionButton.Primary; onClicked: Nav.createRequested(false, "edit") }
        }
        RowLayout {
            visible: root.catalog.count > 1
            spacing: 10
            InputField { id: searchField; Layout.fillWidth: true; Layout.maximumWidth: 320; placeholderText: qsTr("Find a Bud"); source: ""; onCommitted: (text) => source = text }
            Segments { id: scope; options: [{ label: qsTr("All"), value: "all" }, { label: qsTr("Made by you"), value: "own" }]; source: "all"; onChosen: (value) => source = value }
        }

        GridView {
            id: grid

            readonly property int columns: Math.max(1, Math.floor((width + 16) / 230))

            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.rightMargin: -16
            cellWidth: Math.floor(width / columns)
            cellHeight: 252
            topMargin: 4
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: filter
            ScrollBar.vertical: ThinScrollBar { }
            add: Transition {
                NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.soft }
                NumberAnimation { property: "scale"; from: 0.9; to: 1; duration: Theme.soft; easing.type: Easing.OutBack }
            }
            remove: Transition { NumberAnimation { properties: "opacity,scale"; to: 0; duration: Theme.quick } }
            displaced: Transition {
                NumberAnimation { properties: "x,y"; duration: Theme.soft; easing.type: Easing.OutCubic }
                NumberAnimation { properties: "opacity,scale"; to: 1; duration: Theme.quick }
            }

            delegate: Item {
                id: cell
                required property string characterId
                required property string name
                required property string creator
                required property var character
                required property bool builtIn
                required property string problem

                width: grid.cellWidth
                height: grid.cellHeight

                Rectangle {
                    anchors { fill: parent; rightMargin: 16; bottomMargin: 16 }
                    radius: Theme.radiusLarge
                    color: Theme.panel
                    border.color: over.hovered ? Qt.alpha(Theme.accent, 0.5) : Theme.border
                    transform: Translate { y: over.hovered && Theme.animate ? -3 : 0; Behavior on y { NumberAnimation { duration: Theme.quick; easing.type: Easing.OutCubic } } }
                    Behavior on border.color { ColorAnimation { duration: Theme.quick } }
                    HoverHandler { id: over }

                    Stage {
                        anchors { fill: parent; margins: 1; bottomMargin: 62 }
                        border.width: 0
                        radius: Theme.radiusLarge - 1
                        bottomLeftRadius: 0
                        bottomRightRadius: 0
                        BudPreview { anchors.fill: parent; character: cell.character; interactive: true; visible: cell.character.valid }
                        TextLabel { visible: cell.problem; anchors { fill: parent; margins: 14 } text: cell.problem; wrapMode: Text.WordWrap; font.pixelSize: Theme.small; color: Theme.secondary; horizontalAlignment: Text.AlignHCenter }
                    }
                    RowLayout {
                        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; leftMargin: 16; rightMargin: 8 }
                        height: 62
                        spacing: 0
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 1
                            TextLabel { text: cell.name; font.weight: Font.DemiBold; font.pixelSize: 14; Layout.fillWidth: true }
                            TextLabel { visible: text; text: cell.builtIn ? qsTr("Built in") : cell.creator; color: Theme.secondary; font.pixelSize: Theme.small; Layout.fillWidth: true }
                        }
                        IconButton { iconName: "spawn"; hint: qsTr("Put on desktop"); colour: Theme.accentText; enabled: Studio.runtime.connected && cell.character.valid; onClicked: Nav.spawnRequested(cell.characterId, cell.name) }
                        IconButton {
                            iconName: "more"
                            hint: qsTr("More")
                            onClicked: more.popup(this, 0, height + 4)
                            ActionMenu {
                                id: more
                                ActionItem { text: qsTr("Edit"); iconName: "edit"; enabled: cell.character.valid; onTriggered: Nav.open("edit:" + cell.characterId) }
                                ActionItem { text: qsTr("Animate"); iconName: "animation"; enabled: cell.character.valid; onTriggered: Nav.open("animate:" + cell.characterId) }
                                ActionItem { text: qsTr("Duplicate"); iconName: "duplicate"; onTriggered: root.catalog.duplicate(cell.characterId) }
                                ActionItem { text: qsTr("Save as file…"); iconName: "share"; enabled: cell.character.valid; onTriggered: Nav.shareRequested("bud", cell.characterId, cell.name) }
                                ActionItem { text: qsTr("Save picture…"); iconName: "picture"; enabled: cell.character.valid; onTriggered: pictures.save(cell.character, cell.name) }
                                ActionItem { text: qsTr("Delete"); iconName: "trash"; danger: true; visible: !cell.builtIn; onTriggered: root.remove(cell.characterId, cell.name) }
                            }
                        }
                    }
                }
            }
        }
    }
    EmptyState { anchors.centerIn: parent; visible: filter.count === 0; iconName: "search"; title: qsTr("No Buds found"); note: searchField.text ? qsTr("Try another name.") : qsTr("Create one and it will appear here.") }
    PictureSaver { id: pictures }
    MessageBox { id: question }
}
