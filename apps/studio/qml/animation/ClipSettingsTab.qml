import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import DeskBud.Backend

// Length, looping and when the Bud plays the animation.
TabPage {
    id: root

    readonly property var animation: Studio.animation
    readonly property var settings: animation.settings

    component Amount: ValueSlider {
        required property string key
        Layout.fillWidth: true
        labelWidth: 66
        source: root.settings[key] ?? 0
        onMoved: (value) => root.animation.set(key, value)
        onFinished: root.animation.endGesture()
    }
    component Flag: SettingRow {
        id: flag
        required property bool on
        signal switched(bool on)
        Toggle {
            id: toggle
            onToggled: flag.switched(checked)
            Accessible.name: flag.title
            Binding on checked { value: flag.on; restoreMode: Binding.RestoreNone }
        }
    }

    enabled: animation.clip
    spacing: 12

    InputField {
        Layout.fillWidth: true
        source: root.settings.label ?? ""
        maximumLength: 40
        placeholderText: qsTr("Name")
        onCommitted: (text) => root.animation.rename(text)
        onAccepted: focus = false
    }
    Amount { key: "duration"; label: qsTr("Length"); source: root.animation.duration; from: 0.1; to: Math.max(6, root.animation.duration); stepSize: 0.05; decimals: 2; suffix: " s" }
    Amount { key: "fadeIn"; label: qsTr("Blend in"); to: 1; stepSize: 0.01; decimals: 2; suffix: " s" }
    Amount { key: "fadeOut"; label: qsTr("Blend out"); to: 1; stepSize: 0.01; decimals: 2; suffix: " s" }
    RowLayout {
        spacing: 10
        TextLabel { text: qsTr("Frames"); color: Theme.secondary; Layout.preferredWidth: 66 }
        Choice { Layout.fillWidth: true; model: Array.from(new Set([12, 24, 30, 60, root.settings.fps])).sort((a, b) => a - b).map(fps => ({ label: qsTr("%1 per second").arg(fps), value: fps })); source: root.settings.fps; onChosen: (value) => root.animation.set("fps", value); Accessible.name: qsTr("Frames per second") }
    }
    Flag { title: qsTr("Loops"); on: root.settings.loop === true; onSwitched: (on) => root.animation.set("loop", on) }
    Flag { title: qsTr("Blinks meanwhile"); on: root.settings.blinks === true; onSwitched: (on) => root.animation.set("blinks", on) }
    Flag { title: qsTr("Can be interrupted"); on: root.settings.interruptible === true; onSwitched: (on) => root.animation.set("interruptible", on) }

    SectionTitle { text: qsTr("When it plays") }
    Flag { title: qsTr("In the Interact menu"); on: root.animation.inMenu; onSwitched: (on) => root.animation.setInMenu(on) }
    Flag { title: qsTr("On its own sometimes"); on: root.animation.spontaneous; onSwitched: (on) => root.animation.setSpontaneous(on) }
    Repeater {
        model: root.animation.uses
        Rectangle {
            id: use
            required property var modelData
            Layout.fillWidth: true
            implicitHeight: 44
            radius: Theme.radius
            color: Theme.field
            border.color: Theme.border
            RowLayout {
                anchors { fill: parent; leftMargin: 12; rightMargin: 4 }
                ColumnLayout {
                    spacing: 0
                    TextLabel { text: use.modelData.label; Layout.fillWidth: true }
                    TextLabel { visible: text; text: use.modelData.others ? qsTr("Takes turns with %1").arg(use.modelData.others) : ""; color: Theme.secondary; font.pixelSize: Theme.caption; Layout.fillWidth: true }
                }
                IconButton { iconName: "close"; iconSize: 18; hint: qsTr("Do not play it then"); onClicked: root.animation.unassign(use.modelData.slot) }
            }
        }
    }
    Choice {
        id: moment
        property string picked: ""
        Layout.fillWidth: true
        model: [{ label: qsTr("Also play it when…"), value: "" }].concat(root.animation.otherUses)
        source: picked
        onChosen: (value) => picked = value
        Accessible.name: qsTr("Moment")
    }
    RowLayout {
        visible: moment.picked
        spacing: 8
        ActionButton { text: qsTr("Take turns"); onClicked: { const slot = moment.picked; moment.picked = ""; root.animation.assign(slot, false) } }
        ActionButton { text: qsTr("Only this one"); onClicked: { const slot = moment.picked; moment.picked = ""; root.animation.assign(slot, true) } }
    }

    SectionTitle { text: qsTr("Change all of it") }
    Flow {
        Layout.fillWidth: true
        spacing: 8
        ActionButton { text: qsTr("Reverse"); onClicked: root.animation.reverse() }
        ActionButton { text: qsTr("Mirror"); onClicked: root.animation.mirror() }
        ActionButton { text: qsTr("Faster"); onClicked: root.animation.retime(0.8) }
        ActionButton { text: qsTr("Slower"); onClicked: root.animation.retime(1.25) }
        ActionButton { text: qsTr("Make loop seamless"); onClicked: root.animation.makeSeamless() }
    }
}
