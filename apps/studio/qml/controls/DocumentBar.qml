import QtQuick
import QtQuick.Layouts
import DeskBud.Backend

// The open Bud's name with undo, redo and save, shared by the pages that edit it.
RowLayout {
    id: root

    property string detail // What of the Bud is being edited, if not all of it.
    default property alias extra: slot.data
    readonly property var editor: Studio.editor

    Layout.fillWidth: true
    Layout.leftMargin: 4
    spacing: 4

    TextLabel { text: root.editor.details.name ?? ""; font.pixelSize: 20; font.weight: Font.DemiBold; font.letterSpacing: -0.3; Layout.maximumWidth: 280 }
    TextLabel { visible: root.detail; text: root.detail; color: Theme.secondary; font.pixelSize: 16; Layout.leftMargin: 6; Layout.maximumWidth: 220 }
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
        Tip { text: qsTr("Unsaved changes"); shown: dot.hovered && root.editor.unsaved }
    }
    Item { Layout.fillWidth: true }
    IconButton { iconName: "undo"; hint: root.editor.canUndo ? qsTr("Undo: %1").arg(root.editor.undoText) : qsTr("Undo"); enabled: root.editor.canUndo; onClicked: root.editor.undo() }
    IconButton { iconName: "redo"; hint: root.editor.canRedo ? qsTr("Redo: %1").arg(root.editor.redoText) : qsTr("Redo"); enabled: root.editor.canRedo; onClicked: root.editor.redo() }
    RowLayout { id: slot; Layout.fillWidth: false; spacing: 4 }
    ActionButton { Layout.leftMargin: 6; text: root.editor.needsName ? qsTr("Save as…") : qsTr("Save"); kind: ActionButton.Primary; enabled: root.editor.unsaved || root.editor.needsName; onClicked: Nav.saveRequested() }
}
