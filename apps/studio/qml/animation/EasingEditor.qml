import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import DeskBud.Backend

// How the movement from the selected key to the next one speeds up and slows down.
ColumnLayout {
    id: root

    readonly property var animation: Studio.animation
    readonly property var keys: animation.selection
    readonly property string current: keys.easing ?? "inOut"
    readonly property var presets: [
        { label: qsTr("Smooth"), value: "inOut" }, { label: qsTr("Even"), value: "linear" }, { label: qsTr("Start slowly"), value: "in" },
        { label: qsTr("End slowly"), value: "out" }, { label: qsTr("Overshoot"), value: "back" }, { label: qsTr("Wind up"), value: "anticipate" },
        { label: qsTr("Bounce"), value: "bounce" }, { label: qsTr("Elastic"), value: "elastic" }, { label: qsTr("Spring"), value: "spring" },
        { label: qsTr("Wait, then jump"), value: "step" }
    ]
    // Handles that resemble each preset, so that dragging carries on from it.
    readonly property var shapes: ({ inOut: [0.33, 0, 0.67, 1], linear: [0.33, 0.33, 0.67, 0.67], in: [0.55, 0.06, 0.68, 0.19], out: [0.22, 0.61, 0.36, 1],
                                     back: [0.34, 1.56, 0.64, 1], anticipate: [0.36, 0, 0.66, -0.56] })
    readonly property var handles: keys.bezier ?? shapes[current] ?? shapes.inOut

    spacing: 8
    RowLayout {
        Layout.fillWidth: true
        spacing: 10
        TextLabel { text: qsTr("Easing"); color: Theme.secondary; Layout.preferredWidth: 58 }
        Choice {
            Layout.fillWidth: true
            model: root.current === "custom" ? root.presets.concat({ label: qsTr("Your own"), value: "custom" })
                 : root.current === "mixed" ? root.presets.concat({ label: qsTr("Different"), value: "mixed" }) : root.presets
            source: root.current
            onChosen: (value) => {
                if (value === "custom" || value === "mixed") return
                root.animation.setSelectedEasing(value)
                root.animation.endGesture()
            }
            Accessible.name: qsTr("Easing")
        }
    }
    Rectangle {
        id: field

        readonly property real inset: 16
        // Room above and below for curves that overshoot.
        function px(x) { return inset + x * (width - 2 * inset) }
        function py(y) { return height * 0.76 - y * height * 0.52 }

        Layout.fillWidth: true
        implicitHeight: 128
        radius: Theme.radius
        color: Theme.field
        border.color: Theme.border
        clip: true

        Canvas {
            id: plot
            anchors.fill: parent
            readonly property var curve: root.keys.curve ?? []
            readonly property var handles: root.handles
            readonly property color line: Theme.accentText
            readonly property color faint: Theme.border
            onCurveChanged: requestPaint()
            onHandlesChanged: requestPaint()
            onLineChanged: requestPaint()
            onFaintChanged: requestPaint()
            onWidthChanged: requestPaint()
            onPaint: {
                const g = getContext("2d")
                g.clearRect(0, 0, width, height)
                const path = (points, colour, thickness) => {
                    g.beginPath()
                    points.forEach(([x, y], i) => i ? g.lineTo(field.px(x), field.py(y)) : g.moveTo(field.px(x), field.py(y)))
                    g.strokeStyle = colour
                    g.lineWidth = thickness
                    g.stroke()
                }
                path([[0, 0], [1, 0]], faint, 1)
                path([[0, 1], [1, 1]], faint, 1)
                const [x1, y1, x2, y2] = handles
                path([[0, 0], [x1, y1]], Theme.secondary, 1)
                path([[1, 1], [x2, y2]], Theme.secondary, 1)
                if (curve.length > 1) path(curve.map((y, i) => [i / (curve.length - 1), y]), line, 2.5)
            }
        }
        Repeater {
            model: 2
            Rectangle {
                id: handle
                required property int index
                width: 12
                height: 12
                radius: 6
                x: field.px(root.handles[index * 2]) - 6
                y: field.py(root.handles[index * 2 + 1]) - 6
                color: "#ffffff"
                border.color: Theme.accent
                border.width: 2
                scale: grip.held === index ? 1.2 : 1
                Behavior on scale { NumberAnimation { duration: Theme.quick } }
            }
        }
        // Anywhere in the picture takes hold of the nearer handle.
        MouseArea {
            id: grip
            property int held: -1
            function drag(mouse) {
                const next = Array.from(root.handles)
                next[held * 2] = Number(Math.min(1, Math.max(0, (mouse.x - field.inset) / (field.width - 2 * field.inset))).toFixed(2))
                next[held * 2 + 1] = Number(Math.min(1.45, Math.max(-0.45, (field.height * 0.76 - mouse.y) / (field.height * 0.52))).toFixed(2))
                root.animation.setSelectedBezier(next)
            }
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            preventStealing: true
            onPressed: (mouse) => {
                const distance = (i) => Math.hypot(field.px(root.handles[i * 2]) - mouse.x, field.py(root.handles[i * 2 + 1]) - mouse.y)
                held = distance(0) <= distance(1) ? 0 : 1
            }
            onPositionChanged: (mouse) => drag(mouse)
            onReleased: { held = -1; root.animation.endGesture() }
            onCanceled: { held = -1; root.animation.endGesture() }
        }
    }
}
