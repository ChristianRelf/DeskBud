import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import DeskBud.Backend

// The selected part at the playhead, and whatever is selected on the timeline.
TabPage {
    id: root

    readonly property var editor: Studio.editor
    readonly property var animation: Studio.animation
    readonly property var keys: animation.selection
    readonly property var event: animation.events[animation.selectedEvent]

    component Divider: Rectangle { Layout.fillWidth: true; Layout.topMargin: 6; Layout.bottomMargin: 4; implicitHeight: 1; color: Theme.border }

    spacing: 10

    // Selected keys
    ColumnLayout {
        visible: root.keys.count > 0
        Layout.fillWidth: true
        spacing: 8
        RowLayout {
            Layout.fillWidth: true
            TextLabel { text: root.keys.count === 1 ? root.keys.label : qsTr("%1 keys").arg(root.keys.count); font.weight: Font.DemiBold; Layout.fillWidth: true }
            IconButton { iconName: "duplicate"; hint: qsTr("Copy (Ctrl+C)"); onClicked: root.animation.copy() }
            IconButton { iconName: "trash"; hint: qsTr("Remove (Delete)"); onClicked: root.animation.removeSelected() }
        }
        ValueSlider {
            readonly property var control: root.animation.controls.find(c => c.track === root.keys.track)
            Layout.fillWidth: true
            visible: root.keys.count === 1 && control !== undefined
            label: qsTr("Value")
            labelWidth: 58
            from: control?.from ?? 0
            to: control?.to ?? 1
            stepSize: control?.step ?? 0
            displayFactor: control?.factor ?? 1
            decimals: control?.decimals ?? 0
            suffix: control?.suffix ?? ""
            source: root.keys.value ?? 0
            onMoved: (value) => root.animation.setSelectedValue(value)
            onFinished: root.animation.endGesture()
        }
        EasingEditor { Layout.fillWidth: true }
        Divider { }
    }

    // Selected effect
    ColumnLayout {
        id: effect
        readonly property string kind: root.event?.kind ?? ""
        readonly property var range: ({ jump: [200, 1000, 10], squash: [-4, 4, 0.1] })[kind] ?? [1, 20, 1]
        visible: root.event !== undefined
        Layout.fillWidth: true
        spacing: 8
        RowLayout {
            Layout.fillWidth: true
            TextLabel { text: qsTr("Effect"); font.weight: Font.DemiBold; Layout.fillWidth: true }
            IconButton { iconName: "trash"; hint: qsTr("Remove (Delete)"); onClicked: root.animation.removeSelected() }
        }
        Choice {
            Layout.fillWidth: true
            model: [{ label: qsTr("Hearts"), value: "hearts" }, { label: qsTr("Stars"), value: "stars" }, { label: qsTr("Dust"), value: "dust" },
                    { label: qsTr("Jump"), value: "jump" }, { label: qsTr("Squash"), value: "squash" }]
            source: effect.kind
            onChosen: (value) => root.animation.setEvent(value, root.event.amount)
            Accessible.name: qsTr("Kind of effect")
        }
        ValueSlider {
            Layout.fillWidth: true
            label: effect.kind === "jump" || effect.kind === "squash" ? qsTr("Strength") : qsTr("Amount")
            labelWidth: 58
            from: effect.range[0]
            to: effect.range[1]
            stepSize: effect.range[2]
            decimals: effect.kind === "squash" ? 1 : 0
            source: root.event?.amount ?? 1
            onMoved: (value) => root.animation.setEvent(effect.kind, value)
            onFinished: root.animation.endGesture()
        }
        Divider { }
    }

    // The part
    RowLayout {
        Layout.fillWidth: true
        spacing: 4
        Choice {
            Layout.fillWidth: true
            model: [{ label: qsTr("Choose a part"), value: "" }].concat(root.editor.parts.map(part => ({ label: part.label, value: part.part })))
            source: root.editor.selected
            onChosen: (value) => root.editor.selected = value
            Accessible.name: qsTr("Part")
        }
        IconButton { iconName: "key"; hint: qsTr("Hold this pose with keys (K)"); enabled: root.editor.selected && root.animation.clip; onClicked: root.animation.keyPart() }
    }
    TextLabel {
        visible: !root.editor.selected
        Layout.fillWidth: true
        text: qsTr("Click a part of the Bud to pose it at the playhead.")
        color: Theme.secondary
        wrapMode: Text.WordWrap
    }
    ColumnLayout {
        visible: root.editor.selected
        enabled: root.animation.clip
        Layout.fillWidth: true
        spacing: 3
        Repeater {
            model: root.animation.controls
            RowLayout {
                id: control
                required property var modelData
                readonly property int keyed: root.animation.keyed[modelData.track] ?? 0
                Layout.fillWidth: true
                spacing: 2
                IconButton {
                    Layout.leftMargin: -7
                    implicitWidth: 26
                    implicitHeight: 26
                    iconSize: 15
                    iconName: control.keyed === 2 ? "keyset" : "key"
                    colour: control.keyed ? Theme.accentText : Qt.alpha(Theme.secondary, 0.8)
                    hint: control.keyed === 2 ? qsTr("Remove the key here") : qsTr("Add a key here")
                    onClicked: root.animation.toggleKey(control.modelData.track)
                }
                ValueSlider {
                    Layout.fillWidth: true
                    spacing: 6
                    label: control.modelData.label
                    labelWidth: 66
                    valueWidth: 42
                    from: control.modelData.from
                    to: control.modelData.to
                    stepSize: control.modelData.step
                    displayFactor: control.modelData.factor
                    decimals: control.modelData.decimals
                    suffix: control.modelData.suffix
                    source: root.animation.values[control.modelData.track] ?? 0
                    onMoved: (value) => root.animation.setValue(control.modelData.track, value)
                    onFinished: root.animation.endGesture()
                }
            }
        }
    }
}
