import QtQuick
import QtQuick.Dialogs
import QtCore
import DeskBud.Backend

// Saves a transparent picture of a Bud.
Item {
    id: root

    property var character

    function save(character, name) {
        root.character = character
        dialog.currentFolder = StandardPaths.writableLocation(StandardPaths.PicturesLocation)
        dialog.selectedFile = StandardPaths.writableLocation(StandardPaths.PicturesLocation) + "/" + encodeURIComponent(name) + ".png"
        dialog.open()
    }

    FileDialog {
        id: dialog
        title: qsTr("Save picture")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "png"
        nameFilters: [qsTr("PNG pictures (*.png)")]
        onAccepted: {
            const file = selectedFile
            canvas.character = root.character
            canvas.grabToImage(result => Studio.reportPicture(result.saveToFile(file), file), Qt.size(1024, 1024))
        }
    }
    // Rendered well outside the window.
    PartCanvas { id: canvas; x: -4000; width: 1024; height: 1024; fitArtwork: true; maximumScale: 20 }
}
