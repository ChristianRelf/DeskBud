#pragma once

#include <QString>
#include <QStringList>

namespace deskbud {

// Where this user's settings, characters and logs live. DESKBUD_DATA_DIR keeps development and test
// runs away from the user's own Buds. The runtime and Studio must agree on everything here.
struct DataDirectory {
    QString path;

    [[nodiscard]] static DataDirectory locate();

    [[nodiscard]] QString characters() const;        // Created or installed by the user.
    [[nodiscard]] QString staging() const;
    [[nodiscard]] QStringList characterSearchPath() const;
    [[nodiscard]] QString animations() const;        // Packs added to the Workshop.
    [[nodiscard]] QStringList animationSearchPath() const;
    // Local socket names, unique to this directory so separate profiles never talk to each other.
    [[nodiscard]] QString socketName(const QString& purpose) const;
};

} // namespace deskbud
