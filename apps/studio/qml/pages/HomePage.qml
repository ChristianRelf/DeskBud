import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import DeskBud.Backend

Page {
    id: root

    signal navigate(string page)
    signal createRequested
    signal spawnRequested(string id, string name)

    readonly property var runtime: Studio.runtime
    property string characterId: "deskbud.bub"
    readonly property var character: { Studio.catalog.count; return Studio.catalog.character(characterId) }
    property string characterName

    component Fact: ColumnLayout {
        property string label
        property string value
        spacing: 3
        Layout.fillWidth: true
        Label { text: parent.value; font.pixelSize: 18; font.weight: Font.DemiBold; Layout.fillWidth: true }
        Label { text: parent.label; color: Theme.secondary; font.pixelSize: Theme.small; Layout.fillWidth: true }
    }

    PageHeader {
        title: qsTr("Home")
        note: !root.runtime.connected ? "" : root.runtime.buds.count === 0 ? qsTr("Your desktop is quiet. Invite someone over.")
            : root.runtime.hidden ? qsTr("Your Buds are hidden.") : root.runtime.buds.count === 1 ? qsTr("One Bud is keeping you company.")
            : qsTr("%1 Buds are keeping you company.").arg(root.runtime.buds.count)
        ActionButton { text: qsTr("New Bud"); iconName: "edit"; onClicked: root.createRequested() }
        ActionButton {
            text: qsTr("Put on desktop")
            iconName: "spawn"
            kind: ActionButton.Primary
            enabled: root.runtime.connected && root.character.valid
            onClicked: root.spawnRequested(root.characterId, Studio.catalog.nameOf(root.characterId))
        }
    }

    Panel {
        visible: !root.runtime.connected
        RowLayout {
            spacing: 14
            Icon { name: "warning"; colour: Theme.warning; size: 20 }
            ColumnLayout {
                spacing: 2
                Label { text: root.runtime.starting ? qsTr("Starting DeskBud…") : qsTr("DeskBud is not running"); font.weight: Font.Medium }
                Label { text: qsTr("Buds appear on your desktop while it runs."); color: Theme.secondary; font.pixelSize: Theme.small }
            }
            Item { Layout.fillWidth: true }
            ActionButton { text: qsTr("Start"); kind: ActionButton.Primary; enabled: !root.runtime.starting; onClicked: root.runtime.startRuntime() }
        }
    }

    Stage {
        Layout.fillWidth: true
        implicitHeight: Math.max(250, Math.min(360, root.height * 0.46))

        BudPreview {
            id: preview
            anchors.fill: parent
            character: root.character
            interactive: true
            autonomy: true
            zoom: 1.45
            floorMargin: 26
        }
        Label {
            anchors { left: parent.left; top: parent.top; margins: 16 }
            text: qsTr("Poke, stroke, drag or throw")
            color: Theme.secondary
            font.pixelSize: Theme.small
        }
        Row {
            anchors { right: parent.right; top: parent.top; margins: 12 }
            spacing: 6
            Repeater {
                model: { Studio.catalog.count; return Studio.catalog.actions(root.characterId).slice(0, 4) }
                ActionButton {
                    required property var modelData
                    text: modelData.label
                    implicitHeight: 28
                    onClicked: preview.perform(modelData.slot)
                }
            }
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 16
        Panel {
            title: qsTr("On your desktop")
            Layout.preferredWidth: 10
            Layout.alignment: Qt.AlignTop
            Label { visible: root.runtime.buds.count === 0; text: qsTr("Nobody yet."); color: Theme.secondary }
            Repeater {
                model: root.runtime.buds
                RowLayout {
                    id: bud
                    required property string budId
                    required property string budName
                    required property string budEmotion
                    required property bool budPaused
                    required property int index
                    visible: index < 4
                    spacing: 10
                    Rectangle { width: 7; height: 7; radius: 3.5; color: bud.budPaused ? Theme.warning : Theme.success }
                    Label { text: bud.budName; Layout.fillWidth: true }
                    Label { text: bud.budPaused ? qsTr("paused") : bud.budEmotion; color: Theme.secondary; font.pixelSize: Theme.small }
                }
            }
            ActionButton {
                visible: root.runtime.buds.count > 0
                text: root.runtime.buds.count > 4 ? qsTr("Manage all %1").arg(root.runtime.buds.count) : qsTr("Manage")
                onClicked: root.navigate("active")
            }
        }
        Panel {
            title: qsTr("Right now")
            visible: root.runtime.connected
            Layout.preferredWidth: 10
            Layout.alignment: Qt.AlignTop
            RowLayout {
                spacing: 12
                Fact { label: qsTr("Processor"); value: root.runtime.usage.cpu === undefined ? "–" : root.runtime.usage.cpu.toFixed(1) + "%" }
                Fact { label: qsTr("Memory"); value: root.runtime.usage.memory === undefined ? "–" : root.runtime.usage.memory + " MB" }
                Fact { label: qsTr("Monitors"); value: root.runtime.monitors }
            }
            SettingRow {
                title: qsTr("Focus mode")
                note: qsTr("Buds sit still and leave the pointer alone.")
                Toggle { checked: root.runtime.focusMode; onToggled: root.runtime.command("focus", { on: checked }) }
            }
        }
    }
}
