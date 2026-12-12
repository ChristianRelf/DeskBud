#include "assets/JsonReader.h"

#include <QFile>
#include <QJsonDocument>

namespace deskbud {

namespace {
constexpr double kCoordinateLimit = 100000.0;
}

Result<QJsonObject> JsonReader::readFile(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return fail(QStringLiteral("%1: %2").arg(path, file.errorString()));
    if (file.size() > kMaxFileBytes)
        return fail(QStringLiteral("%1: file is larger than %2 MB").arg(path).arg(kMaxFileBytes / (1024 * 1024)));
    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError)
        return fail(QStringLiteral("%1: %2 at byte %3").arg(path, error.errorString()).arg(error.offset));
    if (!document.isObject()) return fail(QStringLiteral("%1: expected a JSON object").arg(path));
    return document.object();
}

float JsonReader::number(const QJsonObject& o, QStringView key, float fallback, float min, float max)
{
    const QJsonValue v = o.value(key);
    if (v.isUndefined()) return fallback;
    if (!v.isDouble()) {
        report(QStringLiteral("'%1' must be a number").arg(key));
        return fallback;
    }
    const double d = v.toDouble();
    if (!(d >= min && d <= max)) {
        report(QStringLiteral("'%1' must be between %2 and %3").arg(key).arg(min).arg(max));
        return fallback;
    }
    return static_cast<float>(d);
}

bool JsonReader::boolean(const QJsonObject& o, QStringView key, bool fallback)
{
    const QJsonValue v = o.value(key);
    if (v.isUndefined()) return fallback;
    if (!v.isBool()) report(QStringLiteral("'%1' must be true or false").arg(key));
    return v.toBool(fallback);
}

QString JsonReader::text(const QJsonObject& o, QStringView key, const QString& fallback)
{
    const QJsonValue v = o.value(key);
    if (v.isUndefined()) return fallback;
    if (!v.isString()) report(QStringLiteral("'%1' must be text").arg(key));
    return v.toString(fallback).left(4096);
}

Vec2 JsonReader::point(const QJsonObject& o, QStringView key, Vec2 fallback)
{
    const QJsonValue v = o.value(key);
    if (v.isUndefined()) return fallback;
    const QJsonArray a = v.toArray();
    if (a.size() != 2) {
        report(QStringLiteral("'%1' must be a pair of numbers").arg(key));
        return fallback;
    }
    return {element(a, 0), element(a, 1)};
}

QJsonArray JsonReader::array(const QJsonObject& o, QStringView key)
{
    const QJsonValue v = o.value(key);
    if (!v.isUndefined() && !v.isArray()) report(QStringLiteral("'%1' must be a list").arg(key));
    return v.toArray();
}

QJsonObject JsonReader::object(const QJsonObject& o, QStringView key)
{
    const QJsonValue v = o.value(key);
    if (!v.isUndefined() && !v.isObject()) report(QStringLiteral("'%1' must be an object").arg(key));
    return v.toObject();
}

Colour JsonReader::colour(const QJsonValue& value)
{
    const QString s = value.toString();
    bool ok = false;
    const quint32 parsed = QStringView(s).mid(1).toUInt(&ok, 16);
    if (!ok || !s.startsWith(u'#') || (s.size() != 7 && s.size() != 9)) {
        report(QStringLiteral("'%1' is not a colour such as #ffeedd or #ffeeddcc").arg(s));
        return {};
    }
    const quint32 rgba = s.size() == 7 ? (parsed << 8) | 0xffu : parsed;
    const auto channel = [rgba](int shift) { return static_cast<float>((rgba >> shift) & 0xffu) / 255.0f; };
    return {channel(24), channel(16), channel(8), channel(0)};
}

float JsonReader::element(const QJsonArray& a, qsizetype index)
{
    const QJsonValue v = a.at(index);
    const double d = v.toDouble();
    if (!v.isDouble() || !(std::abs(d) <= kCoordinateLimit)) {
        report(QStringLiteral("entry %1 must be a number within range").arg(index));
        return 0.0f;
    }
    return static_cast<float>(d);
}

} // namespace deskbud
