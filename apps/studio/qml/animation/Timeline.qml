import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import DeskBud.Backend

// Playback controls above the keys of the open animation.
Rectangle {
    id: root

    readonly property var animation: Studio.animation
    readonly property int headerWidth: width < 700 ? 130 : 184
    readonly property int frame: Math.round(animation.time / animation.frameLength)

    radius: Theme.radiusLarge
    color: Theme.panel
    border.color: Theme.border
    clip: true

    component Small: IconButton { implicitWidth: 32; implicitHeight: 32; iconSize: 20 }

    ColumnLayout {
        anchors { fill: parent; margins: 1 }
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 6
            spacing: 1
            Small { iconName: "previouskey"; hint: qsTr("Previous key"); onClicked: root.animation.jumpToKey(-1) }
            Small { iconName: "stepback"; hint: qsTr("One frame back (,)"); onClicked: root.animation.step(-1) }
            Small { iconName: root.animation.playing ? "pause" : "resume"; active: root.animation.playing; hint: root.animation.playing ? qsTr("Pause (Space)") : qsTr("Play (Space)"); onClicked: root.animation.playing = !root.animation.playing }
            Small { iconName: "stepforward"; hint: qsTr("One frame forward (.)"); onClicked: root.animation.step(1) }
            Small { iconName: "nextkey"; hint: qsTr("Next key"); onClicked: root.animation.jumpToKey(1) }
            TextLabel {
                Layout.leftMargin: 8
                text: qsTr("%1 · %2 s").arg(root.frame).arg(root.animation.time.toFixed(2))
                font.features: { "tnum": 1 }
                color: Theme.secondary
            }
            Item { Layout.fillWidth: true }
            Small { iconName: "autokey"; active: root.animation.autoKey; hint: active ? qsTr("Every change adds a key here") : qsTr("Changes move the whole animation of a part"); onClicked: root.animation.autoKey = !active }
            Small { iconName: "repeat"; active: root.animation.repeat; hint: qsTr("Play over and over"); onClicked: root.animation.repeat = !active }
            Choice {
                implicitWidth: 78
                implicitHeight: 32
                model: [0.25, 0.5, 1, 2].map(speed => ({ label: speed + "×", value: speed }))
                source: root.animation.speed
                onChosen: (value) => root.animation.speed = value
                Accessible.name: qsTr("Playback speed")
            }
            Small { Layout.leftMargin: 4; iconName: "zoomout"; hint: qsTr("Zoom out"); onClicked: sheet.zoom(1 / 1.4, sheet.xOf(root.animation.time)) }
            Small { iconName: "zoomin"; hint: qsTr("Zoom in (Ctrl and wheel)"); onClicked: sheet.zoom(1.4, sheet.xOf(root.animation.time)) }
            Small { iconName: "focus"; hint: qsTr("Fit everything"); onClicked: sheet.pixelsPerSecond = 0 }
        }
        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.border }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            // Names
            Item {
                id: names
                width: root.headerWidth
                height: parent.height
                clip: true

                component Name: Item {
                    id: name
                    default property alias content: line.data
                    property color background: "transparent"
                    width: names.width
                    height: sheet.rowHeight
                    Rectangle { anchors { fill: parent; leftMargin: 5; rightMargin: 3 } radius: 6; color: name.background }
                    RowLayout { id: line; anchors { fill: parent; leftMargin: 12; rightMargin: 4 } spacing: 4 }
                }
                Column {
                    y: sheet.rulerHeight
                    Name { TextLabel { text: qsTr("All keys"); font.pixelSize: Theme.small; font.weight: Font.Medium; Layout.fillWidth: true } }
                    Name {
                        TextLabel { text: qsTr("Effects"); font.pixelSize: Theme.small; font.weight: Font.Medium; Layout.fillWidth: true }
                        IconButton {
                            implicitWidth: 24
                            implicitHeight: 24
                            iconSize: 17
                            iconName: "spawn"
                            hint: qsTr("Add an effect here")
                            enabled: root.animation.clip
                            onClicked: kinds.popup(this, 0, -kinds.height)
                            ActionMenu {
                                id: kinds
                                ActionItem { text: qsTr("Hearts"); iconName: "heart"; onTriggered: root.animation.addEvent("hearts") }
                                ActionItem { text: qsTr("Stars"); iconName: "sparkle"; onTriggered: root.animation.addEvent("stars") }
                                ActionItem { text: qsTr("Dust"); iconName: "movement"; onTriggered: root.animation.addEvent("dust") }
                                ActionItem { text: qsTr("Jump"); iconName: "spawn"; onTriggered: root.animation.addEvent("jump") }
                                ActionItem { text: qsTr("Squash"); iconName: "gravity"; onTriggered: root.animation.addEvent("squash") }
                            }
                        }
                    }
                }
                Flickable {
                    id: rows
                    y: sheet.rulerHeight + 2 * sheet.rowHeight
                    width: parent.width
                    height: parent.height - y
                    contentHeight: column.implicitHeight + 8
                    boundsBehavior: Flickable.StopAtBounds
                    clip: true
                    function scroll(pixels) { contentY = Math.max(0, Math.min(contentY + pixels, contentHeight - height)) }
                    Column {
                        id: column
                        Repeater {
                            model: root.animation.rows
                            Name {
                                id: row
                                required property var modelData
                                readonly property bool chosen: modelData.part === Studio.editor.selected
                                background: chosen ? Theme.accentSoft : near.hovered ? Theme.hover : "transparent"
                                HoverHandler { id: near }
                                TapHandler { onTapped: { Studio.editor.selected = row.modelData.part; Nav.animationTab = "pose" } }
                                TextLabel { text: row.modelData.label + " · " + row.modelData.property; font.pixelSize: Theme.small; color: row.chosen ? Theme.accentText : Theme.secondary; Layout.fillWidth: true }
                                IconButton { visible: near.hovered; implicitWidth: 24; implicitHeight: 24; iconSize: 15; iconName: "close"; hint: qsTr("Remove this movement"); onClicked: root.animation.removeTrack(row.modelData.track) }
                            }
                        }
                    }
                }
            }
            Rectangle { x: root.headerWidth; width: 1; height: parent.height; color: Theme.border }

            // Keys
            KeyframeSheet {
                id: sheet
                anchors { fill: parent; leftMargin: root.headerWidth + 1 }
                editor: root.animation
                contentY: rows.contentY
                textColour: Theme.secondary
                lineColour: Theme.border
                keyColour: Theme.dark ? "#c9cbd4" : "#7a7d89"
                accent: Theme.accent
                eventColour: Theme.warning
                onRowsScrolled: (pixels) => rows.scroll(pixels)
                Accessible.name: qsTr("Timeline")

                ThinScrollBar {
                    orientation: Qt.Horizontal
                    anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
                    size: sheet.width / sheet.contentWidth
                    position: sheet.contentX / sheet.contentWidth
                    onPositionChanged: if (pressed) sheet.contentX = position * sheet.contentWidth
                }
                ThinScrollBar {
                    orientation: Qt.Vertical
                    anchors { top: parent.top; topMargin: sheet.rulerHeight + 2 * sheet.rowHeight; right: parent.right; bottom: parent.bottom }
                    size: rows.height / Math.max(1, rows.contentHeight)
                    position: rows.contentY / Math.max(1, rows.contentHeight)
                    onPositionChanged: if (pressed) rows.contentY = position * rows.contentHeight
                }
                // The playhead
                Item {
                    x: sheet.margin + root.animation.time * sheet.actualScale - sheet.contentX
                    height: parent.height
                    visible: root.animation.clip && x >= -6 && x <= sheet.width + 6
                    Rectangle { x: -0.75; y: sheet.rulerHeight - 8; width: 1.5; height: parent.height; color: Theme.accent }
                    Rectangle { x: -5; y: sheet.rulerHeight - 12; width: 10; height: 10; radius: 3; color: Theme.accent }
                }
                TextLabel {
                    visible: root.animation.clip && root.animation.rows.length === 0
                    anchors.centerIn: parent
                    anchors.verticalCenterOffset: 40
                    width: parent.width - 30
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: qsTr("Move the playhead, then drag a part of the Bud. Keys appear here.")
                    color: Theme.secondary
                }
            }
        }
    }
}
