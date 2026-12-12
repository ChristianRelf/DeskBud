#pragma once

#include "core/Error.h"
#include "entities/Companion.h"
#include "persistence/Settings.h"

#include <QSqlDatabase>

#include <vector>

namespace deskbud {

// Settings and companions in a local SQLite file. Nothing leaves the computer.
class Database {
public:
    // Opens or creates the database; ":memory:" is accepted for tests.
    [[nodiscard]] static Result<std::unique_ptr<Database>> open(const QString& path);
    ~Database();
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    [[nodiscard]] Settings loadSettings() const;
    Result<void> saveSettings(const Settings& settings);

    [[nodiscard]] std::vector<CompanionState> loadCompanions() const;
    // Replaces the stored set of active companions in one transaction.
    Result<void> saveCompanions(const std::vector<CompanionState>& companions);

private:
    explicit Database(QString connection) : m_connection(std::move(connection)) {}
    [[nodiscard]] QSqlDatabase handle() const { return QSqlDatabase::database(m_connection, false); }
    Result<void> migrate();

    QString m_connection;
};

} // namespace deskbud
