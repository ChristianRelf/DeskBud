import QtQml
import QtQuick

// The things a Bud can be asked to do, from a list of { slot, label }.
ActionMenu {
    id: menu

    property var characterActions: []
    signal chosen(string action)

    Instantiator {
        model: menu.characterActions
        delegate: ActionItem {
            required property var modelData
            text: modelData.label
            onTriggered: menu.chosen(modelData.slot)
        }
        onObjectAdded: (index, item) => menu.insertItem(index, item)
        onObjectRemoved: (index, item) => menu.removeItem(item)
    }
}
