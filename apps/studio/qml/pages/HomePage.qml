import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import DeskBud.Backend

Item {
    id: root

    readonly property var runtime: Studio.runtime
    readonly property int margin: width < 720 ? 20 : 36
    property string chosen
    // Falls back to the first Bud when the chosen one has been deleted.
    readonly property string characterId: {
        Studio.catalog.count
        return Studio.catalog.character(chosen).valid ? chosen : Studio.catalog.entry(0).id ?? ""
    }

    ColumnLayout {
        anchors { fill: parent; margins: root.margin }
        spacing: 18

        PageHeader {
            title: { const hour = new Date().getHours(); return hour < 5 ? qsTr("Good night") : hour < 12 ? qsTr("Good morning") : hour < 18 ? qsTr("Good afternoon") : qsTr("Good evening") }
            note: !root.runtime.connected ? root.runtime.starting ? qsTr("Waking everyone up…") : qsTr("DeskBud is not running, so your desktop is empty.")
                : root.runtime.hidden ? qsTr("Your Buds are hidden.")
                : root.runtime.buds.count === 0 ? qsTr("Your desktop is quiet. Invite someone over.")
                : root.runtime.buds.count === 1 ? qsTr("One Bud is keeping you company.") : qsTr("%1 Buds are keeping you company.").arg(root.runtime.buds.count)
            ActionButton {
                text: qsTr("Put on desktop")
                iconName: "spawn"
                kind: ActionButton.Primary
                enabled: root.runtime.connected && root.characterId
                onClicked: Nav.spawnRequested(root.characterId, Studio.catalog.nameOf(root.characterId))
            }
        }

        Stage {
            Layout.fillWidth: true
            Layout.fillHeight: true
            BudPreview {
                id: preview
                anchors.fill: parent
                character: { Studio.catalog.count; return Studio.catalog.character(root.characterId) }
                interactive: true
                autonomy: true
                zoom: Math.min(1.9, height / 190, width / 300)
                floorMargin: 30
            }
            Row {
                anchors { right: parent.right; top: parent.top; margins: 12 }
                spacing: 4
                IconButton { iconName: "edit"; hint: qsTr("Edit"); onClicked: Nav.open("edit:" + root.characterId) }
                IconButton {
                    iconName: "interact"
                    hint: qsTr("Ask for something")
                    onClicked: actions.popup(this, width - actions.width, height + 4)
                    InteractMenu { id: actions; characterActions: { Studio.catalog.count; return Studio.catalog.actions(root.characterId) } onChosen: (action) => preview.perform(action) }
                }
            }
        }

        ListView {
            Layout.fillWidth: true
            implicitHeight: 124
            orientation: ListView.Horizontal
            spacing: 10
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: Studio.catalog
            header: Row {
                AbstractButton {
                    id: create
                    width: 112
                    height: 122
                    hoverEnabled: true
                    Accessible.name: qsTr("New Bud")
                    onClicked: Nav.createRequested(false, "edit")
                    background: Rectangle { radius: Theme.radiusLarge; color: create.hovered ? Theme.accentSoft : "transparent"; border.color: create.hovered ? Qt.alpha(Theme.accent, 0.6) : Theme.border; Behavior on color { ColorAnimation { duration: Theme.quick } } FocusRing { control: create } }
                    contentItem: Item {
                        Icon { anchors { horizontalCenter: parent.horizontalCenter; top: parent.top; topMargin: 28 } size: 34; name: "spawn"; colour: Theme.accentText; rotation: create.hovered ? 90 : 0; Behavior on rotation { NumberAnimation { duration: Theme.soft; easing.type: Easing.OutBack } } }
                        TextLabel { y: 88; width: parent.width; horizontalAlignment: Text.AlignHCenter; text: qsTr("New Bud") }
                    }
                }
                Item { width: 10; height: 1 }
            }
            delegate: BudTile {
                required property string characterId
                required property string name
                text: name
                current: root.characterId === characterId
                enabled: character.valid
                required character
                onClicked: root.chosen = characterId
            }
        }
    }
}
