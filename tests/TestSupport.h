#pragma once

#include "assets/CharacterLoader.h"
#include "physics/DesktopSpace.h"

#include <QTest>

namespace deskbud::test {

inline QString bubDirectory() { return QStringLiteral(DESKBUD_RESOURCES "/characters/bub"); }

inline CharacterPtr bub()
{
    static const CharacterPtr character = [] {
        auto loaded = loadCharacter(bubDirectory());
        if (!loaded) qFatal("%s", qPrintable(loaded.error().message));
        return *loaded;
    }();
    return character;
}

inline Monitor monitor(const char* id, Rect bounds, float taskbar = 48.0f, bool primary = false)
{
    return {.id = QString::fromLatin1(id),
            .bounds = bounds,
            .workArea = {bounds.left, bounds.top, bounds.right, bounds.bottom - taskbar},
            .scale = 1.0f,
            .refreshRate = 60.0f,
            .primary = primary};
}

inline DesktopSpace singleMonitor() { return DesktopSpace({monitor("main", {0, 0, 1920, 1080}, 48, true)}); }

// A tall primary with a shorter neighbour, so the floor drops when walking right to left.
inline DesktopSpace unevenMonitors()
{
    return DesktopSpace({monitor("main", {0, 0, 2560, 1440}, 48, true), monitor("side", {2560, 0, 4480, 1080})});
}

} // namespace deskbud::test
