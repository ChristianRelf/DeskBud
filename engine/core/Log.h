#pragma once

#include <QLoggingCategory>
#include <QString>

namespace deskbud {

Q_DECLARE_LOGGING_CATEGORY(lcRuntime)
Q_DECLARE_LOGGING_CATEGORY(lcAssets)
Q_DECLARE_LOGGING_CATEGORY(lcStorage)
Q_DECLARE_LOGGING_CATEGORY(lcPlatform)

// Mirrors log output to a size-limited file so problems can be diagnosed after the fact.
void installFileLogging(const QString& directory);

} // namespace deskbud
