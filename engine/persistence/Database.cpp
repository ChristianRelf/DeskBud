#include "persistence/Database.h"

#include "core/Log.h"

#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>

namespace deskbud {

using namespace Qt::StringLiterals;

namespace {

constexpr int kSchemaVersion = 1;

std::unexpected<Error> queryError(const QSqlQuery& query) { return fail(u"Database error: "_s + query.lastError().text()); }

Result<void> run(QSqlQuery& query, const QString& sql)
{
    if (!query.exec(sql)) return queryError(query);
    return {};
}

// Rolls back unless commit() succeeded.
class Transaction {
public:
    explicit Transaction(QSqlDatabase db) : m_db(std::move(db)) { m_open = m_db.transaction(); }
    ~Transaction() { if (m_open) m_db.rollback(); }
    Transaction(const Transaction&) = delete;
    Transaction& operator=(const Transaction&) = delete;
    Result<void> commit()
    {
        if (!m_open || !m_db.commit()) return fail(u"Database error: "_s + m_db.lastError().text());
        m_open = false;
        return {};
    }

private:
    QSqlDatabase m_db;
    bool m_open = false;
};

// JSON keeps the stored type exact; QJsonDocument needs an array around a bare value.
QString encode(const QJsonValue& value) { return QString::fromUtf8(QJsonDocument(QJsonArray{value}).toJson(QJsonDocument::Compact)); }
QJsonValue decode(const QString& text) { return QJsonDocument::fromJson(text.toUtf8()).array().at(0); }

} // namespace

Result<std::unique_ptr<Database>> Database::open(const QString& path)
{
    if (path != u":memory:" && !QDir().mkpath(QFileInfo(path).absolutePath())) return fail(u"Could not create the folder for %1"_s.arg(path));
    const QString connection = QUuid::createUuid().toString(QUuid::WithoutBraces);
    std::unique_ptr<Database> database(new Database(connection));
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(u"QSQLITE"_s, connection);
        db.setDatabaseName(path);
        if (!db.open()) return fail(u"Could not open %1: %2"_s.arg(path, db.lastError().text()));
        QSqlQuery query(db);
        for (const QString& pragma : {u"PRAGMA journal_mode = WAL"_s, u"PRAGMA synchronous = NORMAL"_s, u"PRAGMA cache_size = -256"_s})
            if (auto r = run(query, pragma); !r) return std::unexpected(r.error());
    }
    if (auto r = database->migrate(); !r) return std::unexpected(r.error());
    return database;
}

Database::~Database()
{
    handle().close();
    QSqlDatabase::removeDatabase(m_connection);
}

Result<void> Database::migrate()
{
    QSqlDatabase db = handle();
    QSqlQuery query(db);
    if (auto r = run(query, u"PRAGMA user_version"_s); !r) return r;
    const int version = query.next() ? query.value(0).toInt() : 0;
    query.finish();
    if (version > kSchemaVersion) return fail(u"The database was created by a newer version of DeskBud."_s);
    if (version == kSchemaVersion) return {};

    Transaction transaction(db);
    for (const QString& sql : {
             u"CREATE TABLE settings (key TEXT PRIMARY KEY, value TEXT NOT NULL) WITHOUT ROWID"_s,
             u"CREATE TABLE companions (instance_id TEXT PRIMARY KEY, character_id TEXT NOT NULL, position INTEGER NOT NULL,"
             " monitor_id TEXT NOT NULL, relative_x REAL NOT NULL, scale REAL NOT NULL, energy REAL NOT NULL,"
             " affection REAL NOT NULL) WITHOUT ROWID"_s,
             u"PRAGMA user_version = %1"_s.arg(kSchemaVersion)})
        if (auto r = run(query, sql); !r) return r;
    return transaction.commit();
}

Settings Database::loadSettings() const
{
    Settings settings;
    QSqlQuery query(handle());
    if (!query.exec(u"SELECT key, value FROM settings"_s)) qCWarning(lcStorage).noquote() << query.lastError().text();
    while (query.next()) {
        const QString key = query.value(0).toString();
        if (!settings.assign(key, decode(query.value(1).toString())))
            qCWarning(lcStorage).noquote() << "Ignoring stored setting" << key;
    }
    return settings;
}

Result<void> Database::saveSettings(const Settings& settings)
{
    QSqlDatabase db = handle();
    Transaction transaction(db);
    QSqlQuery query(db);
    query.prepare(u"INSERT INTO settings (key, value) VALUES (?, ?) ON CONFLICT(key) DO UPDATE SET value = excluded.value"_s);
    bool ok = true;
    Settings::forEach(settings, [&](const char* key, const auto& field, double, double) {
        query.bindValue(0, QString::fromLatin1(key));
        query.bindValue(1, encode(QJsonValue(field)));
        ok = ok && query.exec();
    });
    if (!ok) return queryError(query);
    return transaction.commit();
}

std::vector<CompanionState> Database::loadCompanions() const
{
    std::vector<CompanionState> result;
    QSqlQuery query(handle());
    if (!query.exec(u"SELECT instance_id, character_id, monitor_id, relative_x, scale, energy, affection FROM companions ORDER BY position"_s))
        qCWarning(lcStorage).noquote() << query.lastError().text();
    while (query.next()) {
        CompanionState s;
        s.instanceId = query.value(0).toString();
        s.characterId = query.value(1).toString();
        s.monitorId = query.value(2).toString();
        s.relativeX = clamp01(query.value(3).toFloat());
        s.scale = std::clamp(query.value(4).toFloat(), 0.2f, 5.0f);
        s.energy = clamp01(query.value(5).toFloat());
        s.affection = clamp01(query.value(6).toFloat());
        result.push_back(std::move(s));
    }
    return result;
}

Result<void> Database::saveCompanions(const std::vector<CompanionState>& companions)
{
    QSqlDatabase db = handle();
    Transaction transaction(db);
    QSqlQuery query(db);
    if (auto r = run(query, u"DELETE FROM companions"_s); !r) return r;
    query.prepare(u"INSERT INTO companions (instance_id, character_id, position, monitor_id, relative_x, scale, energy, affection)"
                  " VALUES (?, ?, ?, ?, ?, ?, ?, ?)"_s);
    int position = 0;
    for (const CompanionState& s : companions) {
        // Null strings would violate NOT NULL, so force empty ones.
        const auto text = [](const QString& v) { return v.isNull() ? u""_s : v; };
        int i = 0;
        for (const QVariant& value : {QVariant(text(s.instanceId)), QVariant(text(s.characterId)), QVariant(position++), QVariant(text(s.monitorId)),
                                      QVariant(s.relativeX), QVariant(s.scale), QVariant(s.energy), QVariant(s.affection)})
            query.bindValue(i++, value);
        if (!query.exec()) return queryError(query);
    }
    return transaction.commit();
}

} // namespace deskbud
