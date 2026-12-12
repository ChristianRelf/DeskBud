import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import DeskBud.Backend

Page {
    id: root

    signal navigate(string page)
    signal spawnRequested(string id, string name)

    readonly property var runtime: Studio.runtime

    component Mode: Rectangle {
        id: mode
        property string title
        property string note
        property string iconName
        property bool on: false
        signal toggled(bool on)

        Layout.fillWidth: true
        Layout.preferredWidth: 10
        implicitHeight: 64
        radius: Theme.radiusLarge
        color: on ? Theme.accentSoft : Theme.panel
        border.color: on ? Qt.alpha(Theme.accent, 0.45) : Theme.border
        RowLayout {
            anchors { fill: parent; leftMargin: 14; rightMargin: 14 }
            spacing: 11
            Icon { name: mode.iconName; colour: mode.on ? Theme.accentText : Theme.secondary }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 1
                Label { text: mode.title; font.weight: Font.Medium; Layout.fillWidth: true }
                Label { text: mode.note; color: Theme.secondary; font.pixelSize: Theme.caption; Layout.fillWidth: true }
            }
            Toggle { checked: mode.on; onToggled: mode.toggled(checked); Accessible.name: mode.title }
        }
    }

    PageHeader {
        title: qsTr("Active Buds")
        note: qsTr("Everyone on your desktop right now.")
        ActionButton { text: qsTr("Find my Buds"); iconName: "rescue"; enabled: root.runtime.buds.count > 0; onClicked: root.runtime.command("recover") }
        ActionButton {
            text: qsTr("Add a Bud")
            iconName: "spawn"
            kind: ActionButton.Primary
            enabled: root.runtime.connected
            onClicked: choose.popup(this, 0, height + 4)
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
                        onTriggered: root.spawnRequested(characterId, name)
                    }
                    onObjectAdded: (index, item) => choose.insertItem(index, item)
                    onObjectRemoved: (index, item) => choose.removeItem(item)
                }
            }
        }
    }

    GridLayout {
        Layout.fillWidth: true
        columns: root.width > 900 ? 4 : 2
        columnSpacing: 12
        rowSpacing: 12
        enabled: root.runtime.connected
        Mode { title: qsTr("Hidden"); note: qsTr("Out of sight"); iconName: "hide"; on: root.runtime.hidden; onToggled: (on) => root.runtime.command("hide", { on }) }
        Mode { title: qsTr("Paused"); note: qsTr("Frozen in place"); iconName: "pause"; on: root.runtime.paused; onToggled: (on) => root.runtime.command("pause", { on }) }
        Mode { title: qsTr("Focus"); note: qsTr("Calm and quiet"); iconName: "focus"; on: root.runtime.focusMode; onToggled: (on) => root.runtime.command("focus", { on }) }
        Mode { title: qsTr("Click-through"); note: qsTr("Clicks pass by"); iconName: "clickthrough"; on: root.runtime.settings["desktop.clickThrough"] === true; onToggled: (on) => root.runtime.setSetting("desktop.clickThrough", on) }
    }

    EmptyState {
        visible: root.runtime.buds.count === 0
        Layout.fillWidth: true
        Layout.topMargin: 70
        iconName: "desktop"
        title: root.runtime.connected ? qsTr("Nobody is on your desktop") : qsTr("DeskBud is not running")
        note: root.runtime.connected ? qsTr("Add a Bud and it will drop in from the top of your screen.") : qsTr("Start it to see your Buds.")
        ActionButton { visible: !root.runtime.connected; text: qsTr("Start"); kind: ActionButton.Primary; enabled: !root.runtime.starting; onClicked: root.runtime.startRuntime() }
    }

    Repeater {
        model: root.runtime.buds
        Rectangle {
            id: card
            required property string budId
            required property string budCharacter
            required property string budName
            required property string budEmotion
            required property real budScale
            required property real budEnergy
            required property real budAffection
            required property bool budAsleep
            required property bool budPaused

            function command(name, extra) { root.runtime.command(name, Object.assign({ bud: budId }, extra || {})) }

            Layout.fillWidth: true
            implicitHeight: 124
            radius: Theme.radiusLarge
            color: Theme.panel
            border.color: Theme.border

            RowLayout {
                anchors { fill: parent; margins: 12 }
                spacing: 18
                Stage {
                    Layout.preferredWidth: 118
                    Layout.fillHeight: true
                    BudPreview {
                        anchors.fill: parent
                        floorMargin: 10
                        asleep: card.budAsleep
                        character: { Studio.catalog.count; return Studio.catalog.character(card.budCharacter) }
                    }
                }
                ColumnLayout {
                    Layout.preferredWidth: 220
                    Layout.maximumWidth: 260
                    spacing: 9
                    RowLayout {
                        spacing: 8
                        Label { text: card.budName; font.pixelSize: Theme.heading; font.weight: Font.DemiBold }
                        Rectangle {
                            implicitWidth: feeling.implicitWidth + 14
                            implicitHeight: 19
                            radius: 9.5
                            color: card.budPaused ? Qt.alpha(Theme.warning, 0.16) : Theme.accentSoft
                            Label { id: feeling; anchors.centerIn: parent; text: card.budPaused ? qsTr("paused") : card.budEmotion; font.pixelSize: Theme.caption; color: card.budPaused ? Theme.warning : Theme.accentText }
                        }
                    }
                    Meter { Layout.fillWidth: true; label: qsTr("Energy"); value: card.budEnergy; colour: card.budEnergy < 0.25 ? Theme.warning : Theme.success }
                    Meter { Layout.fillWidth: true; label: qsTr("Affection"); value: card.budAffection; colour: "#ff9db4" }
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 10
                    ValueSlider {
                        Layout.fillWidth: true
                        label: qsTr("Size")
                        labelWidth: 34
                        source: card.budScale
                        from: 0.3
                        to: 3
                        stepSize: 0.05
                        displayFactor: 100
                        suffix: "%"
                        onMoved: (value) => card.command("scale", { value })
                    }
                    RowLayout {
                        spacing: 4
                        ActionButton {
                            text: qsTr("Interact")
                            iconName: "interact"
                            enabled: !card.budPaused
                            onClicked: interact.popup(this, 0, height + 4)
                            ActionMenu {
                                id: interact
                                Repeater {
                                    model: { Studio.catalog.count; return Studio.catalog.actions(card.budCharacter) }
                                    ActionItem {
                                        required property var modelData
                                        text: modelData.label
                                        onTriggered: card.command("perform", { action: modelData.slot })
                                    }
                                }
                            }
                        }
                        Item { Layout.fillWidth: true }
                        IconButton { iconName: card.budAsleep ? "wake" : "sleep"; hint: card.budAsleep ? qsTr("Wake up") : qsTr("Sleep"); active: card.budAsleep; onClicked: card.command(card.budAsleep ? "wake" : "sleep") }
                        IconButton { iconName: card.budPaused ? "resume" : "pause"; hint: card.budPaused ? qsTr("Resume") : qsTr("Pause"); active: card.budPaused; onClicked: card.command("pauseBud", { on: !card.budPaused }) }
                        IconButton { iconName: "rescue"; hint: qsTr("Bring to the main screen"); onClicked: card.command("bringBack") }
                        IconButton { iconName: "duplicate"; hint: qsTr("Duplicate"); onClicked: card.command("duplicate") }
                        IconButton { iconName: "edit"; hint: qsTr("Edit character"); onClicked: root.navigate("edit:" + card.budCharacter) }
                        IconButton { iconName: "despawn"; hint: qsTr("Remove from desktop"); onClicked: card.command("despawn") }
                    }
                }
            }
        }
    }
    ActionButton {
        visible: root.runtime.buds.count > 1
        Layout.alignment: Qt.AlignRight
        text: qsTr("Remove everyone")
        kind: ActionButton.Danger
        onClicked: question.ask(qsTr("Remove all %1 Buds from your desktop?").arg(root.runtime.buds.count), qsTr("Their characters stay in My Buds."), [
            { text: qsTr("Cancel"), kind: ActionButton.Ghost },
            { text: qsTr("Remove everyone"), kind: ActionButton.Danger, act: () => root.runtime.command("despawnAll") }
        ])
    }
    MessageBox { id: question }
}
