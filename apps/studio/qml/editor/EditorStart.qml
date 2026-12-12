import QtQuick
import QtQuick.Layouts
import DeskBud.Backend

// Offered while no character is open.
ColumnLayout {
    id: root

    spacing: 34
    EmptyState {
        Layout.alignment: Qt.AlignHCenter
        iconName: "edit"
        title: qsTr("Make a Bud your own")
        note: qsTr("Start fresh, or pick one below.")
        ActionButton { text: qsTr("New Bud"); iconName: "spawn"; kind: ActionButton.Primary; onClicked: Nav.createRequested(false) }
        ActionButton { text: qsTr("Surprise me"); iconName: "dice"; onClicked: Nav.createRequested(true) }
    }
    Flow {
        Layout.alignment: Qt.AlignHCenter
        Layout.maximumWidth: Math.min(root.width, Studio.catalog.count * 122 - 10)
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
                onClicked: Nav.open("edit:" + characterId)
            }
        }
    }
}
