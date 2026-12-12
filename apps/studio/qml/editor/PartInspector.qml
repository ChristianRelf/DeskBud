import QtQuick
import QtQuick.Layouts
import DeskBud.Backend

// Position, size and colours of the selected part.
ColumnLayout {
    id: root

    readonly property var editor: Studio.editor
    readonly property var part: editor.part

    component PartSlider: ValueSlider {
        required property string key
        Layout.fillWidth: true
        labelWidth: 58
        source: root.part[key] ?? 0
        onMoved: (value) => root.editor.setPartValue(key, value)
        onFinished: root.editor.endGesture()
    }
    component Scale: PartSlider {
        source: Math.abs(root.part[key] ?? 1)
        from: 0.2
        to: 3
        stepSize: 0.01
        displayFactor: 100
        suffix: "%"
    }
    // Follows a shared colour, or has one of its own.
    component PartColour: RowLayout {
        id: row
        required property string target
        property string label
        readonly property string colourSource: root.part[target + "Source"] ?? ""
        Layout.fillWidth: true
        visible: colourSource
        spacing: 4
        TextLabel { text: row.label; color: Theme.secondary; Layout.preferredWidth: 58; Layout.rightMargin: 6 }
        Repeater {
            model: root.editor.palette
            Swatch {
                required property var modelData
                implicitWidth: 26
                implicitHeight: 26
                colour: root.editor.paletteColours[modelData.name] ?? "#ffffff"
                hint: modelData.label
                current: row.colourSource === "$" + modelData.name
                onClicked: { root.editor.setPartColour(row.target, "$" + modelData.name); root.editor.endGesture() }
            }
        }
        Item { Layout.fillWidth: true }
        Swatch {
            colour: root.part[row.target] || "#ffffff"
            hint: qsTr("Its own colour")
            current: row.colourSource.startsWith("#")
            onClicked: { picker.target = row.target; picker.openAt(this, colour) }
        }
    }

    spacing: 7
    RowLayout {
        Layout.fillWidth: true
        spacing: 2
        TextLabel { text: root.part.label ?? ""; font.weight: Font.DemiBold; Layout.fillWidth: true }
        IconButton { id: precise; checkable: true; active: checked; iconName: "settings"; hint: qsTr("Exact position and shape") }
        IconButton { iconName: "backward"; hint: qsTr("Send back"); onClicked: root.editor.reorderPart(-1) }
        IconButton { iconName: "forward"; hint: qsTr("Bring forward"); onClicked: root.editor.reorderPart(1) }
        IconButton { iconName: "trash"; hint: qsTr("Remove"); visible: root.part.removable === true; onClicked: root.editor.removePart() }
    }
    Scale { key: "size"; label: qsTr("Size") }
    PartSlider { key: "rotation"; label: qsTr("Turn"); from: -180; to: 180; stepSize: 1; suffix: "°" }
    PartSlider { key: "opacity"; label: qsTr("Opacity"); stepSize: 0.01; displayFactor: 100; suffix: "%" }
    Reveal {
        open: precise.checked
        spacing: 7
        PartSlider { key: "x"; label: qsTr("Across"); from: -80; to: 80; stepSize: 0.5; decimals: 1 }
        PartSlider { key: "y"; label: qsTr("Down"); from: -120; to: 40; stepSize: 0.5; decimals: 1 }
        Scale { key: "width"; label: qsTr("Width") }
        Scale { key: "height"; label: qsTr("Height") }
    }
    PartColour { target: "fill"; label: qsTr("Fill") }
    PartColour { target: "stroke"; label: qsTr("Outline") }

    ColourPicker {
        id: picker
        property string target
        onPicked: (colour) => root.editor.setPartColour(target, colour.toString())
        onFinished: root.editor.endGesture()
    }
}
