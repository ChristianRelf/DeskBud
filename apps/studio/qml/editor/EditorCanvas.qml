import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import DeskBud.Backend

// A living preview, or the character at rest while its parts are being arranged.
Stage {
    id: root

    property bool partsMode: false
    readonly property var editor: Studio.editor

    BudPreview {
        id: preview
        anchors { fill: parent; bottomMargin: 56 }
        visible: !root.partsMode
        character: root.editor.character
        interactive: true
        autonomy: wander.checked
        zoom: Math.min(2.1, height / 230)
        floorMargin: 12
    }
    RowLayout {
        visible: !root.partsMode
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 12 }
        spacing: 6
        IconButton { iconName: "interact"; hint: qsTr("Try an action"); onClicked: actions.popup(this, 0, -actions.height - 4); InteractMenu { id: actions; characterActions: root.editor.actions; onChosen: (action) => preview.perform(action) } }
        IconButton { iconName: "gravity"; hint: qsTr("Drop from above"); onClicked: preview.drop() }
        IconButton { id: wander; iconName: "movement"; hint: qsTr("Let it act on its own"); checkable: true; active: checked }
        Item { Layout.fillWidth: true }
    }

    PartCanvas {
        anchors { fill: parent; margins: 12; bottomMargin: 44 }
        visible: root.partsMode
        character: root.editor.character
        editable: true
        selected: root.editor.selected
        partner: root.editor.partner
        selectionColour: Theme.accent
        onPicked: (part) => root.editor.selected = part
        onDragged: (part, dx, dy) => root.editor.movePart(dx, dy)
        onDragFinished: root.editor.endGesture()

        Timer { id: nudged; interval: 600; onTriggered: root.editor.endGesture() }
        Keys.onPressed: (event) => {
            const step = event.modifiers & Qt.ShiftModifier ? 5 : 0.5
            const moves = { [Qt.Key_Left]: [-step, 0], [Qt.Key_Right]: [step, 0], [Qt.Key_Up]: [0, -step], [Qt.Key_Down]: [0, step] }
            if (moves[event.key] && root.editor.selected) {
                root.editor.movePart(...moves[event.key])
                nudged.restart()
            } else if (event.key === Qt.Key_Delete && root.editor.part.removable) {
                root.editor.removePart()
            } else if (event.key === Qt.Key_Escape) {
                root.editor.selected = ""
            } else {
                return
            }
            event.accepted = true
        }
    }
    TextLabel {
        visible: root.partsMode
        anchors { bottom: parent.bottom; bottomMargin: 16; horizontalCenter: parent.horizontalCenter }
        text: root.editor.selected ? qsTr("Drag to move, or use the arrow keys") : qsTr("Click a part")
        color: Theme.secondary
        font.pixelSize: Theme.small
    }
}
