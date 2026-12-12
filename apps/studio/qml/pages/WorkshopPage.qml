import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import DeskBud.Backend

// Animations to give to Buds, and files to exchange them with others.
Item {
    id: root

    readonly property var workshop: Studio.workshop

    ScrollPage {
        anchors.fill: parent
        spacing: 18

        PageHeader {
            title: qsTr("Workshop")
            note: qsTr("Give your Buds new moves, and swap Buds and animations with friends as files.")
            ActionButton { iconName: "import"; text: qsTr("Add from file…"); kind: ActionButton.Primary; onClicked: Nav.importRequested() }
        }

        TextLabel { text: qsTr("Animations"); font.pixelSize: Theme.heading; font.weight: Font.DemiBold; Layout.topMargin: 4 }
        GridLayout {
            id: grid
            Layout.fillWidth: true
            columns: Math.max(1, Math.floor((width + 16) / 286))
            columnSpacing: 16
            rowSpacing: 16
            uniformCellWidths: true
            Repeater {
                model: root.workshop.packs
                PackCard {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignTop
                    onRemoveRequested: question.ask(qsTr("Delete %1?").arg(name), qsTr("It moves to the recycle bin. Buds that already have these animations keep them."), [
                        { text: qsTr("Cancel"), kind: ActionButton.Ghost },
                        { text: qsTr("Delete"), kind: ActionButton.Danger, act: () => root.workshop.removePack(packId) }
                    ])
                }
            }
            // Keeps a lone last row as wide as the others.
            Repeater { model: Math.max(0, grid.columns - root.workshop.packs.count); Item { Layout.fillWidth: true } }
        }

        TextLabel { text: qsTr("Share a Bud"); font.pixelSize: Theme.heading; font.weight: Font.DemiBold; Layout.topMargin: 10 }
        TextLabel { text: qsTr("Choose one to save it as a file that others can add."); color: Theme.secondary; Layout.topMargin: -12 }
        Flow {
            Layout.fillWidth: true
            spacing: 10
            Repeater {
                model: Studio.catalog
                BudTile {
                    required property string characterId
                    required property string name
                    required character
                    text: name
                    visible: character.valid
                    onClicked: Nav.shareRequested("bud", characterId, name)
                }
            }
        }
    }

    DropArea {
        id: drop
        anchors.fill: parent
        onEntered: (drag) => drag.accepted = drag.hasUrls
        onDropped: (drop) => { root.workshop.open(drop.urls); drop.accept() }
    }
    Rectangle {
        anchors { fill: parent; margins: 14 }
        radius: 20
        color: Qt.alpha(Theme.background, 0.86)
        border { color: Theme.accent; width: 2 }
        opacity: drop.containsDrag ? 1 : 0
        visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: Theme.quick } }
        EmptyState { anchors.centerIn: parent; iconName: "import"; title: qsTr("Drop to add"); note: qsTr("You see what is inside before anything is added.") }
    }
    MessageBox { id: question }
}
