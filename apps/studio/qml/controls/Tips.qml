pragma Singleton

import QtQuick

// Remembers that a hint was just on screen, so the next one appears without waiting.
QtObject {
    id: root

    property int open: 0
    readonly property bool warm: open > 0 || cooling.running
    readonly property Timer cooling: Timer { interval: 500 }

    onOpenChanged: if (open === 0) cooling.restart()
}
