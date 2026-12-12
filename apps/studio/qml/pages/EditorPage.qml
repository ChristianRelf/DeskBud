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

        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 4
            spacing: 4
            TextLabel { text: root.editor.details.name ?? ""; font.pixelSize: 20; font.weight: Font.DemiBold; font.letterSpacing: -0.3; Layout.maximumWidth: 280 }
            Rectangle {
                Layout.leftMargin: 6
                width: 8
                height: 8
                radius: 4
                color: Theme.accent
                opacity: root.editor.unsaved ? 1 : 0
                scale: root.editor.unsaved ? 1 : 0
                Behavior on opacity { NumberAnimation { duration: Theme.quick } }
                Behavior on scale { NumberAnimation { duration: Theme.soft; easing.type: Easing.OutBack } }
                HoverHandler { id: dot }
                Tip { text: qsTr("Unsaved changes"); visible: dot.hovered && root.editor.unsaved }
            }
            Item { Layout.fillWidth: true }
            IconButton { iconName: "undo"; hint: root.editor.canUndo ? qsTr("Undo: %1").arg(root.editor.undoText) : qsTr("Undo"); enabled: root.editor.canUndo; onClicked: root.editor.undo() }
            IconButton { iconName: "redo"; hint: root.editor.canRedo ? qsTr("Redo: %1").arg(root.editor.redoText) : qsTr("Redo"); enabled: root.editor.canRedo; onClicked: root.editor.redo() }
            IconButton {
                iconName: "more"
                hint: qsTr("More")
                onClicked: more.popup(this, width - more.width, height + 4)
                ActionMenu {
                    id: more
                    ActionItem { text: qsTr("Put on desktop"); iconName: "spawn"; enabled: root.editor.characterId && !root.editor.unsaved && Studio.runtime.connected; onTriggered: Nav.spawnRequested(root.editor.characterId, root.editor.details.name) }
                    ActionItem { text: qsTr("Save picture…"); iconName: "picture"; onTriggered: pictures.save(root.editor.character, root.editor.details.name) }
                    ActionItem { text: qsTr("Undo all changes"); iconName: "undo"; enabled: root.editor.unsaved && root.editor.characterId; onTriggered: root.editor.openCharacter(root.editor.characterId) }
                    ActionItem { text: qsTr("Close"); iconName: "close"; enabled: !root.editor.unsaved || !root.editor.canUndo; onTriggered: root.editor.closeCharacter() }
                }
            }
            ActionButton { Layout.leftMargin: 6; text: root.editor.needsName ? qsTr("Save as…") : qsTr("Save"); kind: ActionButton.Primary; enabled: root.editor.unsaved || root.editor.needsName; onClicked: Nav.saveRequested() }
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
