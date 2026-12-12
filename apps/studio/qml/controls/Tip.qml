import QtQuick
import QtQuick.Controls.Basic

ToolTip {
    id: tip

    delay: 500
    padding: 7
    leftPadding: 9
    rightPadding: 9
    contentItem: TextLabel { text: tip.text; font.pixelSize: Theme.small }
    background: Rectangle { radius: 6; color: Theme.elevated; border.color: Theme.border }
}
