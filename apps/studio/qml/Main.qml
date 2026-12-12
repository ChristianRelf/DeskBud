import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import DeskBud.Backend

ApplicationWindow {
    id: window

    readonly property var runtime: Studio.runtime
    readonly property var editor: Studio.editor
    property bool closing: false
    // The sidebar gives way on its own when the window is narrow.
    readonly property bool narrow: width < 900

    // Opens a character once any unsaved work has been dealt with.
    function edit(characterId) {
        Nav.page = "editor"
        if (editor.open && editor.characterId === characterId) return
        settleChanges(() => editor.openCharacter(characterId))
    }
    function createBud(surprise) {
        Nav.editorTab = "look"
        Nav.page = "editor"
        settleChanges(() => {
            editor.createNew()
            if (surprise) Ideas.surprise(editor)
        })
    }
    function settleChanges(next) {
        if (!editor.unsaved) return next()
        question.ask(qsTr("Save your changes to %1?").arg(editor.details.name), qsTr("They will be lost if you do not save them."), [
            { text: qsTr("Cancel"), kind: ActionButton.Ghost },
            { text: qsTr("Don't save"), kind: ActionButton.Danger, act: next },
            { text: qsTr("Save"), kind: ActionButton.Primary, act: () => save(next) }
        ])
    }
    function save(next) {
        if (editor.needsName) saveAs.start(next)
        else if (editor.save() && next) next()
    }
    function spawn(characterId, name) {
        runtime.command("spawn", { character: characterId })
        toast.show(qsTr("%1 is on the way").arg(name))
    }

    width: 1180
    height: 760
    minimumWidth: 640
    minimumHeight: 520
    visible: true
    title: editor.open && Nav.page === "editor" ? editor.details.name + (editor.unsaved ? " •" : "") + " – DeskBud Studio" : "DeskBud Studio"
    color: Theme.background
    Behavior on color { ColorAnimation { duration: Theme.soft } }

    Component.onCompleted: {
        const start = Studio.preferences.startPage
        Nav.page = start === "last" ? Studio.preferences.lastPage : start
        const last = Studio.preferences.windowGeometry()
        if (last.width < minimumWidth) return
        // A monitor may have been unplugged since.
        const onScreen = Application.screens.some(s => last.x + 80 < s.virtualX + s.width && last.x + last.width - 80 > s.virtualX
                                                       && last.y >= s.virtualY - 10 && last.y + 40 < s.virtualY + s.height)
        width = last.width
        height = last.height
        if (onScreen) { x = last.x; y = last.y }
    }
    onClosing: (close) => {
        if (editor.unsaved && !closing) {
            close.accepted = false
            settleChanges(() => { closing = true; window.close() })
            return
        }
        Studio.preferences.lastPage = Nav.page
        if (visibility === Window.Windowed) Studio.preferences.rememberWindow(Qt.rect(x, y, width, height))
    }

    Connections {
        target: Studio
        function onPageRequested(page) { Nav.open(page) }
        function onPictureSaved(saved, path) {
            if (saved) toast.show(qsTr("Picture saved"), path)
            else toast.show(qsTr("The picture was not saved"), path, { problem: true })
        }
    }
    Connections {
        target: Nav
        function onEditRequested(characterId) { window.edit(characterId) }
        function onCreateRequested(surprise) { window.createBud(surprise) }
        function onSaveRequested() { window.save() }
        function onSpawnRequested(characterId, name) { window.spawn(characterId, name) }
        function onSearchRequested() { search.open() }
    }
    Connections {
        target: Studio.runtime
        function onProblem(title, message) { toast.show(title, message, { problem: true }) }
        // Exit in the tray menu ends everything, except work that would be lost.
        function onRuntimeExited() { if (!window.editor.unsaved) window.close() }
    }
    Connections {
        target: Studio.catalog
        function onProblem(title, message) { toast.show(title, message, { problem: true }) }
    }
    Connections {
        target: Studio.editor
        function onProblem(title, message) { toast.show(title, message, { problem: true }) }
        function onSaved(id, name, isNew) {
            if (isNew || Studio.runtime.buds.countOf(id) === 0)
                toast.show(qsTr("%1 is saved").arg(name), "", { actionText: qsTr("Put on desktop"), action: () => window.spawn(id, name) })
            else toast.show(qsTr("%1 is saved").arg(name), qsTr("The change is already on your desktop."))
        }
    }

    Shortcut { sequences: [StandardKey.Save]; enabled: Nav.page === "editor" && window.editor.open; onActivated: window.save() }
    Shortcut { sequences: [StandardKey.Undo]; enabled: Nav.page === "editor" && window.editor.canUndo; onActivated: window.editor.undo() }
    Shortcut { sequences: [StandardKey.Redo, "Ctrl+Y"]; enabled: Nav.page === "editor" && window.editor.canRedo; onActivated: window.editor.redo() }
    Shortcut { sequences: [StandardKey.New]; onActivated: window.createBud(false) }
    Shortcut { sequences: [StandardKey.Preferences, "Ctrl+,"]; onActivated: Nav.page = "settings" }
    Shortcut { sequence: "Ctrl+K"; onActivated: search.opened ? search.close() : search.open() }
    Shortcut { sequence: "Ctrl+B"; onActivated: sidebar.toggle() }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Sidebar {
            id: sidebar
            // Opened by hand in a narrow window; forgotten once there is room again.
            property bool expanded: false
            function toggle() {
                if (window.narrow) expanded = !expanded
                else Studio.preferences.compactSidebar = !Studio.preferences.compactSidebar
            }
            Connections { target: window; function onNarrowChanged() { sidebar.expanded = false } }
            compact: window.narrow ? !expanded : Studio.preferences.compactSidebar
            Layout.fillHeight: true
            onCompactToggled: toggle()
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            // Pages are created when first opened, and only the visible one runs its previews.
            component PageLoader: Loader {
                id: loader
                required property string name
                readonly property bool current: Nav.page === name
                property bool opened: false
                property real shift: 0
                function enter() {
                    opened = true
                    arrival.restart()
                }
                onCurrentChanged: if (current) enter()
                Component.onCompleted: if (current) enter()
                width: parent.width
                height: parent.height
                y: shift
                active: opened
                visible: current
                ParallelAnimation {
                    id: arrival
                    NumberAnimation { target: loader; property: "opacity"; from: Theme.animate ? 0 : 1; to: 1; duration: Theme.soft; easing.type: Easing.OutCubic }
                    NumberAnimation { target: loader; property: "shift"; from: Theme.animate ? 14 : 0; to: 0; duration: Theme.soft; easing.type: Easing.OutCubic }
                }
            }
            PageLoader { name: "home"; sourceComponent: HomePage { } }
            PageLoader { name: "buds"; sourceComponent: BudsPage { } }
            PageLoader { name: "active"; sourceComponent: ActivePage { } }
            PageLoader { name: "settings"; sourceComponent: SettingsPage { } }
            PageLoader { name: "editor"; sourceComponent: EditorPage { } }

            Toast { id: toast }
        }
    }

    CommandPalette { id: search }
    MessageBox { id: question }
    MessageBox {
        id: saveAs

        property var next: null

        function start(next) {
            saveAs.next = next || null
            const own = window.editor.characterId === ""
            nameField.source = own ? window.editor.details.name : qsTr("My %1").arg(window.editor.details.name)
            ask(qsTr("Name your Bud"), own ? "" : qsTr("%1 comes with DeskBud and stays as it is. Your version is saved as a new Bud.").arg(window.editor.details.name), [
                { text: qsTr("Cancel"), kind: ActionButton.Ghost },
                { text: qsTr("Save"), kind: ActionButton.Primary, ready: () => nameField.text.trim().length > 0, act: finish }
            ])
            nameField.selectAll()
            nameField.forceActiveFocus()
        }
        function finish() { if (window.editor.save(nameField.text) && next) next() }

        InputField {
            id: nameField
            Layout.fillWidth: true
            onCommitted: (text) => source = text
            maximumLength: 40
            placeholderText: qsTr("Name")
            onAccepted: if (text.trim()) { saveAs.close(); saveAs.finish() }
        }
    }
}
