pragma Singleton

import QtQuick
import DeskBud.Backend

// Design tokens. Everything visible takes its colours, spacing and type sizes from here.
QtObject {
    readonly property bool dark: Application.styleHints.colorScheme !== Qt.ColorScheme.Light

    readonly property color background: dark ? "#111214" : "#f6f6f8"
    readonly property color sidebar: dark ? "#17181b" : "#eeeef1"
    readonly property color panel: dark ? "#1d1f23" : "#ffffff"
    readonly property color elevated: dark ? "#25272c" : "#ffffff"
    readonly property color field: dark ? "#16171a" : "#f3f3f6"
    readonly property color border: dark ? "#303238" : "#dedfe5"
    readonly property color text: dark ? "#f5f5f7" : "#1b1c20"
    readonly property color secondary: dark ? "#989ba4" : "#656873"
    readonly property color hover: dark ? Qt.rgba(1, 1, 1, 0.055) : Qt.rgba(0, 0, 0, 0.045)
    readonly property color pressed: dark ? Qt.rgba(1, 1, 1, 0.09) : Qt.rgba(0, 0, 0, 0.08)

    readonly property color accent: Studio.preferences.accent
    readonly property color accentHover: Qt.lighter(accent, 1.07)
    readonly property color accentSoft: Qt.alpha(accent, dark ? 0.16 : 0.18)
    // The accent as text or a thin line, dark enough to read on white.
    readonly property color accentText: dark ? accent : Qt.hsla(accent.hslHue, accent.hslSaturation, Math.min(accent.hslLightness, 0.45), 1)
    readonly property color onAccent: luminance(accent) > 0.32 ? "#17141f" : "#ffffff"

    readonly property color success: dark ? "#6ed6a0" : "#2f9e68"
    readonly property color warning: dark ? "#f5c76b" : "#a8720c"
    readonly property color error: dark ? "#f87171" : "#d03c3c"

    // The stage Buds stand on, light enough for their soft outlines and dark eyes to show.
    readonly property color stageTop: dark ? "#2b2c36" : "#eceaf6"
    readonly property color stageBottom: dark ? "#212229" : "#dddbea"

    readonly property int radius: 10
    readonly property int radiusLarge: 16
    readonly property int controlHeight: 36
    readonly property int icon: 22

    // Motion. Zero when the user prefers a still interface.
    readonly property bool animate: Studio.preferences.animations
    readonly property int quick: animate ? 130 / Studio.preferences.animationSpeed : 0
    readonly property int soft: animate ? 260 / Studio.preferences.animationSpeed : 0

    readonly property int caption: 11
    readonly property int small: 12
    readonly property int body: 13
    readonly property int heading: 15
    readonly property int title: 24

    function luminance(c) { return 0.2126 * c.r * c.r + 0.7152 * c.g * c.g + 0.0722 * c.b * c.b }
}
