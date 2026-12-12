import QtQuick
import QtQuick.Controls.Basic

Button {
    id: button

    enum Kind { Secondary, Primary, Ghost, Danger }
    property int kind: ActionButton.Secondary
    property string iconName
    readonly property color contentColour: kind === ActionButton.Primary ? Theme.onAccent : kind === ActionButton.Danger ? Theme.error : Theme.text

    implicitHeight: Theme.controlHeight
    leftPadding: iconName ? 10 : 14
    rightPadding: 14
    topPadding: 0
    bottomPadding: 0
    opacity: enabled ? 1 : 0.42
    hoverEnabled: true

    contentItem: Item {
        implicitWidth: row.implicitWidth
        Row {
            id: row
            anchors.centerIn: parent
            spacing: 7
            Icon {
                visible: button.iconName
                anchors.verticalCenter: parent.verticalCenter
                name: button.iconName
                size: 16
                colour: button.contentColour
            }
            Label { text: button.text; color: button.contentColour; font.weight: Font.Medium }
        }
    }
    background: Rectangle {
        radius: Theme.radius
        color: button.kind === ActionButton.Primary ? (button.hovered ? Theme.accentHover : Theme.accent)
             : button.kind === ActionButton.Ghost ? "transparent" : Theme.elevated
        border.width: button.kind === ActionButton.Secondary || button.kind === ActionButton.Danger ? 1 : 0
        border.color: Theme.border
        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: button.down ? Theme.pressed : button.hovered && button.kind !== ActionButton.Primary ? Theme.hover : "transparent"
        }
        FocusRing { control: button }
    }
    scale: down ? 0.98 : 1
    Behavior on scale { NumberAnimation { duration: 70 } }
}
