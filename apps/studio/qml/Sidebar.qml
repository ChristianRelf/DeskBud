import QtQuick
import QtQuick.Layouts
import DeskBud.Backend

Rectangle {
    id: root

    property string page
    readonly property var runtime: Studio.runtime
    signal selected(string page)

    component Entry: SidebarItem {
        required property string name
        Layout.fillWidth: true
        current: root.page === name
        onClicked: root.selected(name)
    }
    component Heading: Label {
        Layout.topMargin: 16
        Layout.leftMargin: 10
        Layout.bottomMargin: 2
        color: Qt.alpha(Theme.secondary, 0.8)
        font.pixelSize: 10
        font.weight: Font.DemiBold
        font.letterSpacing: 0.9
    }

    color: Theme.sidebar

    ColumnLayout {
        anchors { fill: parent; margins: 10 }
        spacing: 2

        RowLayout {
            Layout.margins: 6
            Layout.bottomMargin: 12
            spacing: 9
            Image { source: "image://icon/app"; sourceSize: Qt.size(52, 52); Layout.preferredWidth: 26; Layout.preferredHeight: 26 }
            Label { text: "DeskBud"; font.pixelSize: Theme.heading; font.weight: Font.DemiBold }
        }
        Entry { name: "home"; text: qsTr("Home"); iconName: "home" }
        Entry { name: "buds"; text: qsTr("My Buds"); iconName: "buds" }

        Heading { text: qsTr("CREATE") }
        Entry { name: "editor"; text: qsTr("Character Editor"); iconName: "edit"; badge: Studio.editor.unsaved ? "•" : "" }

        Heading { text: qsTr("DESKTOP") }
        Entry { name: "active"; text: qsTr("Active Buds"); iconName: "desktop"; badge: root.runtime.buds.count > 0 ? root.runtime.buds.count : "" }

        Item { Layout.fillHeight: true }

        Entry { name: "settings"; text: qsTr("Settings"); iconName: "settings" }
        RowLayout {
            Layout.margins: 10
            Layout.topMargin: 8
            spacing: 8
            Rectangle { width: 7; height: 7; radius: 3.5; color: root.runtime.connected ? Theme.success : root.runtime.starting ? Theme.warning : Theme.error }
            Label {
                Layout.fillWidth: true
                text: root.runtime.connected ? qsTr("Running") : root.runtime.starting ? qsTr("Starting…") : qsTr("Not running")
                color: Theme.secondary
                font.pixelSize: Theme.small
            }
            Label { text: Studio.version; color: Qt.alpha(Theme.secondary, 0.7); font.pixelSize: Theme.small }
        }
    }
}
