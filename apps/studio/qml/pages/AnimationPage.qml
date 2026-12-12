import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtQuick.Window
import DeskBud.Backend

// The Bud, the controls of the current tab beside it and the timeline below both.
Item {
    id: root

    readonly property var editor: Studio.editor
    readonly property var animation: Studio.animation
    // Keys on their own do something here, unless they are meant for a text field or a focused button.
    readonly property var focused: Window.activeFocusItem
    readonly property bool shortcuts: visible && editor.open && !(focused && (focused.cursorPosition !== undefined || focused.visualFocus === true))

    onVisibleChanged: if (!visible) animation.playing = false

    FrameAnimation { running: root.visible && root.animation.playing; onTriggered: root.animation.advance(Math.min(frameTime, 0.1)) }

    Shortcut { sequence: "Space"; enabled: root.shortcuts; onActivated: root.animation.playing = !root.animation.playing }
    Shortcut { sequence: ","; enabled: root.shortcuts; onActivated: root.animation.step(-1) }
    Shortcut { sequence: "."; enabled: root.shortcuts; onActivated: root.animation.step(1) }
    Shortcut { sequence: "K"; enabled: root.shortcuts; onActivated: root.animation.keyPart() }
    Shortcut { sequences: [StandardKey.Copy]; enabled: root.shortcuts; onActivated: root.animation.copy() }
    Shortcut { sequences: [StandardKey.Paste]; enabled: root.shortcuts; onActivated: root.animation.paste() }
    Shortcut { sequences: [StandardKey.SelectAll]; enabled: root.shortcuts; onActivated: root.animation.selectAll() }
    Shortcut { sequences: ["Delete", "Backspace"]; enabled: root.shortcuts; onActivated: root.animation.removeSelected() }

    EditorStart {
        visible: !root.editor.open
        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 640)
        iconName: "animation"
        title: qsTr("Teach a Bud to move")
        destination: "animate"
    }

    ColumnLayout {
        visible: root.editor.open
        anchors { fill: parent; margins: 16 }
        spacing: 12

        DocumentBar {
            detail: root.animation.settings.label ?? ""
            IconButton {
                iconName: "more"
                hint: qsTr("More")
                onClicked: more.popup(this, width - more.width, height + 4)
                ActionMenu {
                    id: more
                    ActionItem { text: qsTr("New animation"); iconName: "spawn"; onTriggered: Nav.animationNameRequested("") }
                    ActionItem { text: qsTr("Duplicate"); iconName: "duplicate"; enabled: root.animation.clip; onTriggered: root.animation.duplicate() }
                    ActionItem { text: qsTr("Rename…"); iconName: "edit"; enabled: root.animation.clip; onTriggered: Nav.animationNameRequested(root.animation.settings.label) }
                    ActionItem { text: qsTr("Paste keys"); iconName: "layers"; enabled: root.animation.canPaste; onTriggered: root.animation.paste() }
                    ActionItem { text: qsTr("Add to my Workshop"); iconName: "workshop"; enabled: root.animation.rows.length > 0; onTriggered: Studio.workshop.keepAnimation() }
                    ActionItem { text: qsTr("Delete animation"); iconName: "trash"; danger: true; enabled: root.animation.clip; onTriggered: root.animation.remove() }
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 12
            AnimationCanvas { Layout.fillWidth: true; Layout.fillHeight: true; Layout.minimumHeight: 130 }
            Rectangle {
                Layout.fillHeight: true
                Layout.preferredWidth: Math.min(320, root.width * 0.42)
                radius: Theme.radiusLarge
                color: Theme.panel
                border.color: Theme.border
                clip: true
                Loader {
                    id: tab
                    anchors { fill: parent; margins: 1 }
                    active: root.editor.open
                    sourceComponent: ({ library, pose, settings })[Nav.animationTab]
                    onLoaded: arrival.restart()
                    NumberAnimation { id: arrival; target: tab; property: "opacity"; from: Theme.animate ? 0 : 1; to: 1; duration: Theme.soft }
                }
                Component { id: library; LibraryTab { } }
                Component { id: pose; PoseTab { } }
                Component { id: settings; ClipSettingsTab { } }
            }
        }
        Timeline {
            Layout.fillWidth: true
            Layout.preferredHeight: Math.max(176, Math.min(290, root.height * 0.36))
        }
    }
}
