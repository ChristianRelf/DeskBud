import QtQuick
import QtQuick.Dialogs
import QtCore
import DeskBud.Backend

// The system's windows for choosing files to add and places to save to.
Item {
    id: root

    property string kind
    property string subject

    function choose() { opener.open() }
    function save(kind, id, name) {
        root.kind = kind
        root.subject = id
        const suffix = kind === "bud" ? "deskbud" : "budanim"
        const folder = StandardPaths.writableLocation(StandardPaths.DocumentsLocation)
        saver.nameFilters = [kind === "bud" ? qsTr("Buds (*.deskbud)") : qsTr("Animations (*.budanim)")]
        saver.defaultSuffix = suffix
        saver.currentFolder = folder
        saver.selectedFile = folder + "/" + encodeURIComponent(name.replace(/[\\/:*?"<>|]/g, " ").trim()) + "." + suffix
        saver.open()
    }

    FileDialog {
        id: opener
        title: qsTr("Add from files")
        fileMode: FileDialog.OpenFiles
        nameFilters: [qsTr("Buds and animations (*.deskbud *.budanim)"), qsTr("All files (*)")]
        onAccepted: Studio.workshop.open(selectedFiles)
    }
    FileDialog {
        id: saver
        title: root.kind === "bud" ? qsTr("Save Bud as a file") : qsTr("Save animations as a file")
        fileMode: FileDialog.SaveFile
        onAccepted: {
            if (root.kind === "bud") Studio.workshop.saveBud(root.subject, selectedFile)
            else Studio.workshop.savePack(root.subject, selectedFile)
        }
    }
}
