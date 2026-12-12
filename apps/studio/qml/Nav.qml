pragma Singleton

import QtQuick

// Where the user is in Studio. Pages and the sidebar both read and change it.
QtObject {
    property string page: "home"
    property string editorTab: "look"
    property string animationTab: "library"
    property string settingsSection: "appearance" // The one in view.
    property string budId // The active Bud being looked at.

    // Handled by the main window, which may need to ask about unsaved work first.
    signal editRequested(string characterId, string page)
    signal createRequested(bool surprise, string destination) // "animate" goes on to the Animation Studio.
    signal animationNameRequested(string current) // Nothing for a new animation.
    signal addPackRequested(string packId, string characterId)
    signal importRequested
    signal shareRequested(string kind, string id, string name) // "bud" or "animations".
    signal saveRequested
    signal spawnRequested(string characterId, string name)
    signal searchRequested
    signal settingRequested(string section, string title) // Scrolls there; without a title, to the top of the section.

    readonly property var editorTabs: [
        { name: "look", label: qsTr("Look"), icon: "look" },
        { name: "parts", label: qsTr("Parts"), icon: "layers" },
        { name: "personality", label: qsTr("Personality"), icon: "heart" },
        { name: "motion", label: qsTr("Motion"), icon: "movement" },
        { name: "details", label: qsTr("Details"), icon: "info" }
    ]
    readonly property var animationTabs: [
        { name: "library", label: qsTr("Library"), icon: "folder" },
        { name: "pose", label: qsTr("Pose"), icon: "move" },
        { name: "settings", label: qsTr("Options"), icon: "settings" }
    ]
    readonly property var settingsSections: [
        { name: "appearance", label: qsTr("Appearance"), icon: "look" },
        { name: "desktop", label: qsTr("Desktop"), icon: "desktop" },
        { name: "behaviour", label: qsTr("Behaviour"), icon: "heart" },
        { name: "interaction", label: qsTr("Interaction"), icon: "clickthrough" },
        { name: "physics", label: qsTr("Physics"), icon: "gravity" },
        { name: "effects", label: qsTr("Effects"), icon: "sparkle" },
        { name: "performance", label: qsTr("Performance"), icon: "gauge" },
        { name: "about", label: qsTr("Privacy and about"), icon: "shield" }
    ]

    // Every setting by name, so that search can lead to its section.
    readonly property var settingNames: ({
        appearance: [qsTr("Theme"), qsTr("Accent colour"), qsTr("Compact sidebar"), qsTr("Open on"), qsTr("Animations"), qsTr("Animation speed"),
                     qsTr("Tooltips"), qsTr("Tooltip delay")],
        desktop: [qsTr("Start with your computer"), qsTr("Stay above other windows"), qsTr("Let clicks pass through"), qsTr("Stay on the main screen"),
                  qsTr("Step aside for full-screen apps"), qsTr("Hide from screen sharing"), qsTr("Opacity"), qsTr("Opacity while asleep"),
                  qsTr("Height above the taskbar"), qsTr("Size of new Buds"), qsTr("Size variety")],
        behaviour: [qsTr("Act on their own"), qsTr("Liveliness"), qsTr("Perform tricks"), qsTr("Blinking"), qsTr("Walk around"), qsTr("Walking speed"),
                    qsTr("Walking distance"), qsTr("Take naps"), qsTr("Nap length"), qsTr("Stamina"), qsTr("Get sleepy at night"), qsTr("Night hours")],
        interaction: [qsTr("Look at the pointer"), qsTr("Notice it from"), qsTr("Lose interest after"), qsTr("Follow the pointer sometimes"),
                      qsTr("React to clicks"), qsTr("Patience"), qsTr("React to double-clicks"), qsTr("Enjoy petting"), qsTr("Stroking needed"),
                      qsTr("Can be picked up"), qsTr("Hold to pick up"), qsTr("Drag to pick up")],
        physics: [qsTr("Gravity"), qsTr("Throw strength"), qsTr("Top speed"), qsTr("Air resistance"), qsTr("Bounce"), qsTr("Grip"), qsTr("Tumbling"),
                  qsTr("Wobble"), qsTr("Limb swing")],
        effects: [qsTr("Show effects"), qsTr("Hearts"), qsTr("Stars"), qsTr("Dust"), qsTr("Snoozing"), qsTr("Amount"), qsTr("Effect size"),
                  qsTr("Shadows"), qsTr("Shadow strength"), qsTr("Reduced motion")],
        performance: [qsTr("Frame rate in motion"), qsTr("Frame rate at rest"), qsTr("Frame rate asleep"), qsTr("Save battery"), qsTr("Frame rate on battery"),
                      qsTr("Use the graphics card")],
        about: [qsTr("Your data"), qsTr("Version"), qsTr("Reset all settings")]
    })

    // Accepts "page", "page/section", "settings/section/setting", "edit:<character id>", "animate:<character id>" and "import:<file>".
    function open(destination) {
        if (destination.startsWith("edit:")) return editRequested(destination.slice(5), "editor")
        if (destination.startsWith("animate:")) return editRequested(destination.slice(8), "animation")
        const [name, section, title] = destination.split("/")
        if (name === "settings" && section) {
            settingsSection = section
            settingRequested(section, title ?? "")
        }
        if (name === "editor" && section) editorTab = section
        if (name === "animation" && section) animationTab = section
        if (name === "active" && section) budId = section
        page = name
    }
}
