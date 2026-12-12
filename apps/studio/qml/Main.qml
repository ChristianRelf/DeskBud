import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import DeskBud.Backend

ApplicationWindow {
    id: window

    readonly property var runtime: Studio.runtime
    readonly property var editor: Studio.editor
    property string page: "home"
    property bool closing: false

    function show(destination) {
        if (destination.startsWith("edit:")) edit(destination.slice(5))
        else page = destination
    }
    // Opens a character once any unsaved work has been dealt with.
    function edit(characterId) {
        page = "editor"
        if (editor.open && editor.characterId === characterId) return
        settleChanges(() => editor.openCharacter(characterId))
    }
    function createBud() {
        page = "editor"
        settleChanges(() => editor.createNew())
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
        toast.show(qsTr("%1 is on the way").arg(name), qsTr("Look at the middle of your main screen."))
    }

    width: 1180
    height: 760
    minimumWidth: 980
    minimumHeight: 620
    visible: true
    title: editor.open && page === "editor" ? editor.details.name + (editor.unsaved ? " •" : "") + " – DeskBud Studio" : "DeskBud Studio"
    color: Theme.background

    Component.onCompleted: {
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
        if (visibility === Window.Windowed) Studio.preferences.rememberWindow(Qt.rect(x, y, width, height))
    }

    Connections {
        target: Studio
        function onPageRequested(page) { window.show(page) }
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

    Shortcut { sequences: [StandardKey.Save]; enabled: window.page === "editor" && window.editor.open; onActivated: window.save() }
    Shortcut { sequences: [StandardKey.Undo]; enabled: window.page === "editor" && window.editor.canUndo; onActivated: window.editor.undo() }
    Shortcut { sequences: [StandardKey.Redo, "Ctrl+Y"]; enabled: window.page === "editor" && window.editor.canRedo; onActivated: window.editor.redo() }
    Shortcut { sequences: [StandardKey.New]; onActivated: window.createBud() }
    Shortcut { sequences: [StandardKey.Preferences, "Ctrl+,"]; onActivated: window.page = "settings" }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Sidebar {
            Layout.fillHeight: true
            Layout.preferredWidth: 212
            page: window.page
            onSelected: (page) => window.page = page
        }
        Rectangle { Layout.fillHeight: true; implicitWidth: 1; color: Theme.border }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            // Pages are created when first opened, and only the visible one runs its previews.
            component PageLoader: Loader {
                required property string name
                property bool opened: false
                readonly property bool current: window.page === name
                onCurrentChanged: if (current) opened = true
                Component.onCompleted: if (current) opened = true
                anchors.fill: parent
                active: opened
                visible: current
            }
            PageLoader { name: "home"; sourceComponent: HomePage { onNavigate: (page) => window.show(page); onCreateRequested: window.createBud(); onSpawnRequested: (id, name) => window.spawn(id, name) } }
            PageLoader { name: "buds"; sourceComponent: BudsPage { onNavigate: (page) => window.show(page); onCreateRequested: window.createBud(); onSpawnRequested: (id, name) => window.spawn(id, name) } }
            PageLoader { name: "active"; sourceComponent: ActivePage { onNavigate: (page) => window.show(page); onSpawnRequested: (id, name) => window.spawn(id, name) } }
            PageLoader { name: "settings"; sourceComponent: SettingsPage { } }
            PageLoader { name: "editor"; sourceComponent: EditorPage { onNavigate: (page) => window.show(page); onCreateRequested: window.createBud(); onSaveRequested: window.save(); onSpawnRequested: (id, name) => window.spawn(id, name) } }

            Toast { id: toast }
        }
    }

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
