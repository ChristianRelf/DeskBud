import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// A short question in the middle of the window. `choices` are ActionButton properties plus an `act` function.
Popup {
    id: root

    property string title
    property string message
    property var choices: []
    default property alias content: slot.data

    function ask(title, message, choices) {
        root.title = title
        root.message = message
        root.choices = choices
        open()
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: 400
    padding: 22
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape
    background: Rectangle { radius: 14; color: Theme.panel; border.color: Theme.border }
    Overlay.modal: Rectangle { color: Qt.rgba(0, 0, 0, Theme.dark ? 0.5 : 0.28) }
    enter: Transition {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 110 }
        NumberAnimation { property: "scale"; from: 0.97; to: 1; duration: 130; easing.type: Easing.OutCubic }
    }
    exit: Transition { NumberAnimation { property: "opacity"; to: 0; duration: 80 } }

    contentItem: ColumnLayout {
        spacing: 8
        Label { text: root.title; font.pixelSize: 16; font.weight: Font.DemiBold; Layout.fillWidth: true; wrapMode: Text.WordWrap }
        Label { visible: root.message; text: root.message; color: Theme.secondary; Layout.fillWidth: true; wrapMode: Text.WordWrap; lineHeight: 1.25 }
        ColumnLayout { id: slot; Layout.fillWidth: true; Layout.topMargin: children.length ? 8 : 0 }
        RowLayout {
            Layout.topMargin: 12
            Layout.alignment: Qt.AlignRight
            spacing: 8
            Repeater {
                model: root.choices
                ActionButton {
                    required property var modelData
                    text: modelData.text
                    kind: modelData.kind ?? ActionButton.Secondary
                    enabled: modelData.ready ? modelData.ready() : true
                    onClicked: {
                        root.close()
                        if (modelData.act) modelData.act()
                    }
                }
            }
        }
    }
}
