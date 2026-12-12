import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import DeskBud.Backend

// Everything about one Bud on the desktop. The preview moves below the controls' width when narrow.
Rectangle {
    id: root

    property var bud: ({})
    readonly property bool wide: width > 640

    function command(name, extra) { Studio.runtime.command(name, Object.assign({ bud: bud.id }, extra || {})) }

    component Act: ActionButton { Layout.fillWidth: true; Layout.preferredWidth: 10 }

    Layout.fillWidth: true
    implicitHeight: grid.implicitHeight + 32
    radius: Theme.radiusLarge
    color: Theme.panel
    border.color: Theme.border

    GridLayout {
        id: grid
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 16 }
        columns: root.wide ? 2 : 1
        columnSpacing: 26
        rowSpacing: 18

        Stage {
            Layout.fillWidth: true
            Layout.preferredWidth: 10
            Layout.fillHeight: root.wide
            Layout.minimumHeight: 220
            BudPreview {
                anchors.fill: parent
                interactive: true
                asleep: root.bud.asleep ?? false
                character: { Studio.catalog.count; return Studio.catalog.character(root.bud.character ?? "") }
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            Layout.preferredWidth: 11
            Layout.topMargin: 6
            Layout.bottomMargin: 6
            spacing: 16
            RowLayout {
                spacing: 10
                TextLabel { text: root.bud.name ?? ""; font.pixelSize: 20; font.weight: Font.DemiBold; Layout.fillWidth: true }
                Rectangle {
                    implicitWidth: feeling.implicitWidth + 20
                    implicitHeight: 26
                    radius: 13
                    color: root.bud.paused ? Qt.alpha(Theme.warning, 0.16) : Theme.accentSoft
                    Behavior on color { ColorAnimation { duration: Theme.soft } }
                    Behavior on implicitWidth { NumberAnimation { duration: Theme.quick } }
                    TextLabel { id: feeling; anchors.centerIn: parent; text: root.bud.paused ? qsTr("paused") : root.bud.emotion ?? ""; font.pixelSize: Theme.small; color: root.bud.paused ? Theme.warning : Theme.accentText }
                }
            }
            Meter { Layout.fillWidth: true; label: qsTr("Energy"); value: root.bud.energy ?? 0; colour: value < 0.25 ? Theme.warning : Theme.success }
            Meter { Layout.fillWidth: true; label: qsTr("Affection"); value: root.bud.affection ?? 0; colour: "#ff9db4" }
            ValueSlider {
                Layout.fillWidth: true
                label: qsTr("Size")
                labelWidth: 62
                source: root.bud.scale ?? 1
                from: 0.3
                to: 3
                stepSize: 0.01
                displayFactor: 100
                suffix: "%"
                onMoved: (value) => root.command("scale", { value })
            }
            GridLayout {
                Layout.fillWidth: true
                Layout.topMargin: 4
                columns: 2
                columnSpacing: 8
                rowSpacing: 8
                Act {
                    text: qsTr("Interact")
                    iconName: "interact"
                    enabled: !root.bud.paused
                    onClicked: interact.popup(this, 0, height + 4)
                    InteractMenu { id: interact; characterActions: { Studio.catalog.count; return Studio.catalog.actions(root.bud.character ?? "") } onChosen: (action) => root.command("perform", { action }) }
                }
                Act { text: root.bud.asleep ? qsTr("Wake up") : qsTr("Sleep"); iconName: root.bud.asleep ? "wake" : "sleep"; onClicked: root.command(root.bud.asleep ? "wake" : "sleep") }
                Act { text: root.bud.paused ? qsTr("Resume") : qsTr("Pause"); iconName: root.bud.paused ? "resume" : "pause"; onClicked: root.command("pauseBud", { on: !root.bud.paused }) }
                Act {
                    text: qsTr("More")
                    iconName: "more"
                    onClicked: more.popup(this, 0, height + 4)
                    ActionMenu {
                        id: more
                        ActionItem { text: qsTr("Edit character"); iconName: "edit"; onTriggered: Nav.open("edit:" + root.bud.character) }
                        ActionItem { text: qsTr("Duplicate"); iconName: "duplicate"; onTriggered: root.command("duplicate") }
                        ActionItem { text: qsTr("Bring to main screen"); iconName: "rescue"; onTriggered: root.command("bringBack") }
                        ActionItem { text: qsTr("Remove from desktop"); iconName: "despawn"; danger: true; onTriggered: root.command("despawn") }
                    }
                }
            }
        }
    }
}
