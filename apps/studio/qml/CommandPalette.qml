import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import DeskBud.Backend

// Finds any page, Bud, setting or action by typing part of its name.
Popup {
    id: root

    property var commands: []
    readonly property var results: {
        const words = field.text.toLowerCase().split(/\s+/).filter(w => w)
        return commands.filter(c => (words.length || !c.detail) && words.every(w => (c.text + " " + c.group).toLowerCase().includes(w))).slice(0, 40)
    }

    function collect() {
        const runtime = Studio.runtime
        const list = [
            { text: qsTr("Home"), group: qsTr("Go to"), icon: "home", run: () => Nav.open("home") },
            { text: qsTr("My Buds"), group: qsTr("Go to"), icon: "buds", run: () => Nav.open("buds") },
            { text: qsTr("Character Editor"), group: qsTr("Go to"), icon: "edit", run: () => Nav.open("editor") },
            { text: qsTr("Animation Studio"), group: qsTr("Go to"), icon: "animation", run: () => Nav.open("animation") },
            { text: qsTr("Workshop"), group: qsTr("Go to"), icon: "workshop", run: () => Nav.open("workshop") },
            { text: qsTr("Active Buds"), group: qsTr("Go to"), icon: "desktop", run: () => Nav.open("active") },
            { text: qsTr("New Bud"), group: qsTr("Create"), icon: "spawn", run: () => Nav.createRequested(false, "edit") },
            { text: qsTr("Surprise me with a new Bud"), group: qsTr("Create"), icon: "dice", run: () => Nav.createRequested(true, "edit") },
            { text: qsTr("Add a Bud or animations from a file"), group: qsTr("Create"), icon: "import", run: () => Nav.importRequested() }
        ]
        for (let row = 0; row < Studio.catalog.count; ++row) {
            const bud = Studio.catalog.entry(row)
            if (!bud.valid) continue
            if (runtime.connected) list.push({ text: qsTr("Put %1 on the desktop").arg(bud.name), group: qsTr("Buds"), icon: "spawn", run: () => Nav.spawnRequested(bud.id, bud.name) })
            list.push({ text: qsTr("Edit %1").arg(bud.name), group: qsTr("Buds"), icon: "edit", run: () => Nav.open("edit:" + bud.id) })
            list.push({ text: qsTr("Animate %1").arg(bud.name), group: qsTr("Buds"), icon: "animation", run: () => Nav.open("animate:" + bud.id) })
        }
        if (runtime.connected) {
            const through = runtime.settings["desktop.clickThrough"] === true
            list.push(
                { text: runtime.hidden ? qsTr("Show everyone") : qsTr("Hide everyone"), group: qsTr("Desktop"), icon: runtime.hidden ? "show" : "hide", run: () => runtime.command("hide", { on: !runtime.hidden }) },
                { text: runtime.paused ? qsTr("Resume everyone") : qsTr("Pause everyone"), group: qsTr("Desktop"), icon: runtime.paused ? "resume" : "pause", run: () => runtime.command("pause", { on: !runtime.paused }) },
                { text: runtime.focusMode ? qsTr("Leave focus mode") : qsTr("Focus mode"), group: qsTr("Desktop"), icon: "focus", run: () => runtime.command("focus", { on: !runtime.focusMode }) },
                { text: through ? qsTr("Turn click-through off") : qsTr("Turn click-through on"), group: qsTr("Desktop"), icon: "clickthrough", run: () => runtime.setSetting("desktop.clickThrough", !through) },
                { text: qsTr("Bring everyone back to the main screen"), group: qsTr("Desktop"), icon: "rescue", run: () => runtime.command("recover") })
        }
        for (const section of Nav.settingsSections) list.push({ text: section.label, group: qsTr("Settings"), icon: section.icon, run: () => Nav.open("settings/" + section.name) })
        for (const section of Nav.settingsSections) for (const name of Nav.settingNames[section.name])
            list.push({ text: name, group: section.label, icon: section.icon, detail: true, run: () => Nav.open("settings/" + section.name + "/" + name) })
        list.push({ text: Theme.dark ? qsTr("Switch to light theme") : qsTr("Switch to dark theme"), group: qsTr("Settings"), icon: "look", run: () => Studio.preferences.theme = Theme.dark ? "light" : "dark" })
        return list
    }
    function run(command) {
        if (!command) return
        close()
        command.run()
    }

    parent: Overlay.overlay
    x: (parent.width - width) / 2
    y: Math.max(24, parent.height * 0.14)
    width: Math.min(560, parent.width - 40)
    height: Math.min(implicitHeight, parent.height - y - 24)
    padding: 8
    modal: true
    focus: true
    onAboutToShow: { commands = collect(); field.clear(); list.currentIndex = 0 }
    onOpened: field.forceActiveFocus()
    background: Rectangle { radius: 20; color: Theme.panel; border.color: Theme.border }
    Overlay.modal: Rectangle { color: Qt.rgba(0, 0, 0, Theme.dark ? 0.45 : 0.22) }
    enter: Transition {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.quick }
        NumberAnimation { property: "scale"; from: 0.96; to: 1; duration: Theme.soft; easing.type: Easing.OutCubic }
    }
    exit: Transition { NumberAnimation { property: "opacity"; to: 0; duration: Theme.quick } }

    contentItem: ColumnLayout {
        spacing: 6
        RowLayout {
            Layout.leftMargin: 12
            spacing: 6
            Icon { name: "search"; size: 24 }
            TextField {
                id: field
                Layout.fillWidth: true
                implicitHeight: 46
                font.pixelSize: 16
                color: Theme.text
                placeholderText: qsTr("What would you like to do?")
                placeholderTextColor: Qt.alpha(Theme.secondary, 0.7)
                selectionColor: Theme.accent
                background: null
                onTextChanged: list.currentIndex = 0
                Keys.onDownPressed: list.incrementCurrentIndex()
                Keys.onUpPressed: list.decrementCurrentIndex()
                onAccepted: root.run(root.results[list.currentIndex])
            }
        }
        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.border }
        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            implicitHeight: Math.min(contentHeight, 380)
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            keyNavigationWraps: true
            highlightMoveDuration: Theme.quick
            highlightResizeDuration: 0
            highlight: Rectangle { radius: Theme.radius; color: Theme.accentSoft }
            model: root.results
            ScrollBar.vertical: ThinScrollBar { }
            delegate: AbstractButton {
                id: entry
                required property var modelData
                required property int index
                width: ListView.view.width
                height: 42
                hoverEnabled: true
                onHoveredChanged: if (hovered) list.currentIndex = index
                onClicked: root.run(modelData)
                contentItem: Item {
                    Icon { x: 12; anchors.verticalCenter: parent.verticalCenter; name: entry.modelData.icon; colour: entry.index === list.currentIndex ? Theme.accentText : Theme.secondary }
                    TextLabel { x: 46; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 150; text: entry.modelData.text }
                    TextLabel { anchors { right: parent.right; rightMargin: 14; verticalCenter: parent.verticalCenter } text: entry.modelData.group; color: Theme.secondary; font.pixelSize: Theme.small }
                }
            }
        }
        TextLabel { visible: root.results.length === 0; Layout.margins: 18; Layout.alignment: Qt.AlignHCenter; text: qsTr("Nothing matches"); color: Theme.secondary }
    }
}
