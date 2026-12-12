#include "persistence/Settings.h"

namespace deskbud {

bool Settings::assign(const QString& key, const QJsonValue& value)
{
    bool stored = false;
    forEach(*this, [&](const char* name, auto& field, double min, double max) {
        if (key != QLatin1StringView(name)) return;
        using Field = std::remove_reference_t<decltype(field)>;
        if constexpr (std::is_same_v<Field, bool>) {
            if (!value.isBool()) return;
            field = value.toBool();
        } else {
            const double number = value.toDouble(min - 1.0);
            if (!(number >= min && number <= max)) return;
            field = static_cast<Field>(number);
        }
        stored = true;
    });
    return stored;
}

bool Settings::isNight(int hour) const
{
    if (nightStart <= nightEnd) return hour >= nightStart && hour < nightEnd;
    return hour >= nightStart || hour < nightEnd;
}

QJsonObject Settings::toJson() const
{
    QJsonObject result;
    forEach(*this, [&](const char* name, const auto& field, double, double) { result.insert(QLatin1StringView(name), field); });
    return result;
}

} // namespace deskbud
