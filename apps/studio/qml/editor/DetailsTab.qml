import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import DeskBud.Backend

TabPage {
    id: root

    readonly property var editor: Studio.editor

    component Caption: TextLabel { color: Theme.secondary; font.pixelSize: Theme.small; Layout.bottomMargin: -6 }

    function commit(key, text) {
        editor.setDetail(key, text)
        editor.endGesture()
    }

    Caption { text: qsTr("Name") }
    InputField {
        Layout.fillWidth: true
        source: root.editor.details.name ?? ""
        maximumLength: 40
        onCommitted: (text) => root.commit("name", text.trim())
    }
    Caption { text: qsTr("Creator"); Layout.topMargin: 4 }
    InputField {
        Layout.fillWidth: true
        source: root.editor.details.creator ?? ""
        placeholderText: qsTr("Optional")
        onCommitted: (text) => root.commit("creator", text.trim())
    }
    Caption { text: qsTr("Description"); Layout.topMargin: 4 }
    ScrollView {
        Layout.fillWidth: true
        implicitHeight: 120
        background: Rectangle { radius: Theme.radius; color: Theme.field; border.color: description.activeFocus ? Theme.accent : Theme.border }
        TextArea {
            id: description
            readonly property string source: root.editor.details.description ?? ""
            color: Theme.text
            placeholderText: qsTr("Optional")
            placeholderTextColor: Qt.alpha(Theme.secondary, 0.7)
            selectionColor: Theme.accent
            selectedTextColor: Theme.onAccent
            wrapMode: TextEdit.Wrap
            padding: 10
            background: null
            Binding on text { value: description.source; when: !description.activeFocus; restoreMode: Binding.RestoreNone }
            onEditingFinished: if (text !== source) root.commit("description", text.slice(0, 600))
        }
    }
    Caption { text: qsTr("Version"); Layout.topMargin: 4 }
    InputField {
        Layout.fillWidth: true
        source: root.editor.details.version ?? ""
        maximumLength: 20
        onCommitted: (text) => root.commit("version", text.trim())
    }
    TextLabel {
        visible: root.editor.needsName
        Layout.fillWidth: true
        Layout.topMargin: 8
        wrapMode: Text.WordWrap
        lineHeight: 1.25
        color: Theme.secondary
        font.pixelSize: Theme.small
        text: qsTr("You choose the name when you save for the first time.")
    }
}
