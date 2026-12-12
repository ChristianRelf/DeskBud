import QtQuick
import QtQuick.Window

Image {
    property string name
    property color colour: Theme.secondary
    property int size: Theme.icon

    width: size
    height: size
    sourceSize: Qt.size(size * Screen.devicePixelRatio, size * Screen.devicePixelRatio)
    source: name ? "image://icon/" + name + "/" + Qt.rgba(colour.r, colour.g, colour.b, 1).toString().slice(1) : ""
}
