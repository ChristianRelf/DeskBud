import QtQuick
import QtQuick.Controls.Basic

TextField {
    id: field

    // Follows `source` until the user starts typing, then reports once they are done.
    property string source
    signal committed(string text)

    implicitHeight: Theme.controlHeight
    leftPadding: 10
    rightPadding: 10
    topPadding: 0
    bottomPadding: 0
    verticalAlignment: TextInput.AlignVCenter
    color: Theme.text
    placeholderTextColor: Qt.alpha(Theme.secondary, 0.7)
    selectionColor: Theme.accent
    selectedTextColor: Theme.onAccent
    selectByMouse: true
    maximumLength: 80

    Binding on text { value: field.source; when: !field.activeFocus; restoreMode: Binding.RestoreNone }
    onEditingFinished: if (text !== source) committed(text)

    background: Rectangle {
        radius: Theme.radius
        color: Theme.field
        border.color: field.activeFocus ? Theme.accent : Theme.border
        border.width: field.activeFocus ? 1.5 : 1
    }
}
