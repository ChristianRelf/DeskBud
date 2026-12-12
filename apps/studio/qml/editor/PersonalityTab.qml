import QtQuick
import QtQuick.Layouts
import DeskBud.Backend

TabPage {
    id: root

    readonly property var editor: Studio.editor

    readonly property var names: [
        ["energy", qsTr("Energy")], ["playfulness", qsTr("Playfulness")], ["curiosity", qsTr("Curiosity")], ["affection", qsTr("Affection")],
        ["sociability", qsTr("Sociability")], ["clinginess", qsTr("Clinginess")], ["confidence", qsTr("Confidence")], ["mischief", qsTr("Mischief")],
        ["clumsiness", qsTr("Clumsiness")], ["laziness", qsTr("Laziness")], ["irritability", qsTr("Irritability")], ["independence", qsTr("Independence")]
    ]

    component Permission: SettingRow {
        id: permission
        required property string key
        Toggle { checked: root.editor.interaction[permission.key] === true; onToggled: root.editor.setInteraction(permission.key, checked); Accessible.name: permission.title }
    }

    RowLayout {
        SectionTitle { text: qsTr("Start from"); Layout.topMargin: 0 }
        IconButton { iconName: "dice"; hint: qsTr("Random personality"); onClicked: root.editor.applyTraits(Ideas.randomTraits()) }
    }
    GridLayout {
        Layout.fillWidth: true
        columns: 3
        columnSpacing: 6
        rowSpacing: 6
        Repeater {
            model: Ideas.personalities
            ActionButton {
                required property var modelData
                Layout.fillWidth: true
                Layout.preferredWidth: 10
                text: modelData.label
                onClicked: root.editor.applyTraits(modelData.traits)
            }
        }
    }
    SectionTitle { text: qsTr("Traits"); Layout.topMargin: 12 }
    Repeater {
        model: root.names
        ValueSlider {
            required property var modelData
            Layout.fillWidth: true
            Layout.preferredHeight: 22
            label: modelData[1]
            valueWidth: 26
            source: root.editor.traits[modelData[0]] ?? 50
            to: 100
            stepSize: 1
            onMoved: (value) => root.editor.setTrait(modelData[0], value)
            onFinished: root.editor.endGesture()
        }
    }
    SectionTitle { text: qsTr("When you interact"); Layout.topMargin: 12 }
    Permission { key: "draggable"; title: qsTr("Can be picked up") }
    Permission { key: "pettable"; title: qsTr("Enjoys being stroked") }
    Permission { key: "pokeable"; title: qsTr("Reacts to being poked") }
    SettingRow {
        title: qsTr("Double-click")
        Choice {
            model: [{ label: qsTr("Nothing"), value: "" }].concat(root.editor.actions.map(a => ({ label: a.label, value: a.slot })))
            source: root.editor.interaction.doubleClick ?? ""
            onChosen: (value) => root.editor.setInteraction("doubleClick", value)
        }
    }
}
