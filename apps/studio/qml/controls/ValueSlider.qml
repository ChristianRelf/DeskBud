import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// A slider that follows `source` unless the user is holding it, with its value shown beside it.
RowLayout {
    id: root

    property string label
    property string hint
    property real source: 0
    property real from: 0
    property real to: 1
    property real stepSize: 0
    property int decimals: 0
    property string suffix
    property real displayFactor: 1
    property int labelWidth: 96
    property int valueWidth: 46

    signal moved(real value)
    signal finished

    spacing: 10

    Label {
        visible: root.label
        text: root.label
        color: Theme.secondary
        Layout.preferredWidth: root.labelWidth
        HoverHandler { id: over }
        Tip { text: root.hint; visible: over.hovered && root.hint }
    }
    Slider {
        id: slider

        Layout.fillWidth: true
        Layout.minimumWidth: 60
        implicitHeight: 24
        padding: 0
        from: root.from
        to: root.to
        stepSize: root.stepSize
        enabled: root.enabled
        opacity: enabled ? 1 : 0.4
        onMoved: root.moved(value)
        onPressedChanged: if (!pressed) root.finished()
        Keys.onReleased: root.finished()
        Accessible.name: root.label

        Binding on value { value: root.source; when: !slider.pressed; restoreMode: Binding.RestoreNone }

        background: Rectangle {
            y: (slider.height - height) / 2
            width: slider.width
            height: 4
            radius: 2
            color: Theme.dark ? "#34363d" : "#d8d9e0"
            Rectangle { width: slider.visualPosition * (parent.width - 14) + 7; height: 4; radius: 2; color: Theme.accent }
        }
        handle: Rectangle {
            x: slider.visualPosition * (slider.width - width)
            y: (slider.height - height) / 2
            width: 14
            height: 14
            radius: 7
            color: "#ffffff"
            border.color: Theme.dark ? "#ffffff" : "#b9bbc6"
            scale: slider.pressed ? 1.15 : slider.hovered ? 1.08 : 1
            Behavior on scale { NumberAnimation { duration: 80 } }
            FocusRing { control: slider; anchors.fill: parent; radius: 10 }
        }
    }
    Label {
        Layout.preferredWidth: root.valueWidth
        horizontalAlignment: Text.AlignRight
        text: (slider.value * root.displayFactor).toFixed(root.decimals) + root.suffix
        font.features: { "tnum": 1 }
        font.pixelSize: Theme.small
    }
}
