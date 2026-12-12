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
    double sleepOpacity = 1.0;   // Multiplies the opacity of Buds that are asleep.
    int floorGap = 0;            // Pixels between the taskbar and their feet, before display scaling.
    bool autonomousMovement = true;
    bool cursorAwareness = true;
    bool followCursor = true;
    bool naps = true;
    bool sleepyAtNight = true;
    bool shadows = true;
    double liveliness = 1.0;     // How soon a Bud finds something new to do.
    double walkSpeed = 1.0;
    bool wandering = true;
    double wanderDistance = 1.0;
    bool tricks = true;          // Waves, dances and the like without being asked.
    double stamina = 1.0;        // How long they stay awake.
    double napLength = 1.0;
    int nightStart = 22;         // Hours of the day.
    int nightEnd = 6;
    double blinking = 1.0;
    double noticeDistance = 1.0;
    double attention = 3.5;      // Seconds a still pointer stays interesting.
    bool poking = true;
    bool petting = true;
    bool pickingUp = true;
    bool doubleClick = true;
    double patience = 1.0;       // Pokes they put up with.
    double petEffort = 1.0;
    double holdDelay = 0.2;      // Seconds before a still press picks them up.
    int dragDistance = 6;        // Pixels before a press picks them up.
    bool particles = true;
    bool hearts = true;
    bool dust = true;
    bool stars = true;
    bool snoozes = true;
    double effectAmount = 1.0;
    double effectSize = 1.0;
    double shadowStrength = 1.0;
    bool reducedMotion = false;
    bool hardwareAcceleration = true;
    bool batterySaver = true;
    int frameLimit = 0;          // 0 follows the display.
    int restingFrameRate = 24;
    int sleepingFrameRate = 12;
    int batteryFrameRate = 30;   // Only while saving battery.
    double defaultScale = 1.0;
    double sizeVariety = 0.0;    // How far new Buds may stray from the default size.
    double gravity = 1.0;
    double throwStrength = 1.0;
    double bounce = 1.0;
    double wobble = 1.0;
    double airResistance = 1.0;
    double grip = 1.0;
    double tumble = 1.0;
    double topSpeed = 1.0;
    double limbSwing = 1.0;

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
        visit("desktop.sleepOpacity", s.sleepOpacity, 0.1, 1);
        visit("desktop.floorGap", s.floorGap, 0, 400);
        visit("companions.autonomousMovement", s.autonomousMovement, 0, 1);
        visit("companions.cursorAwareness", s.cursorAwareness, 0, 1);
        visit("companions.followCursor", s.followCursor, 0, 1);
        visit("companions.naps", s.naps, 0, 1);
        visit("companions.sleepyAtNight", s.sleepyAtNight, 0, 1);
        visit("companions.shadows", s.shadows, 0, 1);
        visit("companions.liveliness", s.liveliness, 0.25, 3);
        visit("companions.walkSpeed", s.walkSpeed, 0.4, 2.5);
        visit("companions.wandering", s.wandering, 0, 1);
        visit("companions.wanderDistance", s.wanderDistance, 0.25, 4);
        visit("companions.tricks", s.tricks, 0, 1);
        visit("companions.stamina", s.stamina, 0.25, 4);
        visit("companions.napLength", s.napLength, 0.25, 4);
        visit("companions.nightStart", s.nightStart, 0, 23);
        visit("companions.nightEnd", s.nightEnd, 0, 23);
        visit("companions.blinking", s.blinking, 0.25, 3);
        visit("companions.defaultScale", s.defaultScale, 0.3, 4);
        visit("companions.sizeVariety", s.sizeVariety, 0, 0.6);
        visit("interaction.noticeDistance", s.noticeDistance, 0.25, 4);
        visit("interaction.attention", s.attention, 0.5, 60);
        visit("interaction.poking", s.poking, 0, 1);
        visit("interaction.petting", s.petting, 0, 1);
        visit("interaction.pickingUp", s.pickingUp, 0, 1);
        visit("interaction.doubleClick", s.doubleClick, 0, 1);
        visit("interaction.patience", s.patience, 0.25, 5);
        visit("interaction.petEffort", s.petEffort, 0.25, 3);
        visit("interaction.holdDelay", s.holdDelay, 0.05, 2);
        visit("interaction.dragDistance", s.dragDistance, 2, 60);
        visit("effects.hearts", s.hearts, 0, 1);
        visit("effects.dust", s.dust, 0, 1);
        visit("effects.stars", s.stars, 0, 1);
        visit("effects.snoozes", s.snoozes, 0, 1);
        visit("effects.amount", s.effectAmount, 0.25, 3);
        visit("effects.size", s.effectSize, 0.5, 2);
        visit("effects.shadowStrength", s.shadowStrength, 0.1, 1);
        visit("performance.particles", s.particles, 0, 1);
        visit("performance.reducedMotion", s.reducedMotion, 0, 1);
        visit("performance.hardwareAcceleration", s.hardwareAcceleration, 0, 1);
        visit("performance.batterySaver", s.batterySaver, 0, 1);
        visit("performance.frameLimit", s.frameLimit, 0, 480);
        visit("performance.restingFrameRate", s.restingFrameRate, 10, 60);
        visit("performance.sleepingFrameRate", s.sleepingFrameRate, 4, 60);
        visit("performance.batteryFrameRate", s.batteryFrameRate, 15, 120);
        visit("physics.gravity", s.gravity, 0.1, 4);
        visit("physics.throwStrength", s.throwStrength, 0, 4);
        visit("physics.bounce", s.bounce, 0, 3);
        visit("physics.wobble", s.wobble, 0, 2.5);
        visit("physics.airResistance", s.airResistance, 0, 10);
        visit("physics.grip", s.grip, 0.1, 3);
        visit("physics.tumble", s.tumble, 0, 3);
        visit("physics.topSpeed", s.topSpeed, 0.2, 2);
        visit("physics.limbSwing", s.limbSwing, 0, 2);
    }

    // Stores the value if the key exists and the type and range are valid.
    bool assign(const QString& key, const QJsonValue& value);
    [[nodiscard]] bool isNight(int hour) const; // The night usually runs past midnight.
    [[nodiscard]] QJsonObject toJson() const;
};

} // namespace deskbud
