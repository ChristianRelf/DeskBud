import QtQuick
import QtQuick.Layouts
import DeskBud.Backend

// Shows what a file contains before anything is added.
MessageBox {
    id: root

    readonly property var workshop: Studio.workshop
    property var incoming: ({})
    property string decision

    function offer() {
        if (!workshop.incoming.kind) return
        incoming = workshop.incoming
        decision = ""
        preview.index = 0
        const decide = (text, kind, decision) => ({ text, kind, act: () => root.decision = decision })
        const note = incoming.replaces ? qsTr("You already have it as %1.").arg(incoming.replaces) : incoming.description
        ask(incoming.kind === "bud" ? qsTr("Add %1 to your Buds?").arg(incoming.name) : qsTr("Add the animations “%1”?").arg(incoming.name), note, incoming.replaces ? [
            decide(qsTr("Cancel"), ActionButton.Ghost, ""),
            decide(qsTr("Replace"), ActionButton.Danger, "replace"),
            decide(qsTr("Keep both"), ActionButton.Primary, "add")
        ] : [
            decide(qsTr("Cancel"), ActionButton.Ghost, ""),
            decide(qsTr("Add"), ActionButton.Primary, "add")
        ])
    }
    function settle() {
        if (decision) workshop.install(decision === "replace")
        else workshop.dismiss()
    }

    onClosed: Qt.callLater(settle) // After the button that closed it has had its say.
    Connections { target: root.workshop; function onIncomingChanged() { root.offer() } }
    Component.onCompleted: offer()

    ClipPreview {
        id: preview
        Layout.fillWidth: true
        Layout.preferredHeight: 190
        character: root.incoming.character ?? Studio.catalog.character("")
        clips: root.incoming.clips ?? []
        playing: root.opened
    }
    ClipChips { visible: preview.clips.length > 0; preview: preview; Layout.fillWidth: true; Layout.topMargin: 4 }
    TextLabel { visible: root.incoming.creator ?? false; text: qsTr("Made by %1").arg(root.incoming.creator ?? ""); color: Theme.secondary; font.pixelSize: Theme.small; Layout.fillWidth: true }
}
