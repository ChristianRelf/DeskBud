import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import DeskBud.Backend

Item {
    id: root

    signal navigate(string page)
    signal createRequested
    signal spawnRequested(string id, string name)

    readonly property var catalog: Studio.catalog

    function duplicate(id) { if (id) catalog.duplicate(id) }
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

    ColumnLayout {
        anchors { fill: parent; margins: 32; topMargin: 30; bottomMargin: 0 }
        spacing: 20

        PageHeader {
            title: qsTr("My Buds")
            note: qsTr("Every Bud you can put on your desktop.")
            ActionButton { text: qsTr("New Bud"); iconName: "spawn"; kind: ActionButton.Primary; onClicked: root.createRequested() }
        }

        GridView {
            id: grid

            readonly property int columns: Math.max(2, Math.floor(width / 250))

            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.rightMargin: -16
            cellWidth: Math.floor(width / columns)
            cellHeight: 280
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: root.catalog
            ScrollBar.vertical: ThinScrollBar { }

            delegate: Item {
                id: cell
                required property string characterId
                required property string name
                required property string creator
                required property string description
                required property var character
                required property bool builtIn
                required property string problem

                width: grid.cellWidth
                height: grid.cellHeight

                Rectangle {
                    anchors { fill: parent; rightMargin: 16; bottomMargin: 16 }
                    radius: Theme.radiusLarge
                    color: Theme.panel
                    border.color: over.hovered ? Qt.alpha(Theme.secondary, 0.45) : Theme.border
                    HoverHandler { id: over }

                    ColumnLayout {
                        anchors { fill: parent; margins: 1; bottomMargin: 12 }
                        spacing: 10
                        Stage {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            border.width: 0
                            bottomLeftRadius: 0
                            bottomRightRadius: 0
                            BudPreview { anchors.fill: parent; character: cell.character; interactive: true; visible: cell.character.valid }
                            ColumnLayout {
                                visible: cell.problem
                                anchors { fill: parent; margins: 14 }
                                Icon { name: "warning"; colour: Theme.warning; Layout.alignment: Qt.AlignHCenter }
                                Label { text: cell.problem; Layout.fillWidth: true; wrapMode: Text.WordWrap; maximumLineCount: 5; font.pixelSize: Theme.small; color: Theme.secondary; horizontalAlignment: Text.AlignHCenter }
                            }
                        }
                        ColumnLayout {
                            Layout.leftMargin: 14
                            Layout.rightMargin: 14
                            spacing: 2
                            Label { text: cell.name; font.weight: Font.DemiBold; Layout.fillWidth: true }
                            Label {
                                text: cell.builtIn ? qsTr("Comes with DeskBud") : cell.creator ? qsTr("By %1").arg(cell.creator) : qsTr("Made by you")
                                color: Theme.secondary
                                font.pixelSize: Theme.small
                                Layout.fillWidth: true
                            }
                        }
                        RowLayout {
                            Layout.leftMargin: 14
                            Layout.rightMargin: 8
                            spacing: 4
                            ActionButton {
                                text: qsTr("Put on desktop")
                                enabled: Studio.runtime.connected && cell.character.valid
                                onClicked: root.spawnRequested(cell.characterId, cell.name)
                            }
                            Item { Layout.fillWidth: true }
                            IconButton { iconName: "edit"; hint: qsTr("Edit"); enabled: cell.character.valid; onClicked: root.navigate("edit:" + cell.characterId) }
                            IconButton {
                                iconName: "more"
                                hint: qsTr("More")
                                onClicked: more.popup(this, 0, height + 4)
                                ActionMenu {
                                    id: more
                                    ActionItem { text: qsTr("Duplicate"); iconName: "duplicate"; onTriggered: root.duplicate(cell.characterId) }
                                    ActionItem { text: cell.builtIn ? qsTr("Built in, cannot be deleted") : qsTr("Delete"); iconName: "trash"; danger: !cell.builtIn; enabled: !cell.builtIn; onTriggered: root.remove(cell.characterId, cell.name) }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    MessageBox { id: question }
}
