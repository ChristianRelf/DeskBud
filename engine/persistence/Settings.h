#pragma once

#include <QJsonObject>
#include <QJsonValue>
#include <QString>

#include <type_traits>

namespace deskbud {

// Every user setting the runtime understands, with its default.
struct Settings {
    bool alwaysOnTop = true;
    bool clickThrough = false;
    bool hideInFullscreen = true;
    bool hideInRecordings = false;
    bool mainMonitorOnly = false;
    double opacity = 1.0;
    bool autonomousMovement = true;
    bool cursorAwareness = true;
    bool followCursor = true;
    bool naps = true;
    bool sleepyAtNight = true;
    bool shadows = true;
    double liveliness = 1.0;     // How soon a Bud finds something new to do.
    double walkSpeed = 1.0;
    bool particles = true;
    bool reducedMotion = false;
    bool hardwareAcceleration = true;
    bool batterySaver = true;
    int frameLimit = 0;          // 0 follows the display.
    int restingFrameRate = 24;
    double defaultScale = 1.0;
    double gravity = 1.0;
    double throwStrength = 1.0;
    double bounce = 1.0;
    double wobble = 1.0;

    bool operator==(const Settings&) const = default;

    // Calls visit(key, field, min, max) for each setting; limits only apply to numbers.
    template <typename Self, typename Visitor>
    static void forEach(Self& s, Visitor&& visit)
    {
        visit("desktop.alwaysOnTop", s.alwaysOnTop, 0, 1);
        visit("desktop.clickThrough", s.clickThrough, 0, 1);
        visit("desktop.hideInFullscreen", s.hideInFullscreen, 0, 1);
        visit("desktop.hideInRecordings", s.hideInRecordings, 0, 1);
        visit("desktop.mainMonitorOnly", s.mainMonitorOnly, 0, 1);
        visit("desktop.opacity", s.opacity, 0.2, 1);
        visit("companions.autonomousMovement", s.autonomousMovement, 0, 1);
        visit("companions.cursorAwareness", s.cursorAwareness, 0, 1);
        visit("companions.followCursor", s.followCursor, 0, 1);
        visit("companions.naps", s.naps, 0, 1);
        visit("companions.sleepyAtNight", s.sleepyAtNight, 0, 1);
        visit("companions.shadows", s.shadows, 0, 1);
        visit("companions.liveliness", s.liveliness, 0.25, 3);
        visit("companions.walkSpeed", s.walkSpeed, 0.4, 2.5);
        visit("companions.defaultScale", s.defaultScale, 0.3, 4);
        visit("performance.particles", s.particles, 0, 1);
        visit("performance.reducedMotion", s.reducedMotion, 0, 1);
        visit("performance.hardwareAcceleration", s.hardwareAcceleration, 0, 1);
        visit("performance.batterySaver", s.batterySaver, 0, 1);
        visit("performance.frameLimit", s.frameLimit, 0, 480);
        visit("performance.restingFrameRate", s.restingFrameRate, 10, 60);
        visit("physics.gravity", s.gravity, 0.1, 4);
        visit("physics.throwStrength", s.throwStrength, 0, 4);
        visit("physics.bounce", s.bounce, 0, 3);
        visit("physics.wobble", s.wobble, 0, 2.5);
    }

    // Stores the value if the key exists and the type and range are valid.
    bool assign(const QString& key, const QJsonValue& value);
    [[nodiscard]] QJsonObject toJson() const;
};

} // namespace deskbud
