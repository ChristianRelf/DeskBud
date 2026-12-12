pragma Singleton

import QtQuick

// Where the user is in Studio. Pages and the sidebar both read and change it.
QtObject {
    property string page: "home"
    property string editorTab: "look"
    property string settingsSection: "appearance"
    property string budId // The active Bud being looked at.

    // Handled by the main window, which may need to ask about unsaved work first.
    signal editRequested(string characterId)
    signal createRequested(bool surprise)
    signal saveRequested
    signal spawnRequested(string characterId, string name)
    signal searchRequested

    readonly property var editorTabs: [
        { name: "look", label: qsTr("Look"), icon: "look" },
        { name: "parts", label: qsTr("Parts"), icon: "layers" },
        { name: "personality", label: qsTr("Personality"), icon: "heart" },
        { name: "motion", label: qsTr("Motion"), icon: "movement" },
        { name: "details", label: qsTr("Details"), icon: "info" }
    ]
    readonly property var settingsSections: [
        { name: "appearance", label: qsTr("Appearance"), icon: "look" },
        { name: "desktop", label: qsTr("Desktop"), icon: "desktop" },
        { name: "behaviour", label: qsTr("Behaviour"), icon: "heart" },
        { name: "physics", label: qsTr("Physics"), icon: "gravity" },
        { name: "performance", label: qsTr("Performance"), icon: "gauge" },
        { name: "about", label: qsTr("Privacy and about"), icon: "shield" }
    ]

    // Every setting by name, so that search can lead to its section.
    readonly property var settingNames: ({
        appearance: [qsTr("Theme"), qsTr("Accent colour"), qsTr("Animations"), qsTr("Compact sidebar"), qsTr("Open on")],
        desktop: [qsTr("Start with your computer"), qsTr("Stay above other windows"), qsTr("Let clicks pass through"), qsTr("Stay on the main screen"),
                  qsTr("Step aside for full-screen apps"), qsTr("Hide from screen sharing"), qsTr("Opacity")],
        behaviour: [qsTr("Act on their own"), qsTr("Liveliness"), qsTr("Walking speed"), qsTr("Look at the pointer"), qsTr("Follow the pointer sometimes"),
                    qsTr("Take naps"), qsTr("Get sleepy at night"), qsTr("Size of new Buds")],
        physics: [qsTr("Gravity"), qsTr("Throw strength"), qsTr("Bounce"), qsTr("Wobble")],
        performance: [qsTr("Frame rate in motion"), qsTr("Frame rate at rest"), qsTr("Save battery"), qsTr("Hearts, dust and sparkles"), qsTr("Shadows"),
                      qsTr("Reduced motion"), qsTr("Use the graphics card")],
        about: [qsTr("Your data"), qsTr("Version"), qsTr("Reset all settings")]
    })

    // Accepts "page", "page/section" and "edit:<character id>".
    function open(destination) {
        if (destination.startsWith("edit:")) return editRequested(destination.slice(5))
        const [name, section] = destination.split("/")
        if (name === "settings" && section) settingsSection = section
        if (name === "editor" && section) editorTab = section
        if (name === "active" && section) budId = section
        page = name
    }
}
