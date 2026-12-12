import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtQuick.Window
import DeskBud.Backend

// Navigation, the Buds on the desktop and the switches that affect all of them.
Rectangle {
    id: root

    property bool compact: false
    readonly property var runtime: Studio.runtime
    readonly property var editor: Studio.editor

    signal compactToggled

    implicitWidth: compact ? 70 : 244
    Behavior on implicitWidth { NumberAnimation { duration: Theme.soft; easing.type: Easing.OutCubic } }
    color: Theme.sidebar
    clip: true

    component Entry: SidebarItem {
        property string destination
        Layout.fillWidth: true
        compact: root.compact
        current: Nav.page === destination
        onClicked: Nav.open(destination)
    }
    component Sub: SidebarItem {
        Layout.fillWidth: true
        compact: root.compact
        nested: true
    }
    component GroupSwitch: IconButton {
        property string command
        Layout.fillWidth: true
        implicitHeight: 40
        enabled: root.runtime.connected
        onClicked: root.runtime.command(command, { on: !active })
    }

    ColumnLayout {
        anchors { fill: parent; margins: 12; topMargin: 16 }
        spacing: 4

        // Brand
        Item {
            Layout.fillWidth: true
            implicitHeight: 48
            Image {
                id: logo
                x: root.compact ? (parent.width - width) / 2 : 4
                width: 46
                height: 46
                source: "image://icon/app"
                sourceSize: Qt.size(width * Screen.devicePixelRatio, height * Screen.devicePixelRatio)
                fillMode: Image.PreserveAspectFit
                scale: brand.containsMouse ? 1.07 : 1
                rotation: brand.containsMouse ? -5 : 0
                Behavior on scale { NumberAnimation { duration: Theme.soft; easing.type: Easing.OutBack } }
                Behavior on rotation { NumberAnimation { duration: Theme.soft; easing.type: Easing.OutBack } }
                Behavior on x { NumberAnimation { duration: Theme.soft; easing.type: Easing.OutCubic } }
                MouseArea { id: brand; anchors.fill: parent; hoverEnabled: true; onClicked: Nav.open("home") }
            }
            TextLabel {
                x: 60
                height: 46
                text: "DeskBud"
                font.pixelSize: 19
                font.weight: Font.DemiBold
                font.letterSpacing: -0.3
                opacity: root.compact ? 0 : 1
                Behavior on opacity { NumberAnimation { duration: Theme.quick } }
            }
            IconButton { visible: !root.compact; anchors.right: parent.right; y: 5; iconName: "sidebar"; hint: qsTr("Collapse (Ctrl+B)"); onClicked: root.compactToggled() }
        }
        IconButton { visible: root.compact; Layout.fillWidth: true; iconName: "sidebar"; hint: qsTr("Expand (Ctrl+B)"); onClicked: root.compactToggled() }

        // Search
        AbstractButton {
            id: search
            Layout.fillWidth: true
            Layout.topMargin: 6
            Layout.bottomMargin: 8
            implicitHeight: 38
            hoverEnabled: true
            Accessible.name: qsTr("Search")
            onClicked: Nav.searchRequested()
            background: Rectangle { radius: Theme.radius; color: Theme.field; border.color: search.hovered ? Qt.alpha(Theme.secondary, 0.5) : Theme.border; Behavior on border.color { ColorAnimation { duration: Theme.quick } } FocusRing { control: search } }
            contentItem: Item {
                Icon { x: root.compact ? (parent.width - width) / 2 : 11; anchors.verticalCenter: parent.verticalCenter; name: "search"; size: 20 }
                TextLabel { visible: !root.compact; x: 42; anchors.verticalCenter: parent.verticalCenter; text: qsTr("Search"); color: Theme.secondary }
                TextLabel { visible: !root.compact; anchors { right: parent.right; rightMargin: 12; verticalCenter: parent.verticalCenter } text: "Ctrl K"; color: Qt.alpha(Theme.secondary, 0.65); font.pixelSize: Theme.caption }
            }
        }

        Flickable {
            id: list

            // Keeps the settings section being read in view while the page scrolls past it.
            property Item followed
            function follow(item) {
                followed = item
                if (!item || Nav.page !== "settings") return
                const y = item.mapToItem(contentItem, 0, 0).y
                if (y < contentY) contentY = Math.max(0, y - 6)
                else if (y + item.height > contentY + height) contentY = Math.max(0, Math.min(y + item.height + 6, contentHeight) - height)
            }
            onContentHeightChanged: follow(followed)
            onHeightChanged: follow(followed)
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentHeight: links.implicitHeight
            boundsBehavior: Flickable.StopAtBounds
            clip: true
            ScrollBar.vertical: ThinScrollBar { visible: !root.compact && size < 1 }

            ColumnLayout {
                id: links
                width: parent.width
                spacing: 3

                Entry { destination: "home"; text: qsTr("Home"); iconName: "home" }
                Entry { destination: "buds"; text: qsTr("My Buds"); iconName: "buds" }
                Entry { destination: "editor"; text: qsTr("Character Editor"); iconName: "edit"; badge: root.editor.unsaved ? "•" : "" }
                Reveal {
                    open: Nav.page === "editor" && root.editor.open
                    Repeater {
                        model: Nav.editorTabs
                        Sub {
                            required property var modelData
                            text: modelData.label
                            iconName: modelData.icon
                            current: Nav.editorTab === modelData.name
                            onClicked: Nav.editorTab = modelData.name
                        }
                    }
                }
                Entry { destination: "animation"; text: qsTr("Animation Studio"); iconName: "animation" }
                Reveal {
                    open: Nav.page === "animation" && root.editor.open
                    Repeater {
                        model: Nav.animationTabs
                        Sub {
                            required property var modelData
                            text: modelData.label
                            iconName: modelData.icon
                            current: Nav.animationTab === modelData.name
                            onClicked: Nav.animationTab = modelData.name
                        }
                    }
                }
                Entry { destination: "workshop"; text: qsTr("Workshop"); iconName: "workshop" }
                Entry { destination: "active"; text: qsTr("Active Buds"); iconName: "desktop"; badge: root.runtime.buds.count > 0 ? root.runtime.buds.count : "" }
                Reveal {
                    open: Nav.page === "active" && root.runtime.buds.count > 0
                    Repeater {
                        model: root.runtime.buds
                        Sub {
                            id: bud
                            required property string budId
                            required property string budCharacter
                            required property string budName
                            text: budName
                            current: Nav.budId === budId
                            onClicked: Nav.budId = budId
                            picture: PartCanvas { anchors { fill: parent; margins: -5 } fitArtwork: true; character: { Studio.catalog.count; return Studio.catalog.character(bud.budCharacter) } }
                        }
                    }
                }
                Entry { destination: "settings"; text: qsTr("Settings"); iconName: "settings" }
                Reveal {
                    open: Nav.page === "settings"
                    Repeater {
                        model: Nav.settingsSections
                        Sub {
                            required property var modelData
                            text: modelData.label
                            iconName: modelData.icon
                            current: Nav.settingsSection === modelData.name
                            onClicked: Nav.open("settings/" + modelData.name)
                            onCurrentChanged: if (current) list.follow(this)
                            Component.onCompleted: if (current) list.follow(this)
                        }
                    }
                }
            }
        }

        // Everyone at once
        GridLayout {
            Layout.fillWidth: true
            Layout.topMargin: 6
            columns: root.compact ? 1 : 4
            columnSpacing: 4
            rowSpacing: 2
            visible: root.height > 700 || !root.compact
            GroupSwitch { command: "hide"; iconName: active ? "hide" : "show"; active: root.runtime.hidden; hint: active ? qsTr("Show everyone") : qsTr("Hide everyone") }
            GroupSwitch { command: "pause"; iconName: active ? "resume" : "pause"; active: root.runtime.paused; hint: active ? qsTr("Resume everyone") : qsTr("Pause everyone") }
            GroupSwitch { command: "focus"; iconName: "focus"; active: root.runtime.focusMode; hint: active ? qsTr("Leave focus mode") : qsTr("Focus mode: everyone naps") }
            GroupSwitch {
                iconName: "clickthrough"
                active: root.runtime.settings["desktop.clickThrough"] === true
                hint: active ? qsTr("Make Buds clickable") : qsTr("Let clicks pass through Buds")
                onClicked: root.runtime.setSetting("desktop.clickThrough", !active)
            }
        }
        Reveal {
            open: !root.runtime.connected
            ActionButton {
                Layout.fillWidth: true
                Layout.topMargin: 4
                kind: ActionButton.Primary
                iconName: "resume"
                text: root.compact ? "" : root.runtime.starting ? qsTr("Starting…") : qsTr("Start DeskBud")
                enabled: !root.runtime.starting
                onClicked: root.runtime.startRuntime()
            }
        }
    }
}
