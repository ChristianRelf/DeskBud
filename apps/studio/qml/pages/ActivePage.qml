import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import DeskBud.Backend

ScrollPage {
    id: root

    readonly property var runtime: Studio.runtime
    // The live values of the chosen Bud, or of the first one.
    readonly property var bud: { runtime.buds.revision; return runtime.buds.find(Nav.budId) }

    function follow() { if (bud.id && bud.id !== Nav.budId) Nav.budId = bud.id }
    onBudChanged: Qt.callLater(follow)

    PageHeader {
        title: qsTr("Active Buds")
        ActionButton {
            text: qsTr("Add a Bud")
            iconName: "spawn"
            kind: ActionButton.Primary
            enabled: root.runtime.connected
            onClicked: choose.popup(this, width - choose.width, height + 4)
            ActionMenu {
                id: choose
                Instantiator {
                    model: Studio.catalog
                    delegate: ActionItem {
                        required property string characterId
                        required property string name
                        required property string problem
                        text: name
                        iconName: "buds"
                        enabled: !problem
                        onTriggered: Nav.spawnRequested(characterId, name)
                    }
                    onObjectAdded: (index, item) => choose.insertItem(index, item)
                    onObjectRemoved: (index, item) => choose.removeItem(item)
                }
            }
        }
        IconButton {
            iconName: "more"
            hint: qsTr("Everyone")
            visible: root.runtime.buds.count > 0
            onClicked: everyone.popup(this, width - everyone.width, height + 4)
            ActionMenu {
                id: everyone
                ActionItem { text: qsTr("Bring everyone back"); iconName: "rescue"; onTriggered: root.runtime.command("recover") }
                ActionItem { text: qsTr("Remove everyone"); iconName: "despawn"; danger: true; onTriggered: question.ask(qsTr("Remove everyone from your desktop?"), qsTr("They stay in My Buds."), [
                    { text: qsTr("Cancel"), kind: ActionButton.Ghost },
                    { text: qsTr("Remove"), kind: ActionButton.Danger, act: () => root.runtime.command("despawnAll") }
                ]) }
            }
        }
    }

    EmptyState {
        visible: root.runtime.buds.count === 0
        Layout.fillWidth: true
        Layout.topMargin: Math.max(20, root.height * 0.16)
        iconName: "desktop"
        title: root.runtime.connected ? qsTr("Nobody is on your desktop") : qsTr("DeskBud is not running")
        note: root.runtime.connected ? qsTr("Add a Bud and it drops in from the top of your screen.") : qsTr("Start it to see your Buds.")
    }

    // One tile each, when there is a choice to make.
    Flow {
        Layout.fillWidth: true
        visible: root.runtime.buds.count > 1
        spacing: 10
        add: Transition { NumberAnimation { properties: "opacity,scale"; from: 0; to: 1; duration: Theme.soft; easing.type: Easing.OutCubic } }
        move: Transition { NumberAnimation { properties: "x,y"; duration: Theme.soft; easing.type: Easing.OutCubic } NumberAnimation { properties: "opacity,scale"; to: 1; duration: Theme.quick } }
        Repeater {
            model: root.runtime.buds
            BudTile {
                required property string budId
                required property string budCharacter
                required property string budName
                required property string budEmotion
                required property bool budPaused
                text: budName
                note: budPaused ? qsTr("paused") : budEmotion
                current: Nav.budId === budId
                character: { Studio.catalog.count; return Studio.catalog.character(budCharacter) }
                onClicked: Nav.budId = budId
            }
        }
    }

    BudDetails {
        visible: root.bud.id !== undefined
        bud: root.bud
    }
    MessageBox { id: question }
}
