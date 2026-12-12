import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import DeskBud.Backend

// Every animation of the open Bud.
ColumnLayout {
    id: root

    readonly property var animation: Studio.animation

    spacing: 0
    RowLayout {
        Layout.fillWidth: true
        Layout.margins: 12
        Layout.leftMargin: 18
        TextLabel { text: qsTr("Animations"); font.weight: Font.DemiBold; Layout.fillWidth: true }
        IconButton { iconName: "workshop"; hint: qsTr("Get more in the Workshop"); onClicked: Nav.open("workshop") }
        ActionButton { text: qsTr("New"); iconName: "spawn"; onClicked: Nav.animationNameRequested("") }
    }
    Flickable {
        id: list
        Layout.fillWidth: true
        Layout.fillHeight: true
        contentHeight: column.implicitHeight + 10
        boundsBehavior: Flickable.StopAtBounds
        clip: true
        ScrollBar.vertical: ThinScrollBar { }

        Column {
            id: column
            x: 10
            width: list.width - 20
            Repeater {
                model: root.animation.clips
                Loader {
                    id: entry
                    required property var modelData
                    width: column.width
                    sourceComponent: modelData.heading ? heading : clip
                    Component {
                        id: heading
                        TextLabel { topPadding: 10; bottomPadding: 4; leftPadding: 8; text: entry.modelData.heading; color: Theme.secondary; font.pixelSize: Theme.caption; font.weight: Font.Medium }
                    }
                    Component {
                        id: clip
                        AbstractButton {
                            id: button
                            readonly property bool chosen: root.animation.clip === entry.modelData.clip
                            implicitHeight: 34
                            hoverEnabled: true
                            Accessible.name: entry.modelData.label
                            onClicked: root.animation.clip = entry.modelData.clip
                            onDoubleClicked: root.animation.playing = true
                            background: Rectangle { radius: 8; color: button.chosen ? Theme.accentSoft : button.hovered ? Theme.hover : "transparent"; FocusRing { control: button } }
                            contentItem: RowLayout {
                                spacing: 6
                                TextLabel { Layout.leftMargin: 8; text: entry.modelData.label; color: button.chosen ? Theme.accentText : Theme.text }
                                TextLabel { Layout.fillWidth: true; text: entry.modelData.note === entry.modelData.label ? "" : entry.modelData.note; color: Theme.secondary; font.pixelSize: Theme.caption }
                                Icon { visible: entry.modelData.loop; name: "repeat"; size: 14 }
                                TextLabel { Layout.rightMargin: 8; text: qsTr("%1 s").arg(entry.modelData.duration.toFixed(1)); color: Theme.secondary; font.pixelSize: Theme.caption; font.features: { "tnum": 1 } }
                            }
                        }
                    }
                }
            }
        }
    }
}
