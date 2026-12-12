import QtQuick

// The soft backdrop behind previews.
Rectangle {
    radius: Theme.radiusLarge
    border.color: Theme.border
    gradient: Gradient {
        GradientStop { position: 0; color: Theme.stageTop }
        GradientStop { position: 1; color: Theme.stageBottom }
    }
}
