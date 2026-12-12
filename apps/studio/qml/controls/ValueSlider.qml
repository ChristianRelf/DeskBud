import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// A slider that follows `source` unless the user is holding it. The value beside it can be typed for precision.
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

    TextLabel {
        visible: root.label
        text: root.label
        color: Theme.secondary
        Layout.preferredWidth: root.labelWidth
        HoverHandler { id: over }
        Tip { text: root.hint; shown: over.hovered }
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
        snapMode: root.stepSize > 0 ? Slider.SnapAlways : Slider.NoSnap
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
            FocusRing { control: slider; radius: 10 }
        }
    }
    TextInput {
        id: entry

        readonly property string number: (slider.value * root.displayFactor).toFixed(root.decimals)
        property string before // What was there when typing began.

        function apply() {
            const typed = parseFloat(text.replace(",", "."))
            if (text === before || isNaN(typed)) return
            before = text
            root.moved(Number(Math.min(root.to, Math.max(root.from, typed / root.displayFactor)).toFixed(4)))
            root.finished()
        }

        Layout.preferredWidth: root.valueWidth
        horizontalAlignment: TextInput.AlignRight
        verticalAlignment: TextInput.AlignVCenter
        enabled: root.enabled
        opacity: enabled ? 1 : 0.4
        color: Theme.text
        selectionColor: Theme.accent
        selectedTextColor: Theme.onAccent
        font.features: { "tnum": 1 }
        font.pixelSize: Theme.small
        maximumLength: 8
        selectByMouse: true
        activeFocusOnTab: true
        Accessible.name: root.label

        Binding on text { value: entry.number + root.suffix; when: !entry.activeFocus; restoreMode: Binding.RestoreNone }
        onActiveFocusChanged: {
            if (!activeFocus) return
            text = before = number
            Qt.callLater(selectAll)
        }
        onEditingFinished: { apply(); focus = false }
        Keys.onEscapePressed: { text = before; focus = false }

        HoverHandler { cursorShape: Qt.IBeamCursor }
        Rectangle {
            z: -1
            anchors { fill: parent; leftMargin: -4; rightMargin: -6; topMargin: -4; bottomMargin: -4 }
            radius: 6
            visible: entry.activeFocus || near.hovered
            color: Theme.field
            border.color: entry.activeFocus ? Theme.accent : Theme.border
        }
        HoverHandler { id: near }
    }
}
