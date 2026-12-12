pragma Singleton

import QtQuick

// Ready-made and random starting points for new looks and personalities.
QtObject {
    id: root

    readonly property var palettes: [
        { label: qsTr("Cloud"), body: "#ffffff", cheeks: "#ff9db4", eyes: "#2a2432", mouth: "#6e3547" },
        { label: qsTr("Lavender"), body: "#d9ccff", cheeks: "#ff9ccb", eyes: "#2d2350", mouth: "#5d2f5c" },
        { label: qsTr("Mint"), body: "#c4f2dc", cheeks: "#ffab9c", eyes: "#1c3a35", mouth: "#5c3a3f" },
        { label: qsTr("Peach"), body: "#ffd9bf", cheeks: "#ff8f8f", eyes: "#40241f", mouth: "#7a3236" },
        { label: qsTr("Sky"), body: "#c3e2ff", cheeks: "#ffa3bd", eyes: "#1d2d4d", mouth: "#52355a" },
        { label: qsTr("Butter"), body: "#fff0b3", cheeks: "#ffab7d", eyes: "#3d3018", mouth: "#7a4130" },
        { label: qsTr("Rose"), body: "#ffc9d9", cheeks: "#ff7fa5", eyes: "#431f33", mouth: "#7a2b47" },
        { label: qsTr("Slime"), body: "#b8ec7d", cheeks: "#f5d04c", eyes: "#22361a", mouth: "#4c4a1f" },
        { label: qsTr("Cocoa"), body: "#b98f74", cheeks: "#f0907f", eyes: "#2b1a14", mouth: "#4f211f" },
        { label: qsTr("Midnight"), body: "#6b70a8", cheeks: "#d18ae0", eyes: "#171430", mouth: "#2a2345" }
    ]
    readonly property var personalities: [
        { label: qsTr("Sweet"), traits: { energy: 50, curiosity: 60, affection: 92, mischief: 15, laziness: 45, confidence: 50, sociability: 85, clinginess: 72, clumsiness: 40, playfulness: 60, irritability: 10, independence: 25 } },
        { label: qsTr("Energetic"), traits: { energy: 95, curiosity: 75, affection: 65, mischief: 50, laziness: 8, confidence: 75, sociability: 80, clinginess: 45, clumsiness: 50, playfulness: 92, irritability: 25, independence: 50 } },
        { label: qsTr("Sleepy"), traits: { energy: 15, curiosity: 30, affection: 65, mischief: 12, laziness: 95, confidence: 45, sociability: 45, clinginess: 40, clumsiness: 55, playfulness: 25, irritability: 30, independence: 50 } },
        { label: qsTr("Cheeky"), traits: { energy: 72, curiosity: 80, affection: 45, mischief: 95, laziness: 25, confidence: 85, sociability: 65, clinginess: 35, clumsiness: 35, playfulness: 90, irritability: 35, independence: 65 } },
        { label: qsTr("Shy"), traits: { energy: 40, curiosity: 55, affection: 60, mischief: 12, laziness: 50, confidence: 10, sociability: 15, clinginess: 30, clumsiness: 60, playfulness: 35, irritability: 15, independence: 60 } },
        { label: qsTr("Grumpy"), traits: { energy: 35, curiosity: 35, affection: 25, mischief: 35, laziness: 65, confidence: 70, sociability: 15, clinginess: 8, clumsiness: 30, playfulness: 15, irritability: 92, independence: 88 } }
    ]

    function between(low, high) { return low + Math.random() * (high - low) }
    function hex(hue, saturation, lightness) { return Qt.hsla((hue + 1) % 1, saturation, lightness, 1).toString() }

    // Soft bodies with dark eyes of a related hue always read well.
    function randomPalette() {
        const hue = Math.random()
        return { body: hex(hue, between(0.45, 0.95), between(0.74, 0.9)), cheeks: hex(between(-0.07, 0.05), between(0.75, 1), between(0.7, 0.8)),
                 eyes: hex(hue + between(-0.08, 0.08), between(0.2, 0.45), between(0.12, 0.2)), mouth: hex(between(-0.06, 0.02), 0.38, between(0.26, 0.34)) }
    }
    function randomTraits() {
        const traits = {}
        for (const name in personalities[0].traits) traits[name] = Math.round((Math.random() + Math.random()) * 50)
        return traits
    }
    function surprise(editor) {
        editor.applyPalette(randomPalette())
        editor.applyTraits(randomTraits())
        const onTop = editor.partTemplates.filter(t => t.id !== "glasses" && t.id !== "tail")
        editor.addPart(onTop[Math.floor(Math.random() * onTop.length)].id)
        if (Math.random() < 0.25) editor.addPart("glasses")
        if (Math.random() < 0.3) editor.addPart("tail")
        editor.selected = ""
    }
}
