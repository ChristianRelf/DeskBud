#pragma once

#include "core/Error.h"

#include <QByteArray>
#include <QString>

#include <map>

namespace deskbud {

// The files of a ZIP archive, held in memory and keyed by their path inside it.
using ArchiveEntries = std::map<QString, QByteArray>;

inline constexpr qint64 kMaxArchiveBytes = 32 * 1024 * 1024;

// Archives come from strangers: every size, offset and name is checked, nothing is written to disk,
// and an archive that would unpack to more than a sensible amount is refused.
[[nodiscard]] Result<ArchiveEntries> readArchive(const QByteArray& archive);
[[nodiscard]] QByteArray writeArchive(const ArchiveEntries& entries);

// Expands raw DEFLATE data (RFC 1951) that must come out at exactly `size` bytes.
[[nodiscard]] Result<QByteArray> inflate(QByteArrayView data, qsizetype size);

} // namespace deskbud
