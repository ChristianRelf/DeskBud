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
    bool autonomousMovement = true;
    bool cursorAwareness = true;
    bool particles = true;
    bool reducedMotion = false;
    bool hardwareAcceleration = true;
    bool batterySaver = true;
    int frameLimit = 0;          // 0 follows the display.
    double defaultScale = 1.0;
    double gravity = 1.0;
    double throwStrength = 1.0;
    double bounce = 1.0;

    bool operator==(const Settings&) const = default;

    // Calls visit(key, field, min, max) for each setting; limits only apply to numbers.
    template <typename Self, typename Visitor>
    static void forEach(Self& s, Visitor&& visit)
    {
        visit("desktop.alwaysOnTop", s.alwaysOnTop, 0, 1);
        visit("desktop.clickThrough", s.clickThrough, 0, 1);
        visit("desktop.hideInFullscreen", s.hideInFullscreen, 0, 1);
        visit("companions.autonomousMovement", s.autonomousMovement, 0, 1);
        visit("companions.cursorAwareness", s.cursorAwareness, 0, 1);
        visit("companions.defaultScale", s.defaultScale, 0.3, 4);
        visit("performance.particles", s.particles, 0, 1);
        visit("performance.reducedMotion", s.reducedMotion, 0, 1);
        visit("performance.hardwareAcceleration", s.hardwareAcceleration, 0, 1);
        visit("performance.batterySaver", s.batterySaver, 0, 1);
        visit("performance.frameLimit", s.frameLimit, 0, 480);
        visit("physics.gravity", s.gravity, 0.1, 4);
        visit("physics.throwStrength", s.throwStrength, 0, 4);
        visit("physics.bounce", s.bounce, 0, 3);
    }

    // Stores the value if the key exists and the type and range are valid.
    bool assign(const QString& key, const QJsonValue& value);
    [[nodiscard]] QJsonObject toJson() const;
};

} // namespace deskbud
