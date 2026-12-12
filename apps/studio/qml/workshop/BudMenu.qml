import QtQml
import QtQuick
import DeskBud.Backend

// Chooses one of the user's Buds. The one being edited comes first.
ActionMenu {
    id: menu

    signal chosen(string characterId)

    onAboutToShow: {
        const editor = Studio.editor
        const list = editor.open ? [{ id: editor.characterId, name: editor.details.name, icon: "edit" }] : []
        for (let row = 0; row < Studio.catalog.count; ++row) {
            const bud = Studio.catalog.entry(row)
            if (bud.valid && !(editor.open && bud.id === editor.characterId)) list.push({ id: bud.id, name: bud.name, icon: "buds" })
        }
        buds.model = list
    }
    Instantiator {
        id: buds
        model: []
        delegate: ActionItem {
            required property var modelData
            text: modelData.name
            iconName: modelData.icon
            onTriggered: menu.chosen(modelData.id)
        }
        onObjectAdded: (index, item) => menu.insertItem(index, item)
        onObjectRemoved: (index, item) => menu.removeItem(item)
    }
}
