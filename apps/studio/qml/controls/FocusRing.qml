import QtQuick

// Shown around the control that has keyboard focus.
Rectangle {
    property Item control: parent

    anchors.fill: control
    anchors.margins: -3
    radius: Theme.radius + 3
    color: "transparent"
    border.width: 2
    border.color: Qt.alpha(Theme.accent, 0.75)
    visible: control && control.visualFocus === true
}
