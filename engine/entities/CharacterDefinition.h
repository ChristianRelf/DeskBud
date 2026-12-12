#pragma once

#include "animation/AnimationClip.h"
#include "behaviours/Brain.h"
#include "behaviours/Personality.h"
#include "entities/Rig.h"
#include "physics/BodySimulation.h"

#include <QHash>
#include <QString>

#include <map>
#include <memory>
#include <vector>

namespace deskbud {

struct MenuAction {
    QString slot;
    QString label;
};

struct BlinkSettings {
    float minInterval = 2.2f;
    float maxInterval = 6.5f;
    float doubleChance = 0.15f;
};

struct InteractionSettings {
    bool draggable = true;
    bool pettable = true;
    bool pokeable = true;
    float petRegion = 0.6f;       // Fraction of the height, from the top, that responds to petting.
    QString doubleClickAction;
    float gazeRange = 420.0f;     // Units at which the gaze reaches full deflection.
};

// Everything that defines a character, loaded once and shared by all of its companions.
struct CharacterDefinition {
    QString id;
    QString name;
    QString creator;
    QString description;
    QString version;

    Rig rig;
    PhysicsSettings physics;
    Personality personality;
    BlinkSettings blink;
    InteractionSettings interaction;
    std::vector<BehaviourRule> behaviours;
    std::vector<MenuAction> menuActions;

    std::map<QString, AnimationClip> clips; // Node-based so clip addresses stay valid.
    QHash<QString, std::vector<const AnimationClip*>> actionSlots; // Slot to interchangeable clips.
    QHash<QString, QString> fallbacks;

    CharacterDefinition() = default;
    CharacterDefinition(const CharacterDefinition&) = delete;
    CharacterDefinition& operator=(const CharacterDefinition&) = delete;

    // Follows fallbacks until a slot with clips is found; null when there is none.
    [[nodiscard]] const std::vector<const AnimationClip*>* clipsFor(const QString& slot) const
    {
        QString current = slot;
        for (int depth = 0; depth < 8; ++depth) {
            if (const auto it = actionSlots.constFind(current); it != actionSlots.constEnd() && !it->empty()) return &*it;
            const auto next = fallbacks.constFind(current);
            if (next == fallbacks.constEnd()) return nullptr;
            current = *next;
        }
        return nullptr;
    }
};

using CharacterPtr = std::shared_ptr<const CharacterDefinition>;

} // namespace deskbud
