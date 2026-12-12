import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import DeskBud.Backend

// The preview with the controls of the current tab beside it, or below it in a narrow window.
Item {
    id: root

    readonly property var editor: Studio.editor
    readonly property bool wide: width > 760

    EditorStart {
        visible: !root.editor.open
        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 640)
    }

    ColumnLayout {
        visible: root.editor.open
        anchors { fill: parent; margins: 16 }
        spacing: 12

        DocumentBar {
            IconButton {
                iconName: "more"
                hint: qsTr("More")
                onClicked: more.popup(this, width - more.width, height + 4)
                ActionMenu {
                    id: more
                    ActionItem { text: qsTr("Put on desktop"); iconName: "spawn"; enabled: root.editor.characterId && !root.editor.unsaved && Studio.runtime.connected; onTriggered: Nav.spawnRequested(root.editor.characterId, root.editor.details.name) }
                    ActionItem { text: qsTr("Save as file…"); iconName: "share"; enabled: root.editor.characterId && !root.editor.unsaved; onTriggered: Nav.shareRequested("bud", root.editor.characterId, root.editor.details.name) }
                    ActionItem { text: qsTr("Save picture…"); iconName: "picture"; onTriggered: pictures.save(root.editor.character, root.editor.details.name) }
                    ActionItem { text: qsTr("Undo all changes"); iconName: "undo"; enabled: root.editor.unsaved && root.editor.characterId; onTriggered: root.editor.openCharacter(root.editor.characterId) }
                    ActionItem { text: qsTr("Close"); iconName: "close"; enabled: !root.editor.unsaved || !root.editor.canUndo; onTriggered: root.editor.closeCharacter() }
                }
            }
        }

        GridLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            columns: root.wide ? 2 : 1
            columnSpacing: 16
            rowSpacing: 12

            EditorCanvas {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 150
                partsMode: Nav.editorTab === "parts"
            }
            Rectangle {
                Layout.fillHeight: root.wide
                Layout.fillWidth: !root.wide
                Layout.preferredWidth: 336
                Layout.preferredHeight: root.height * 0.46
                radius: Theme.radiusLarge
                color: Theme.panel
                border.color: Theme.border
                clip: true
                Loader {
                    id: tab
                    anchors { fill: parent; margins: 1 }
                    active: root.editor.open
                    sourceComponent: ({ look, parts, personality, motion, details })[Nav.editorTab]
                    onLoaded: arrival.restart()
                    NumberAnimation { id: arrival; target: tab; property: "opacity"; from: Theme.animate ? 0 : 1; to: 1; duration: Theme.soft }
                }
                Component { id: look; LookTab { } }
                Component { id: parts; PartsTab { } }
                Component { id: personality; PersonalityTab { } }
                Component { id: motion; MotionTab { } }
                Component { id: details; DetailsTab { } }
            }
        }
    }
    PictureSaver { id: pictures }
}
