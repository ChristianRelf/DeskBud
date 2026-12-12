import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import DeskBud.Backend

ColumnLayout {
    id: root

    readonly property var editor: Studio.editor

    spacing: 0
    RowLayout {
        Layout.fillWidth: true
        Layout.margins: 12
        Layout.leftMargin: 18
        TextLabel { text: qsTr("Parts"); font.weight: Font.DemiBold; Layout.fillWidth: true }
        IconButton {
            iconName: "mirror"
            hint: root.editor.symmetric ? qsTr("Left and right change together") : qsTr("Left and right change separately")
            active: root.editor.symmetric
            onClicked: root.editor.symmetric = !root.editor.symmetric
        }
        ActionButton { text: qsTr("Add"); iconName: "spawn"; onClicked: gallery.open() }
    }

    ListView {
        id: list
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.minimumHeight: 90
        Layout.leftMargin: 10
        Layout.rightMargin: 4
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ThinScrollBar { }

        // Assigned rather than bound, so that an edit does not scroll the list back to the top.
        function refresh() {
            const kept = contentY
            model = root.editor.parts
            forceLayout()
            contentY = Math.max(0, Math.min(kept, contentHeight - height))
        }
        function reveal() {
            const row = root.editor.parts.findIndex(p => p.part === root.editor.selected)
            if (row >= 0) positionViewAtIndex(row, ListView.Contain)
        }
        Component.onCompleted: { refresh(); reveal() }
        onHeightChanged: Qt.callLater(reveal)
        Connections {
            target: root.editor
            function onPartsChanged() { list.refresh() }
            function onSelectionChanged() { Qt.callLater(list.reveal) }
        }

        delegate: ItemDelegate {
            id: entry
            required property var modelData
            readonly property bool chosen: modelData.part === root.editor.selected
            readonly property bool partnered: modelData.part === root.editor.partner
            width: ListView.view.width - 8
            height: 32
            padding: 0
            onClicked: root.editor.selected = modelData.part
            background: Rectangle { radius: 8; color: entry.chosen ? Theme.accentSoft : entry.partnered ? Qt.alpha(Theme.accent, 0.08) : entry.hovered ? Theme.hover : "transparent" }
            contentItem: Item {
                TextLabel {
                    x: 10 + entry.modelData.depth * 14
                    width: parent.width - x - 34
                    anchors.verticalCenter: parent.verticalCenter
                    text: entry.modelData.label
                    opacity: entry.modelData.hidden ? 0.45 : 1
                    color: entry.chosen ? Theme.accentText : Theme.text
                }
                IconButton {
                    anchors { right: parent.right; rightMargin: 2; verticalCenter: parent.verticalCenter }
                    width: 28
                    height: 28
                    iconSize: 19
                    visible: entry.hovered || hovered || entry.modelData.hidden
                    iconName: entry.modelData.hidden ? "hide" : "show"
                    hint: entry.modelData.hidden ? qsTr("Show") : qsTr("Hide")
                    onClicked: root.editor.setPartHidden(entry.modelData.part, !entry.modelData.hidden)
                }
            }
        }
    }

    Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.border; visible: root.editor.selected }
    PartInspector {
        visible: root.editor.selected
        Layout.fillWidth: true
        Layout.margins: 16
        Layout.topMargin: 12
    }

    Popup {
        id: gallery
        parent: root
        x: 10
        y: 50
        width: root.width - 20
        padding: 10
        focus: true
        background: Rectangle { radius: Theme.radiusLarge; color: Theme.elevated; border.color: Theme.border }
        transformOrigin: Popup.TopRight
        enter: Transition {
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.quick }
            NumberAnimation { property: "scale"; from: 0.92; to: 1; duration: Theme.soft; easing.type: Easing.OutBack }
        }
        exit: Transition { NumberAnimation { property: "opacity"; to: 0; duration: Theme.quick } }
        contentItem: GridLayout {
            columns: 4
            columnSpacing: 4
            rowSpacing: 4
            Repeater {
                model: root.editor.partTemplates
                AbstractButton {
                    id: template
                    required property var modelData
                    Layout.fillWidth: true
                    Layout.preferredWidth: 10
                    implicitHeight: 80
                    hoverEnabled: true
                    Accessible.name: modelData.label
                    onClicked: { root.editor.addPart(modelData.id); gallery.close() }
                    background: Rectangle { radius: Theme.radius; color: template.hovered ? Theme.hover : "transparent"; FocusRing { control: template } }
                    contentItem: Item {
                        PartCanvas { y: 4; width: parent.width; height: 52; scale: template.hovered ? 1.12 : 1; Behavior on scale { NumberAnimation { duration: Theme.soft; easing.type: Easing.OutBack } } character: template.modelData.character; fitArtwork: true }
                        TextLabel { y: 59; width: parent.width; horizontalAlignment: Text.AlignHCenter; text: template.modelData.label; font.pixelSize: Theme.caption; color: Theme.secondary }
                    }
                }
            }
        }
    }
}
