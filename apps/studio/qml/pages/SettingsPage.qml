import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import DeskBud.Backend

// Every setting on one page. The sidebar jumps between sections and shows which one is in view.
ScrollPage {
    id: root

    readonly property var runtime: Studio.runtime
    readonly property var preferences: Studio.preferences
    readonly property var values: runtime.settings
    readonly property var capabilities: runtime.capabilities

    maximumWidth: 720

    // --- Finding the way ---

    property string anchor // Held in place until the user scrolls, whatever appears above it.
    property bool placing: false

    // The settings of one section.
    function rows(section) {
        const found = []
        for (const panel of content) if (panel.name === section && panel.content) for (const row of panel.content) if (row.reset) found.push(row)
        return found
    }
    function topOf(item) { return item.mapToItem(contentItem, 0, 0).y }
    // Where to scroll for a section, or for one of its settings.
    function place(section, title) {
        const row = title ? rows(section).find(r => r.title === title) : null
        const heading = [...content].find(item => item.heading && item.name === section)
        const y = row ? topOf(row) + row.height / 2 - height / 2 : heading && section !== Nav.settingsSections[0].name ? topOf(heading) - 20 : 0
        return Math.max(0, Math.min(y, contentHeight - height))
    }
    function jump(section, title) {
        anchor = title ? "" : section
        if (Theme.animate) {
            glide.to = place(section, title)
            glide.restart()
        } else {
            put(place(section, title))
        }
        const row = title ? rows(section).find(r => r.title === title) : null
        if (!row) return
        spot.y = topOf(row) - 9
        spot.x = row.mapToItem(contentItem, 0, 0).x - 9
        spot.width = row.width + 18
        spot.height = row.height + 18
        flash.restart()
    }
    function put(y) {
        placing = true
        contentY = y
        placing = false
    }
    function follow() {
        if (glide.running || placing) return
        anchor = ""
        let current = Nav.settingsSections[0].name
        for (const item of content) if (item.heading && topOf(item) <= contentY + height * 0.3) current = item.name
        // The last sections may be too short to ever reach the top.
        if (contentY > 0 && contentY >= contentHeight - height - 1) current = Nav.settingsSections[Nav.settingsSections.length - 1].name
        Nav.settingsSection = current
    }
    onContentYChanged: follow()
    onMovementStarted: { glide.stop(); anchor = "" }
    onContentHeightChanged: settle.restart()
    onHeightChanged: settle.restart()
    NumberAnimation { id: glide; target: root; property: "contentY"; duration: Theme.soft * 1.4; easing.type: Easing.OutCubic }
    Component.onCompleted: anchor = Nav.settingsSection
    Connections {
        target: Nav
        function onSettingRequested(section, title) { root.jump(section, title) }
    }
    // Places are only known once the page has been laid out.
    Timer { id: settle; interval: 40; running: true; onTriggered: if (root.anchor && !glide.running) root.put(root.place(root.anchor, "")) }
    Rectangle {
        id: spot
        parent: root.contentItem
        radius: Theme.radius
        color: Theme.accentSoft
        border.color: Theme.accent
        opacity: 0
        SequentialAnimation {
            id: flash
            NumberAnimation { target: spot; property: "opacity"; to: 1; duration: Theme.soft }
            PauseAnimation { duration: 700 }
            NumberAnimation { target: spot; property: "opacity"; to: 0; duration: Theme.soft * 2 }
        }
    }

    // --- Building blocks ---

    readonly property bool lively: runtime.connected && values["performance.reducedMotion"] !== true

    function isOn(flag) { return flag.enabled && values[flag.key] === true }

    component Flag: SettingRow {
        id: flag
        required property string key
        property bool supported: true
        enabled: root.runtime.connected && supported
        note: supported ? "" : qsTr("Not available on this system.")
        changed: root.runtime.connected && root.values[key] !== root.runtime.defaults[key]
        onReset: root.runtime.setSetting(key, root.runtime.defaults[key])
        Toggle { checked: root.values[flag.key] === true; onToggled: root.runtime.setSetting(flag.key, checked); Accessible.name: flag.title }
    }
    component Amount: SettingRow {
        id: amount
        required property string key
        property real from: 0
        property real to: 2
        property real step: 0.01
        property real factor: 100
        property int decimals: 0
        property string suffix: "%"
        readonly property real standard: root.runtime.defaults[key]
        readonly property real current: root.values[key] ?? standard
        enabled: root.runtime.connected
        resettable: true
        changed: Math.abs(current - standard) > step / 100
        onReset: root.runtime.setSetting(key, standard)
        ValueSlider {
            Layout.preferredWidth: 260
            valueWidth: 52
            source: amount.current
            from: amount.from
            to: amount.to
            stepSize: amount.step
            displayFactor: amount.factor
            decimals: amount.decimals
            suffix: amount.suffix
            onMoved: (value) => root.runtime.setSetting(amount.key, Number(value.toFixed(4)))
        }
    }
    component Rate: Amount { step: 1; factor: 1; suffix: " fps" }
    component Options: SettingRow {
        id: options
        required property string key
        property var choices
        enabled: root.runtime.connected
        resettable: true
        changed: root.runtime.connected && root.values[key] !== root.runtime.defaults[key]
        onReset: root.runtime.setSetting(key, root.runtime.defaults[key])
        Choice { implicitWidth: 180; model: options.choices; source: root.values[options.key]; onChosen: (value) => root.runtime.setSetting(options.key, value) }
    }
    component Section: Panel {
        property string name
        spacing: 20
    }
    component Heading: RowLayout {
        id: heading
        required property string name
        readonly property bool heading: true
        readonly property bool customised: root.rows(name).some(row => row.changed)
        Layout.fillWidth: true
        Layout.topMargin: 18
        Layout.preferredHeight: Theme.controlHeight // So that the button can come and go without moving anything.
        TextLabel {
            Layout.fillWidth: true
            text: Nav.settingsSections.find(s => s.name === heading.name).label
            font.pixelSize: 18
            font.weight: Font.DemiBold
            Accessible.role: Accessible.Heading
        }
        ActionButton {
            visible: heading.customised && (root.runtime.connected || heading.name === "appearance")
            text: qsTr("Restore defaults")
            iconName: "undo"
            kind: ActionButton.Ghost
            onClicked: root.rows(heading.name).filter(row => row.changed).forEach(row => row.reset())
        }
    }

    PageHeader {
        title: qsTr("Settings")
        note: root.runtime.connected ? "" : qsTr("Start DeskBud to change more than the appearance.")
    }

    Heading { name: "appearance" }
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
        name: "appearance"
        title: qsTr("Motion and hints")
        SettingRow {
            title: qsTr("Animations")
            note: qsTr("Soft movement in this window.")
            changed: !root.preferences.animations
            onReset: root.preferences.animations = true
            Toggle { checked: root.preferences.animations; onToggled: root.preferences.animations = checked }
        }
        SettingRow {
            title: qsTr("Animation speed")
            enabled: root.preferences.animations
            resettable: true
            changed: root.preferences.animationSpeed !== 1
            onReset: root.preferences.animationSpeed = 1
            ValueSlider { Layout.preferredWidth: 260; valueWidth: 52; source: root.preferences.animationSpeed; from: 0.5; to: 2; stepSize: 0.05; displayFactor: 100; suffix: "%"; onMoved: (value) => root.preferences.animationSpeed = Number(value.toFixed(4)) }
        }
        SettingRow {
            title: qsTr("Tooltips")
            changed: !root.preferences.tooltips
            onReset: root.preferences.tooltips = true
            Toggle { checked: root.preferences.tooltips; onToggled: root.preferences.tooltips = checked }
        }
        SettingRow {
            title: qsTr("Tooltip delay")
            note: qsTr("Moving on to the next one is always instant.")
            enabled: root.preferences.tooltips
            resettable: true
            changed: root.preferences.tooltipDelay !== 100
            onReset: root.preferences.tooltipDelay = 100
            ValueSlider { Layout.preferredWidth: 260; valueWidth: 52; source: root.preferences.tooltipDelay; to: 1000; stepSize: 10; suffix: " ms"; onMoved: (value) => root.preferences.tooltipDelay = value }
        }
    }

    Heading { name: "desktop" }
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
    }
    Section {
        name: "desktop"
        title: qsTr("Look and place")
        Amount { key: "desktop.opacity"; title: qsTr("Opacity"); from: 0.2; to: 1 }
        Amount { key: "desktop.sleepOpacity"; title: qsTr("Opacity while asleep"); note: qsTr("On top of the opacity above."); from: 0.1; to: 1 }
        Amount { key: "desktop.floorGap"; title: qsTr("Height above the taskbar"); to: 400; step: 1; factor: 1; suffix: " px" }
        Amount { key: "companions.defaultScale"; title: qsTr("Size of new Buds"); from: 0.3; to: 4 }
        Amount { key: "companions.sizeVariety"; title: qsTr("Size variety"); note: qsTr("How much bigger or smaller each new Bud may turn out."); to: 0.6 }
    }

    Heading { name: "behaviour" }
    Section {
        name: "behaviour"
        Flag { id: alive; key: "companions.autonomousMovement"; title: qsTr("Act on their own") }
        Amount { key: "companions.liveliness"; title: qsTr("Liveliness"); note: qsTr("How soon they find something new to do."); from: 0.25; to: 3; enabled: root.isOn(alive) }
        Flag { key: "companions.tricks"; title: qsTr("Perform tricks"); note: qsTr("Waving, dancing and stretching without being asked."); enabled: root.isOn(alive) }
        Amount { key: "companions.blinking"; title: qsTr("Blinking"); from: 0.25; to: 3 }
    }
    Section {
        name: "behaviour"
        title: qsTr("Walking")
        Flag { id: walking; key: "companions.wandering"; title: qsTr("Walk around"); enabled: root.isOn(alive) }
        Amount { key: "companions.walkSpeed"; title: qsTr("Walking speed"); from: 0.4; to: 2.5; enabled: root.isOn(walking) }
        Amount { key: "companions.wanderDistance"; title: qsTr("Walking distance"); from: 0.25; to: 4; enabled: root.isOn(walking) }
    }
    Section {
        name: "behaviour"
        title: qsTr("Sleep")
        Flag { id: napping; key: "companions.naps"; title: qsTr("Take naps"); enabled: root.isOn(alive) }
        Amount { key: "companions.napLength"; title: qsTr("Nap length"); from: 0.25; to: 4; enabled: root.isOn(napping) }
        Amount { key: "companions.stamina"; title: qsTr("Stamina"); note: qsTr("How long they go before they tire."); from: 0.25; to: 4 }
        Flag { id: nights; key: "companions.sleepyAtNight"; title: qsTr("Get sleepy at night"); enabled: root.isOn(napping) }
        SettingRow {
            id: hours
            readonly property var choices: Array.from({ length: 24 }, (_, hour) => ({ label: new Date(2000, 0, 1, hour).toLocaleTimeString(Qt.locale(), Locale.ShortFormat), value: hour }))
            readonly property var keys: ["companions.nightStart", "companions.nightEnd"]
            title: qsTr("Night hours")
            enabled: root.isOn(nights)
            resettable: true
            changed: root.runtime.connected && keys.some(key => root.values[key] !== root.runtime.defaults[key])
            onReset: keys.forEach(key => root.runtime.setSetting(key, root.runtime.defaults[key]))
            Choice { implicitWidth: 104; model: hours.choices; source: root.values[hours.keys[0]]; onChosen: (value) => root.runtime.setSetting(hours.keys[0], value); Accessible.name: qsTr("Night begins") }
            TextLabel { text: qsTr("to"); color: Theme.secondary; opacity: hours.enabled ? 1 : 0.5 }
            Choice { implicitWidth: 104; model: hours.choices; source: root.values[hours.keys[1]]; onChosen: (value) => root.runtime.setSetting(hours.keys[1], value); Accessible.name: qsTr("Night ends") }
        }
    }

    Heading { name: "interaction" }
    Section {
        name: "interaction"
        title: qsTr("Pointer")
        Flag { id: aware; key: "companions.cursorAwareness"; title: qsTr("Look at the pointer") }
        Amount { key: "interaction.noticeDistance"; title: qsTr("Notice it from"); note: qsTr("How far away the pointer can be."); from: 0.25; to: 4; enabled: root.isOn(aware) }
        Amount { key: "interaction.attention"; title: qsTr("Lose interest after"); note: qsTr("Once the pointer stops moving."); from: 0.5; to: 60; step: 0.5; factor: 1; decimals: 1; suffix: " s"; enabled: root.isOn(aware) }
        Flag { key: "companions.followCursor"; title: qsTr("Follow the pointer sometimes"); enabled: root.isOn(aware) && root.isOn(walking) }
    }
    Section {
        name: "interaction"
        title: qsTr("Clicking and petting")
        Flag { id: pokes; key: "interaction.poking"; title: qsTr("React to clicks") }
        Amount { key: "interaction.patience"; title: qsTr("Patience"); note: qsTr("How many pokes it takes to annoy them."); from: 0.25; to: 5; enabled: root.isOn(pokes) }
        Flag { key: "interaction.doubleClick"; title: qsTr("React to double-clicks") }
        Flag { id: pets; key: "interaction.petting"; title: qsTr("Enjoy petting") }
        Amount { key: "interaction.petEffort"; title: qsTr("Stroking needed"); from: 0.25; to: 3; enabled: root.isOn(pets) }
    }
    Section {
        name: "interaction"
        title: qsTr("Picking up")
        Flag { id: lifts; key: "interaction.pickingUp"; title: qsTr("Can be picked up") }
        Amount { key: "interaction.holdDelay"; title: qsTr("Hold to pick up"); note: qsTr("How long to press without moving."); from: 0.05; to: 2; step: 0.01; factor: 1000; suffix: " ms"; enabled: root.isOn(lifts) }
        Amount { key: "interaction.dragDistance"; title: qsTr("Drag to pick up"); note: qsTr("How far to move while pressing."); from: 2; to: 60; step: 1; factor: 1; suffix: " px"; enabled: root.isOn(lifts) }
    }

    Heading { name: "physics" }
    Section {
        name: "physics"
        title: qsTr("Flying")
        Amount { key: "physics.gravity"; title: qsTr("Gravity"); from: 0.1; to: 4 }
        Amount { key: "physics.throwStrength"; title: qsTr("Throw strength"); to: 4 }
        Amount { key: "physics.topSpeed"; title: qsTr("Top speed"); from: 0.2; to: 2 }
        Amount { key: "physics.airResistance"; title: qsTr("Air resistance"); to: 10 }
        Amount { key: "physics.tumble"; title: qsTr("Tumbling"); note: qsTr("How much throws and landings spin them."); to: 3 }
    }
    Section {
        name: "physics"
        title: qsTr("Landing")
        Amount { key: "physics.bounce"; title: qsTr("Bounce"); to: 3 }
        Amount { key: "physics.grip"; title: qsTr("Grip"); note: qsTr("Lower values make the floor slippery."); from: 0.1; to: 3 }
    }
    Section {
        name: "physics"
        title: qsTr("Softness")
        Amount { key: "physics.wobble"; title: qsTr("Wobble"); to: 2.5; enabled: root.lively }
        Amount { key: "physics.limbSwing"; title: qsTr("Limb swing"); note: root.values["performance.reducedMotion"] === true ? qsTr("Reduced motion is on.") : ""; to: 2; enabled: root.lively }
    }

    Heading { name: "effects" }
    Section {
        name: "effects"
        title: qsTr("Particles")
        Flag { id: particles; key: "performance.particles"; title: qsTr("Show effects"); enabled: root.lively }
        Flag { key: "effects.hearts"; title: qsTr("Hearts"); enabled: root.isOn(particles) }
        Flag { key: "effects.stars"; title: qsTr("Stars"); enabled: root.isOn(particles) }
        Flag { key: "effects.dust"; title: qsTr("Dust"); enabled: root.isOn(particles) }
        Flag { key: "effects.snoozes"; title: qsTr("Snoozing"); enabled: root.isOn(particles) }
        Amount { key: "effects.amount"; title: qsTr("Amount"); from: 0.25; to: 3; enabled: root.isOn(particles) }
        Amount { key: "effects.size"; title: qsTr("Effect size"); from: 0.5; to: 2; enabled: root.isOn(particles) }
    }
    Section {
        name: "effects"
        title: qsTr("Shadows and motion")
        Flag { id: shadows; key: "companions.shadows"; title: qsTr("Shadows") }
        Amount { key: "effects.shadowStrength"; title: qsTr("Shadow strength"); from: 0.1; to: 1; enabled: root.isOn(shadows) }
        Flag { key: "performance.reducedMotion"; title: qsTr("Reduced motion"); note: qsTr("No wobbling, squashing or particles.") }
    }

    Heading { name: "performance" }
    Section {
        name: "performance"
        Options { key: "performance.frameLimit"; title: qsTr("Frame rate in motion"); choices: [{ label: qsTr("Match the display"), value: 0 }].concat([240, 165, 144, 120, 90, 75, 60, 45, 30, 24].map(rate => ({ label: rate + " fps", value: rate }))) }
        Rate { key: "performance.restingFrameRate"; title: qsTr("Frame rate at rest"); from: 10; to: 60 }
        Rate { key: "performance.sleepingFrameRate"; title: qsTr("Frame rate asleep"); note: qsTr("Never above the rate at rest."); from: 4; to: 60 }
        Flag { id: saver; key: "performance.batterySaver"; title: qsTr("Save battery"); note: qsTr("Slows down while unplugged.") }
        Rate { key: "performance.batteryFrameRate"; title: qsTr("Frame rate on battery"); from: 15; to: 120; enabled: root.isOn(saver) }
        Flag { key: "performance.hardwareAcceleration"; title: qsTr("Use the graphics card"); note: qsTr("Applies the next time DeskBud starts.") }
        SettingRow {
            visible: root.runtime.connected && root.runtime.usage.cpu !== undefined
            title: qsTr("In use now")
            TextLabel { color: Theme.secondary; font.features: { "tnum": 1 } text: qsTr("%1% processor, %2 MB memory").arg((root.runtime.usage.cpu ?? 0).toFixed(1)).arg(root.runtime.usage.memory ?? 0) }
        }
    }

    Heading { name: "about" }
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
