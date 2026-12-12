import QtQuick
import QtQuick.Layouts
import DeskBud.Backend

TabPage {
    id: root

    readonly property var editor: Studio.editor

    component Amount: ColumnLayout {
        id: amount
        required property string key
        property string label
        property real from
        property real to
        property bool inverted: false // Less damping means more wobble.
        property string low
        property string high
        readonly property real share: ((root.editor.physics[key] ?? from) - from) / (to - from)
        Layout.fillWidth: true
        spacing: 2
        TextLabel { text: amount.label; Layout.fillWidth: true }
        ValueSlider {
            Layout.fillWidth: true
            source: 100 * (amount.inverted ? 1 - amount.share : amount.share)
            to: 100
            stepSize: 1
            valueWidth: 28
            onMoved: (position) => {
                const share = (amount.inverted ? 100 - position : position) / 100
                root.editor.setPhysics(amount.key, Number((amount.from + share * (amount.to - amount.from)).toPrecision(4)))
            }
            onFinished: root.editor.endGesture()
        }
        RowLayout {
            Layout.rightMargin: 38
            TextLabel { text: amount.low; color: Theme.secondary; font.pixelSize: Theme.caption; Layout.fillWidth: true }
            TextLabel { text: amount.high; color: Theme.secondary; font.pixelSize: Theme.caption }
        }
    }

    spacing: 18
    TextLabel {
        Layout.fillWidth: true
        text: qsTr("Drag and throw the preview to feel each change.")
        color: Theme.secondary
        wrapMode: Text.WordWrap
    }
    Amount { key: "gravity"; label: qsTr("Weight"); from: 400; to: 5000; low: qsTr("Floaty"); high: qsTr("Heavy") }
    Amount { key: "bounciness"; label: qsTr("Bounce"); from: 0; to: 0.9; low: qsTr("Lands flat"); high: qsTr("Like a ball") }
    Amount { key: "impactSquash"; label: qsTr("Squish"); from: 0; to: 0.014; low: qsTr("Firm"); high: qsTr("Very soft") }
    Amount { key: "jellyDamping"; label: qsTr("Wobble"); from: 0.06; to: 0.9; inverted: true; low: qsTr("Settles at once"); high: qsTr("Keeps wobbling") }
    Amount { key: "jellyFrequency"; label: qsTr("Wobble speed"); from: 1; to: 7; low: qsTr("Slow"); high: qsTr("Quick") }
    Amount { key: "airResistance"; label: qsTr("Air resistance"); from: 0; to: 3; low: qsTr("Flies far"); high: qsTr("Slows down") }
    Amount { key: "friction"; label: qsTr("Grip"); from: 0.5; to: 25; low: qsTr("Slides"); high: qsTr("Stops") }
}
