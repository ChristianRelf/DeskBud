import QtQuick
import QtQuick.Controls.Basic

// A drop-down for a model of { label, value } objects.
ComboBox {
    id: control

    property var source

    signal chosen(var value)

    implicitWidth: 160
    implicitHeight: Theme.controlHeight
    textRole: "label"
    valueRole: "value"
    currentIndex: model.findIndex(option => option.value === source)
    opacity: enabled ? 1 : 0.4
    onActivated: chosen(currentValue)

    contentItem: TextLabel { leftPadding: 10; rightPadding: 26; text: control.displayText }
    indicator: Icon { name: "down"; size: 16; x: control.width - 24; y: (control.height - height) / 2 }
    background: Rectangle {
        radius: Theme.radius
        color: control.hovered ? Qt.tint(Theme.elevated, Theme.hover) : Theme.elevated
        border.color: Theme.border
        FocusRing { control: control }
    }
    delegate: ItemDelegate {
        id: option
        required property var modelData
        required property int index
        width: ListView.view ? ListView.view.width : 0
        height: 30
        padding: 0
        highlighted: control.highlightedIndex === index
        contentItem: Item {
            TextLabel { x: 10; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 36; text: option.modelData.label }
            Icon { name: "check"; size: 14; colour: Theme.accentText; visible: control.currentIndex === option.index; anchors { right: parent.right; rightMargin: 9; verticalCenter: parent.verticalCenter } }
        }
        background: Rectangle { radius: 6; color: option.highlighted ? Theme.hover : "transparent" }
    }
    popup: Popup {
        y: control.height + 4
        width: control.width
        implicitHeight: Math.min(contentItem.implicitHeight + 8, 320)
        padding: 4
        contentItem: ListView { clip: true; implicitHeight: contentHeight; model: control.popup.visible ? control.delegateModel : null; currentIndex: control.highlightedIndex }
        background: Rectangle { radius: Theme.radius; color: Theme.elevated; border.color: Theme.border }
    }
}
