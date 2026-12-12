import QtQuick
import QtQuick.Layouts

// A brief message at the bottom of the window, optionally with one action.
Rectangle {
    id: root

    property string title
    property string message
    property string actionText
    property var action: null
    property bool isProblem: false

    function show(title, message, options) {
        root.title = title
        root.message = message || ""
        root.actionText = options?.actionText ?? ""
        root.action = options?.action ?? null
        root.isProblem = options?.problem ?? false
        shown = true
        timer.interval = isProblem ? 9000 : 4500
        timer.restart()
    }

    property bool shown: false

    width: Math.min(460, parent.width - 60)
    implicitHeight: row.implicitHeight + 24
    anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: shown ? 22 : 6 }
    radius: 14
    color: Theme.elevated
    border.color: isProblem ? Qt.alpha(Theme.error, 0.5) : Theme.border
    opacity: shown ? 1 : 0
    visible: opacity > 0
    Behavior on opacity { NumberAnimation { duration: Theme.quick } }
    Behavior on anchors.bottomMargin { NumberAnimation { duration: Theme.soft; easing.type: Easing.OutCubic } }
    Accessible.role: Accessible.AlertMessage
    Accessible.name: title + ". " + message

    Timer { id: timer; running: false; onTriggered: if (over.hovered) restart(); else root.shown = false }
    HoverHandler { id: over }

    RowLayout {
        id: row
        anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter; leftMargin: 14; rightMargin: 8 }
        spacing: 11
        Icon { size: 24; name: root.isProblem ? "warning" : "check"; colour: root.isProblem ? Theme.error : Theme.success }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2
            TextLabel { text: root.title; font.weight: Font.Medium; Layout.fillWidth: true; wrapMode: Text.WrapAtWordBoundaryOrAnywhere }
            TextLabel { visible: root.message; text: root.message; color: Theme.secondary; font.pixelSize: Theme.small; Layout.fillWidth: true; wrapMode: Text.WrapAtWordBoundaryOrAnywhere; maximumLineCount: 5 }
        }
        ActionButton {
            visible: root.actionText
            text: root.actionText
            kind: ActionButton.Ghost
            onClicked: { root.shown = false; if (root.action) root.action() }
        }
        IconButton { iconName: "close"; hint: qsTr("Dismiss"); iconSize: 18; onClicked: root.shown = false }
    }
}
