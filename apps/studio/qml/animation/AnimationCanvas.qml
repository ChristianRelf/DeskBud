import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import DeskBud.Backend

// The Bud at the playhead, where its parts are posed, or the whole Bud performing the animation.
Stage {
    id: root

    readonly property var editor: Studio.editor
    readonly property var animation: Studio.animation
    property int tool: PartCanvas.Move

    component Tool: IconButton {
        required property int kind
        active: root.tool === kind
        onClicked: root.tool = kind
    }

    PartCanvas {
        id: canvas
        anchors { fill: parent; margins: 12; bottomMargin: 52 }
        visible: !live.checked
        character: root.editor.character
        animation: root.animation.clip
        time: root.animation.time
        ghosts: onion.checked && !root.animation.playing ? 2 : 0
        ghostStep: Math.max(root.animation.frameLength * 3, 0.08)
        tool: root.tool
        editable: true
        selected: root.animation.playing ? "" : root.editor.selected
        partner: root.animation.mirrored && !root.animation.playing ? root.editor.partner : ""
        selectionColour: Theme.accent
        onPicked: (part) => {
            root.animation.playing = false
            root.editor.selected = part
            if (part) Nav.animationTab = "pose"
        }
        onDragged: (part, dx, dy) => root.animation.movePart(dx, dy)
        onTurned: (part, degrees) => root.animation.turnPart(degrees)
        onResized: (part, factor) => root.animation.sizePart(factor)
        onDragFinished: root.animation.endGesture()

        Timer { id: nudged; interval: 600; onTriggered: root.animation.endGesture() }
        Keys.onPressed: (event) => {
            const step = event.modifiers & Qt.ShiftModifier ? 5 : 0.5
            const moves = { [Qt.Key_Left]: [-step, 0], [Qt.Key_Right]: [step, 0], [Qt.Key_Up]: [0, -step], [Qt.Key_Down]: [0, step] }
            if (moves[event.key] && root.editor.selected) {
                root.animation.movePart(...moves[event.key])
                nudged.restart()
            } else if (event.key === Qt.Key_Escape) {
                root.editor.selected = ""
            } else {
                return
            }
            event.accepted = true
        }
    }

    BudPreview {
        id: bud
        anchors { fill: parent; bottomMargin: 52 }
        visible: live.checked
        character: root.editor.character
        interactive: true
        zoom: Math.min(2.1, height / 230)
        floorMargin: 12
        function show() { if (live.checked && root.animation.clip) performClip(root.animation.clip) }
    }
    Connections { target: root.animation; function onClipChanged() { Qt.callLater(bud.show) } }

    RowLayout {
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 10 }
        spacing: 2
        Tool { visible: !live.checked; kind: PartCanvas.Move; iconName: "move"; hint: qsTr("Move parts") }
        Tool { visible: !live.checked; kind: PartCanvas.Turn; iconName: "turn"; hint: qsTr("Turn parts") }
        Tool { visible: !live.checked; kind: PartCanvas.Resize; iconName: "resize"; hint: qsTr("Resize parts") }
        IconButton { visible: live.checked; iconName: "resume"; hint: qsTr("Perform it again"); onClicked: bud.show() }
        Item { Layout.fillWidth: true }
        IconButton { visible: !live.checked; iconName: "mirror"; active: root.animation.mirrored; hint: active ? qsTr("Both sides move, as in a mirror") : qsTr("Only the selected side moves"); onClicked: root.animation.mirrored = !active }
        IconButton { id: onion; visible: !live.checked; checkable: true; active: checked; iconName: "onion"; hint: qsTr("Show the poses before and after") }
        IconButton { id: live; checkable: true; active: checked; iconName: "buds"; hint: checked ? qsTr("Back to posing") : qsTr("Try it on a living Bud"); onToggled: { root.animation.playing = false; Qt.callLater(bud.show) } }
    }
}
