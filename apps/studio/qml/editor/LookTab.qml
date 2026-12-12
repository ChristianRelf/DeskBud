import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import DeskBud.Backend

TabPage {
    id: root

    readonly property var editor: Studio.editor
    readonly property var colours: editor.paletteColours
    property string picking

    RowLayout {
        SectionTitle { text: qsTr("Colour themes"); Layout.topMargin: 0 }
        IconButton { iconName: "dice"; hint: qsTr("Random colours"); onClicked: root.editor.applyPalette(Ideas.randomPalette()) }
    }
    GridLayout {
        columns: Math.max(5, Math.floor(width / 64))
        columnSpacing: 6
        rowSpacing: 6
        Layout.fillWidth: true
        Repeater {
            model: Ideas.palettes
            AbstractButton {
                id: idea
                required property var modelData
                readonly property bool current: ["body", "cheeks", "eyes", "mouth"].every(k => root.colours[k] !== undefined && Qt.colorEqual(root.colours[k], modelData[k]))
                Layout.fillWidth: true
                Layout.preferredWidth: 10
                implicitHeight: 60
                hoverEnabled: true
                Accessible.name: modelData.label
                onClicked: root.editor.applyPalette({ body: modelData.body, cheeks: modelData.cheeks, eyes: modelData.eyes, mouth: modelData.mouth })
                background: Rectangle {
                    radius: Theme.radius
                    color: idea.hovered ? Theme.hover : "transparent"
                    border.width: idea.current ? 1.5 : 0
                    border.color: Theme.accentText
                    Behavior on color { ColorAnimation { duration: Theme.quick } }
                    FocusRing { control: idea }
                }
                contentItem: Item {
                    Rectangle {
                        anchors { horizontalCenter: parent.horizontalCenter; top: parent.top; topMargin: 6 }
                        width: 34
                        height: 30
                        radius: 14
                        color: idea.modelData.body
                        border.color: Qt.darker(idea.modelData.body, 1.2)
                        scale: idea.down ? 0.92 : idea.hovered ? 1.1 : 1
                        Behavior on scale { NumberAnimation { duration: Theme.soft; easing.type: Easing.OutBack } }
                        Repeater { model: 2; Rectangle { required property int index; x: index ? 21 : 9; y: 10; width: 4; height: 6; radius: 2; color: idea.modelData.eyes } }
                        Repeater { model: 2; Rectangle { required property int index; x: index ? 25 : 4; y: 17; width: 5; height: 3; radius: 1.5; color: idea.modelData.cheeks } }
                    }
                    TextLabel { anchors { bottom: parent.bottom; bottomMargin: 4; horizontalCenter: parent.horizontalCenter } text: idea.modelData.label; font.pixelSize: 10; color: Theme.secondary }
                }
            }
        }
    }

    SectionTitle { text: qsTr("Colours"); Layout.topMargin: 14 }
    TextLabel {
        visible: root.editor.palette.length === 0
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        color: Theme.secondary
        text: qsTr("This Bud has no shared colours. You can still colour each part under Parts.")
    }
    Repeater {
        model: root.editor.palette
        RowLayout {
            id: row
            required property var modelData
            Layout.fillWidth: true
            TextLabel { text: row.modelData.label; Layout.fillWidth: true }
            Swatch {
                implicitWidth: 44
                implicitHeight: 32
                colour: root.colours[row.modelData.name] ?? "#ffffff"
                hint: qsTr("Change %1").arg(row.modelData.label.toLowerCase())
                onClicked: { root.picking = row.modelData.name; picker.openAt(this, colour) }
            }
        }
    }
    ColourPicker {
        id: picker
        onPicked: (colour) => root.editor.setPaletteColour(root.picking, colour)
        onFinished: root.editor.endGesture()
    }
}
