import QtQuick
import DeskBud.Backend

// Performs one of several animations after the other while `playing`, and holds a typical pose otherwise.
// One that is asked for by name is performed once in any case.
Stage {
    id: root

    property var character
    property var clips: [] // { clip, label, duration }
    property bool playing: false
    property int index: 0
    property bool asked: false
    readonly property bool performing: playing || asked
    readonly property var current: clips[index]

    function show(index) {
        root.index = index
        asked = true
        canvas.time = 0
    }

    onPerformingChanged: canvas.time = performing || !current ? 0 : current.duration * 0.4

    PartCanvas {
        id: canvas
        anchors { fill: parent; margins: 2 }
        character: root.character
        animation: root.current?.clip ?? ""
        time: root.current ? root.current.duration * 0.4 : 0
    }
    FrameAnimation {
        running: root.visible && root.performing && root.current !== undefined
        onTriggered: {
            const next = canvas.time + Math.min(frameTime, 0.1)
            if (next < root.current.duration) {
                canvas.time = next
                return
            }
            root.asked = false
            if (!root.playing) return
            root.index = (root.index + 1) % root.clips.length
            canvas.time = 0
        }
    }
}
