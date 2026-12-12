#pragma once

#include <QString>

#include <expected>

namespace deskbud {

// Recoverable failure with a message suitable for the log or the user.
struct Error {
    QString message;

    [[nodiscard]] Error within(const QString& context) const { return {context + QStringLiteral(": ") + message}; }
};

template <typename T>
using Result = std::expected<T, Error>;

[[nodiscard]] inline std::unexpected<Error> fail(QString message) { return std::unexpected(Error{std::move(message)}); }

} // namespace deskbud
