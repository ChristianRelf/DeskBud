import QtQuick
import QtQuick.Layouts
import DeskBud.Backend

// Offered while no character is open.
ColumnLayout {
    id: root

    property string iconName: "edit"
    property string title: qsTr("Make a Bud your own")
    property string destination: "edit"

    spacing: 34
    EmptyState {
        Layout.alignment: Qt.AlignHCenter
        iconName: root.iconName
        title: root.title
        note: qsTr("Start fresh, or pick one below.")
        ActionButton { text: qsTr("New Bud"); iconName: "spawn"; kind: ActionButton.Primary; onClicked: Nav.createRequested(false, root.destination) }
        ActionButton { text: qsTr("Surprise me"); iconName: "dice"; onClicked: Nav.createRequested(true, root.destination) }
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
                onClicked: Nav.open(root.destination + ":" + characterId)
            }
        }
    }
}
