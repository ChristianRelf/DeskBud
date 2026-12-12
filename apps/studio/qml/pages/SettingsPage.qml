import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import DeskBud.Backend

// One section at a time, chosen in the sidebar.
ScrollPage {
    id: root

    readonly property var runtime: Studio.runtime
    readonly property var preferences: Studio.preferences
    readonly property var values: runtime.settings
    readonly property var capabilities: runtime.capabilities
    readonly property string section: Nav.settingsSection

    maximumWidth: 720
    onSectionChanged: { contentY = 0; change.restart() }
    NumberAnimation { id: change; target: root.contentItem; property: "opacity"; from: Theme.animate ? 0.2 : 1; to: 1; duration: Theme.soft }

    component Flag: SettingRow {
        id: flag
        required property string key
        property bool supported: true
        enabled: root.runtime.connected && supported
        note: supported ? "" : qsTr("Not available on this system.")
        Toggle { checked: root.values[flag.key] === true; onToggled: root.runtime.setSetting(flag.key, checked); Accessible.name: flag.title }
    }
    component Amount: SettingRow {
        id: amount
        required property string key
        property real from: 0
        property real to: 2
        enabled: root.runtime.connected
        ValueSlider {
            Layout.preferredWidth: 250
            source: root.values[amount.key] ?? 1
            from: amount.from
            to: amount.to
            stepSize: 0.05
            displayFactor: 100
            suffix: "%"
            onMoved: (value) => root.runtime.setSetting(amount.key, value)
        }
    }
    component Options: SettingRow {
        id: options
        required property string key
        property var choices
        enabled: root.runtime.connected
        Choice { model: options.choices; source: root.values[options.key]; onChosen: (value) => root.runtime.setSetting(options.key, value) }
    }
    component Section: Panel {
        property string name
        visible: root.section === name
        spacing: 20
    }

    PageHeader {
        title: Nav.settingsSections.find(s => s.name === root.section).label
        note: root.runtime.connected || root.section === "appearance" || root.section === "about" ? "" : qsTr("Start DeskBud to change these.")
    }

    Section {
        name: "appearance"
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
                    implicitHeight: 28
                    implicitWidth: 30
                    iconName: "look"
                    hint: qsTr("Choose a colour")
                    active: !accents.model.some(c => Qt.colorEqual(c, root.preferences.accent))
                    onClicked: picker.openAt(custom, root.preferences.accent)
                }
            }
        }
        SettingRow { title: qsTr("Animations"); note: qsTr("Soft movement in this window."); Toggle { checked: root.preferences.animations; onToggled: root.preferences.animations = checked } }
        SettingRow { title: qsTr("Compact sidebar"); Toggle { checked: root.preferences.compactSidebar; onToggled: root.preferences.compactSidebar = checked } }
        SettingRow {
            title: qsTr("Open on")
            Choice {
                model: [{ label: qsTr("Home"), value: "home" }, { label: qsTr("My Buds"), value: "buds" }, { label: qsTr("Active Buds"), value: "active" }, { label: qsTr("Where I left off"), value: "last" }]
                source: root.preferences.startPage
                onChosen: (value) => root.preferences.startPage = value
            }
        }
        ColourPicker { id: picker; onPicked: (colour) => root.preferences.accent = colour }
    }

    Section {
        name: "desktop"
        SettingRow {
            title: qsTr("Start with your computer")
            note: root.capabilities.launchAtStartup === false ? qsTr("Not available on this system.") : ""
            enabled: root.runtime.connected && root.capabilities.launchAtStartup === true
            Toggle { checked: root.runtime.launchAtStartup; onToggled: root.runtime.command("launchAtStartup", { on: checked }) }
        }
        Flag { key: "desktop.alwaysOnTop"; title: qsTr("Stay above other windows") }
        Flag { key: "desktop.clickThrough"; title: qsTr("Let clicks pass through"); note: qsTr("Opening DeskBud again also turns this off.") }
        Flag { key: "desktop.mainMonitorOnly"; title: qsTr("Stay on the main screen") }
        Flag { key: "desktop.hideInFullscreen"; title: qsTr("Step aside for full-screen apps"); supported: root.capabilities.fullscreenDetection !== false }
        Flag { key: "desktop.hideInRecordings"; title: qsTr("Hide from screen sharing"); note: supported ? qsTr("You still see them. Screenshots, recordings and calls do not.") : qsTr("Not available on this system."); supported: root.capabilities.captureExclusion !== false }
        Amount { key: "desktop.opacity"; title: qsTr("Opacity"); from: 0.2; to: 1 }
    }

    Section {
        name: "behaviour"
        Flag { id: wander; key: "companions.autonomousMovement"; title: qsTr("Act on their own") }
        Amount { key: "companions.liveliness"; title: qsTr("Liveliness"); note: qsTr("How soon they find something new to do."); from: 0.25; to: 3; enabled: wander.enabled && root.values[wander.key] === true }
        Amount { key: "companions.walkSpeed"; title: qsTr("Walking speed"); from: 0.4; to: 2.5; enabled: wander.enabled && root.values[wander.key] === true }
        Flag { key: "companions.cursorAwareness"; title: qsTr("Look at the pointer") }
        Flag { key: "companions.followCursor"; title: qsTr("Follow the pointer sometimes"); enabled: root.runtime.connected && root.values["companions.cursorAwareness"] === true }
        Flag { key: "companions.naps"; title: qsTr("Take naps") }
        Flag { key: "companions.sleepyAtNight"; title: qsTr("Get sleepy at night"); note: qsTr("Between 22:00 and 6:00."); enabled: root.runtime.connected && root.values["companions.naps"] === true }
        Amount { key: "companions.defaultScale"; title: qsTr("Size of new Buds"); from: 0.3; to: 3 }
    }

    Section {
        name: "physics"
        Amount { key: "physics.gravity"; title: qsTr("Gravity"); from: 0.1; to: 3 }
        Amount { key: "physics.throwStrength"; title: qsTr("Throw strength"); to: 3 }
        Amount { key: "physics.bounce"; title: qsTr("Bounce"); to: 2.5 }
        Amount { key: "physics.wobble"; title: qsTr("Wobble"); to: 2.5 }
    }

    Section {
        name: "performance"
        Options { key: "performance.frameLimit"; title: qsTr("Frame rate in motion"); choices: [{ label: qsTr("Match the display"), value: 0 }, { label: "120", value: 120 }, { label: "60", value: 60 }, { label: "30", value: 30 }] }
        Options { key: "performance.restingFrameRate"; title: qsTr("Frame rate at rest"); choices: [{ label: "12", value: 12 }, { label: "24", value: 24 }, { label: "30", value: 30 }, { label: "60", value: 60 }] }
        Flag { key: "performance.batterySaver"; title: qsTr("Save battery") }
        Flag { key: "performance.particles"; title: qsTr("Hearts, dust and sparkles") }
        Flag { key: "companions.shadows"; title: qsTr("Shadows") }
        Flag { key: "performance.reducedMotion"; title: qsTr("Reduced motion"); note: qsTr("No wobbling, squashing or particles.") }
        Flag { key: "performance.hardwareAcceleration"; title: qsTr("Use the graphics card"); note: qsTr("Applies the next time DeskBud starts.") }
        SettingRow {
            visible: root.runtime.connected && root.runtime.usage.cpu !== undefined
            title: qsTr("In use now")
            TextLabel { color: Theme.secondary; font.features: { "tnum": 1 } text: qsTr("%1% processor, %2 MB memory").arg((root.runtime.usage.cpu ?? 0).toFixed(1)).arg(root.runtime.usage.memory ?? 0) }
        }
    }

    Section {
        name: "about"
        TextLabel { Layout.fillWidth: true; wrapMode: Text.WordWrap; lineHeight: 1.3; text: qsTr("DeskBud works entirely on this computer. No account, no telemetry, no internet connection.") }
        SettingRow { title: qsTr("Your data"); note: root.preferences.dataPath; ActionButton { text: qsTr("Open folder"); iconName: "folder"; onClicked: root.preferences.openDataFolder() } }
        SettingRow { title: qsTr("Version"); TextLabel { text: Studio.version + "  ·  Qt " + Studio.qtVersion; color: Theme.secondary } }
        SettingRow { title: qsTr("Typeface"); TextLabel { text: qsTr("Inter, SIL Open Font License"); color: Theme.secondary } }
        Repeater {
            model: root.capabilities.limitations ?? []
            TextLabel { required property string modelData; Layout.fillWidth: true; wrapMode: Text.WordWrap; text: modelData; color: Theme.secondary; font.pixelSize: Theme.small }
        }
        ActionButton {
            text: qsTr("Reset all settings")
            kind: ActionButton.Danger
            enabled: root.runtime.connected
            onClicked: question.ask(qsTr("Reset all settings?"), qsTr("Your Buds stay as they are."), [
                { text: qsTr("Cancel"), kind: ActionButton.Ghost },
                { text: qsTr("Reset"), kind: ActionButton.Danger, act: () => root.runtime.command("resetSettings") }
            ])
        }
    }
    MessageBox { id: question }
}
