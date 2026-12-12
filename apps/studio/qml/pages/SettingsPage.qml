import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import DeskBud.Backend

Page {
    id: root

    readonly property var runtime: Studio.runtime
    readonly property var preferences: Studio.preferences
    readonly property var values: runtime.settings

    maximumWidth: 760

    component Flag: SettingRow {
        id: flag
        required property string key
        enabled: root.runtime.connected
        Toggle { checked: root.values[flag.key] === true; onToggled: root.runtime.setSetting(flag.key, checked); Accessible.name: flag.title }
    }
    component Amount: SettingRow {
        id: amount
        required property string key
        property real from: 0
        property real to: 2
        enabled: root.runtime.connected
        ValueSlider {
            Layout.preferredWidth: 230
            source: root.values[amount.key] ?? 1
            from: amount.from
            to: amount.to
            stepSize: 0.05
            displayFactor: 100
            suffix: "%"
            onMoved: (value) => root.runtime.setSetting(amount.key, value)
        }
    }

    PageHeader { title: qsTr("Settings"); note: root.runtime.connected ? qsTr("Changes apply immediately.") : qsTr("DeskBud is not running, so only Studio's appearance can be changed.") }

    Panel {
        title: qsTr("Appearance")
        SettingRow {
            title: qsTr("Theme")
            Segments {
                options: [{ label: qsTr("Dark"), value: "dark" }, { label: qsTr("Light"), value: "light" }, { label: qsTr("System"), value: "system" }]
                source: root.preferences.theme
                onChosen: (value) => root.preferences.theme = value
            }
        }
        SettingRow {
            title: qsTr("Accent colour")
            Row {
                spacing: 4
                Repeater {
                    id: accents
                    model: ["#a78bfa", "#7cb8ff", "#5fd3bc", "#8fd46a", "#f5c76b", "#ff9d76", "#ff8fb3"]
                    Swatch { required property string modelData; colour: modelData; current: Qt.colorEqual(root.preferences.accent, modelData); onClicked: root.preferences.accent = modelData }
                }
                IconButton {
                    id: custom
                    iconName: "look"
                    hint: qsTr("Choose a colour")
                    active: !accents.model.some(c => Qt.colorEqual(c, root.preferences.accent))
                    onClicked: picker.openAt(custom, root.preferences.accent)
                }
            }
        }
        ColourPicker { id: picker; onPicked: (colour) => root.preferences.accent = colour }
    }
    Panel {
        title: qsTr("General")
        SettingRow {
            title: qsTr("Start with your computer")
            note: root.runtime.connected && root.runtime.capabilities.launchAtStartup === false ? qsTr("Not available on this system.") : qsTr("Your Buds are there when you sign in.")
            enabled: root.runtime.connected && root.runtime.capabilities.launchAtStartup === true
            Toggle { checked: root.runtime.launchAtStartup; onToggled: root.runtime.command("launchAtStartup", { on: checked }) }
        }
    }
    Panel {
        title: qsTr("Desktop")
        Flag { key: "desktop.alwaysOnTop"; title: qsTr("Stay above other windows") }
        Flag { key: "desktop.clickThrough"; title: qsTr("Click-through"); note: qsTr("Clicks pass through Buds to whatever is behind them. Turn it off here, in the tray menu, or by starting DeskBud again.") }
        Flag {
            key: "desktop.hideInFullscreen"
            title: qsTr("Step aside for full-screen apps")
            note: root.runtime.connected && root.runtime.capabilities.fullscreenDetection === false ? qsTr("Not available on this system.") : qsTr("Buds leave a screen while a game or film fills it.")
            enabled: root.runtime.connected && root.runtime.capabilities.fullscreenDetection === true
        }
    }
    Panel {
        title: qsTr("Companions")
        Flag { key: "companions.autonomousMovement"; title: qsTr("Wander and act on their own") }
        Flag { key: "companions.cursorAwareness"; title: qsTr("Notice the pointer"); note: qsTr("Buds look at it, and sometimes follow it.") }
        Amount { key: "companions.defaultScale"; title: qsTr("Size of new Buds"); from: 0.3; to: 3 }
    }
    Panel {
        title: qsTr("Physics")
        Amount { key: "physics.gravity"; title: qsTr("Gravity"); from: 0.1; to: 3 }
        Amount { key: "physics.throwStrength"; title: qsTr("Throw strength"); to: 3 }
        Amount { key: "physics.bounce"; title: qsTr("Bounce"); to: 2.5 }
        ActionButton {
            text: qsTr("Reset physics")
            enabled: root.runtime.connected && ["physics.gravity", "physics.throwStrength", "physics.bounce"].some(k => root.values[k] !== 1)
            onClicked: for (const key of ["physics.gravity", "physics.throwStrength", "physics.bounce"]) root.runtime.setSetting(key, 1)
        }
    }
    Panel {
        title: qsTr("Performance")
        SettingRow {
            title: qsTr("Frame rate limit")
            note: qsTr("Resting Buds always use far fewer frames.")
            enabled: root.runtime.connected
            Choice {
                model: [{ label: qsTr("Match the display"), value: 0 }, { label: "120", value: 120 }, { label: "60", value: 60 }, { label: "30", value: 30 }]
                source: root.values["performance.frameLimit"]
                onChosen: (value) => root.runtime.setSetting("performance.frameLimit", value)
            }
        }
        Flag { key: "performance.particles"; title: qsTr("Particles"); note: qsTr("Hearts, dust and other small effects.") }
        Flag { key: "performance.reducedMotion"; title: qsTr("Reduced motion"); note: qsTr("Gentler movement without big jumps or squashing.") }
        Flag { key: "performance.batterySaver"; title: qsTr("Save battery"); note: qsTr("Fewer frames while your computer runs on battery.") }
        Flag { key: "performance.hardwareAcceleration"; title: qsTr("Use the graphics card"); note: qsTr("Takes effect the next time DeskBud starts.") }
    }
    Panel {
        title: qsTr("Privacy")
        Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            color: Theme.secondary
            lineHeight: 1.25
            text: qsTr("DeskBud works entirely on this computer. There is no account, no telemetry and no internet connection. Your Buds, settings and logs are in one folder.")
        }
        SettingRow { title: qsTr("Your data"); note: root.preferences.dataPath; ActionButton { text: qsTr("Open folder"); iconName: "folder"; onClicked: root.preferences.openDataFolder() } }
    }
    Panel {
        title: qsTr("About")
        SettingRow { title: "DeskBud"; Label { text: Studio.version; color: Theme.secondary } }
        SettingRow { title: "Qt"; Label { text: Studio.qtVersion; color: Theme.secondary } }
        SettingRow { title: qsTr("Typeface"); Label { text: qsTr("Inter, SIL Open Font License"); color: Theme.secondary } }
        Repeater {
            model: root.runtime.capabilities.limitations ?? []
            Label { required property string modelData; Layout.fillWidth: true; wrapMode: Text.WordWrap; text: modelData; color: Theme.secondary; font.pixelSize: Theme.small }
        }
    }
}
