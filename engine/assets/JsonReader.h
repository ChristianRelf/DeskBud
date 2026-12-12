#pragma once

#include "core/Error.h"
#include "core/Math.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QStringList>

#include <optional>

namespace deskbud {

// Typed access to untrusted JSON. Problems are collected with their location, so a creator sees
// every mistake in a file at once instead of fixing them one by one.
class JsonReader {
public:
    static constexpr qint64 kMaxFileBytes = 8 * 1024 * 1024;

    [[nodiscard]] static Result<QJsonObject> readFile(const QString& path);

    explicit JsonReader(QString context) : m_context(std::move(context)) {}

    void report(const QString& problem) { m_problems.append(m_context + QStringLiteral(": ") + problem); }

    [[nodiscard]] float number(const QJsonObject& o, QStringView key, float fallback, float min, float max);
    [[nodiscard]] bool boolean(const QJsonObject& o, QStringView key, bool fallback);
    [[nodiscard]] QString text(const QJsonObject& o, QStringView key, const QString& fallback = {});
    [[nodiscard]] Vec2 point(const QJsonObject& o, QStringView key, Vec2 fallback);
    [[nodiscard]] QJsonArray array(const QJsonObject& o, QStringView key);
    [[nodiscard]] QJsonObject object(const QJsonObject& o, QStringView key);
    // "#rrggbb", "#rrggbbaa" or "$name" from the palette. Terms joined by '*' multiply, so
    // "$body*#ddd7ea" is the body colour in shade.
    [[nodiscard]] Colour colour(const QJsonValue& value);
    void definePalette(const QJsonObject& colours);
    [[nodiscard]] float element(const QJsonArray& a, qsizetype index);

    // Runs `body` with the location extended by `scope`.
    template <typename F>
    void within(const QString& scope, F&& body)
    {
        const QString outer = m_context;
        m_context += QStringLiteral(" > ") + scope;
        body();
        m_context = outer;
    }

    [[nodiscard]] bool ok() const { return m_problems.isEmpty(); }
    [[nodiscard]] const QStringList& problems() const { return m_problems; }

private:
    [[nodiscard]] std::optional<Colour> colourTerm(QStringView term) const;

    QString m_context;
    QHash<QString, Colour> m_palette;
    QStringList m_problems;
};

} // namespace deskbud
