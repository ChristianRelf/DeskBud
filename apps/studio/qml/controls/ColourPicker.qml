import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Saturation and brightness in a square, hue below, and the exact value as text.
Popup {
    id: root

    property color colour: "#ffffff"
    signal picked(color colour)
    signal finished

    property real hue: 0
    property real saturation: 0
    property real brightness: 1

    function openAt(item, start) {
        // Greys have no hue of their own, so the last one is kept.
        if (start.hsvSaturation > 0.001 && start.hsvHue >= 0) hue = start.hsvHue
        saturation = start.hsvSaturation
        brightness = start.hsvValue
        colour = start
        parent = item
        x = Math.min(0, item.width - width)
        y = item.height + 6
        open()
    }
    function pick() {
        colour = Qt.hsva(hue, saturation, brightness, 1)
        picked(colour)
    }

    width: 236
    padding: 12
    margins: 8
    focus: true
    background: Rectangle { radius: Theme.radiusLarge; color: Theme.elevated; border.color: Theme.border }
    onClosed: finished()

    contentItem: ColumnLayout {
        spacing: 10
        Rectangle {
            id: square
            Layout.fillWidth: true
            implicitHeight: 150
            radius: 6
            color: Qt.hsva(root.hue, 1, 1, 1)
            Rectangle {
                anchors.fill: parent
                radius: 6
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0; color: "#ffffffff" }
                    GradientStop { position: 1; color: "#00ffffff" }
                }
            }
            Rectangle {
                anchors.fill: parent
                radius: 6
                gradient: Gradient {
                    GradientStop { position: 0; color: "#00000000" }
                    GradientStop { position: 1; color: "#ff000000" }
                }
            }
            Rectangle {
                x: root.saturation * parent.width - 7
                y: (1 - root.brightness) * parent.height - 7
                width: 14
                height: 14
                radius: 7
                color: root.colour
                border.width: 2
                border.color: "#ffffff"
                Rectangle { anchors { fill: parent; margins: -1 } radius: 8; color: "transparent"; border.color: "#60000000" }
            }
            MouseArea {
                anchors.fill: parent
                preventStealing: true
                function apply(event) {
                    root.saturation = Math.max(0, Math.min(1, event.x / width))
                    root.brightness = 1 - Math.max(0, Math.min(1, event.y / height))
                    root.pick()
                }
                onPressed: (event) => apply(event)
                onPositionChanged: (event) => apply(event)
                onReleased: root.finished()
            }
        }
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 14
            radius: 7
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.000; color: "#ff0000" }
                GradientStop { position: 0.167; color: "#ffff00" }
                GradientStop { position: 0.333; color: "#00ff00" }
                GradientStop { position: 0.500; color: "#00ffff" }
                GradientStop { position: 0.667; color: "#0000ff" }
                GradientStop { position: 0.833; color: "#ff00ff" }
                GradientStop { position: 1.000; color: "#ff0000" }
            }
            Rectangle {
                x: root.hue * (parent.width - 14)
                width: 14
                height: 14
                radius: 7
                color: Qt.hsva(root.hue, 1, 1, 1)
                border.width: 2
                border.color: "#ffffff"
            }
            MouseArea {
                anchors.fill: parent
                preventStealing: true
                function apply(event) {
                    root.hue = Math.max(0, Math.min(0.9999, (event.x - 7) / (width - 14)))
                    root.pick()
                }
                onPressed: (event) => apply(event)
                onPositionChanged: (event) => apply(event)
                onReleased: root.finished()
            }
        }
        InputField {
            Layout.fillWidth: true
            source: root.colour.toString()
            maximumLength: 7
            validator: RegularExpressionValidator { regularExpression: /#[0-9a-fA-F]{6}/ }
            Accessible.name: qsTr("Colour as hex")
            onCommitted: (text) => {
                const typed = Qt.color(text)
                if (typed.hsvHue >= 0) root.hue = typed.hsvHue
                root.saturation = typed.hsvSaturation
                root.brightness = typed.hsvValue
                root.colour = typed
                root.picked(typed)
                root.finished()
            }
        }
    }
}
