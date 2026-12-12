import QtQuick
import QtQuick.Controls.Basic
import DeskBud.Backend

// A short hint. Set `shown` while the pointer is on whatever it explains.
ToolTip {
    id: tip

    property bool shown: false

    visible: shown && text && Studio.preferences.tooltips
    delay: Tips.warm ? 0 : Studio.preferences.tooltipDelay
    onAboutToShow: ++Tips.open
    onAboutToHide: --Tips.open

    width: Math.min(implicitWidth, 280)
    padding: 7
    leftPadding: 9
    rightPadding: 9
    contentItem: TextLabel { text: tip.text; font.pixelSize: Theme.small; wrapMode: Text.WordWrap }
    background: Rectangle { radius: 6; color: Theme.elevated; border.color: Theme.border }
    enter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.animate ? 60 : 0 } }
}
