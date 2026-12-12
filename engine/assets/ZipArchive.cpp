#include "assets/ZipArchive.h"

#include <QSet>

#include <array>

namespace deskbud {

using namespace Qt::StringLiterals;

namespace {

constexpr quint32 kLocalHeader = 0x04034b50;
constexpr quint32 kCentralHeader = 0x02014b50;
constexpr quint32 kEndRecord = 0x06054b50;
constexpr int kLocalHeaderSize = 30;
constexpr int kCentralHeaderSize = 46;
constexpr int kEndRecordSize = 22;
constexpr int kStored = 0;
constexpr int kDeflated = 8;
constexpr quint16 kEncryptedFlag = 1;
constexpr quint16 kUtf8Flag = 1 << 11;
constexpr quint16 kNoDate = 0x21; // The first of January 1980, so equal content gives equal archives.

constexpr int kMaxEntries = 1024;
constexpr qint64 kMaxEntryBytes = 8 * 1024 * 1024;
constexpr qint64 kMaxUnpackedBytes = 64 * 1024 * 1024;

quint32 crc32(QByteArrayView data)
{
    static const std::array<quint32, 256> table = [] {
        std::array<quint32, 256> t{};
        for (quint32 i = 0; i < 256; ++i) {
            quint32 c = i;
            for (int k = 0; k < 8; ++k) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1;
            t[i] = c;
        }
        return t;
    }();
    quint32 crc = 0xffffffffu;
    for (const char byte : data) crc = table[(crc ^ static_cast<unsigned char>(byte)) & 0xffu] ^ (crc >> 8);
    return crc ^ 0xffffffffu;
}

// Little-endian numbers at any offset. The caller checks that the record fits first.
quint32 number(const QByteArray& data, qint64 at, int bytes)
{
    quint32 value = 0;
    for (int i = 0; i < bytes; ++i) value |= static_cast<quint32>(static_cast<unsigned char>(data.at(at + i))) << (8 * i);
    return value;
}

void append(QByteArray& out, quint32 value, int bytes)
{
    for (int i = 0; i < bytes; ++i) out.append(static_cast<char>((value >> (8 * i)) & 0xffu));
}

// Only plain relative paths, whatever the operating system would make of them.
bool isSafeName(const QString& name)
{
    if (name.isEmpty() || name.size() > 200 || name.startsWith(u'/')) return false;
    for (const QChar c : name)
        if (c < u' ' || c == u'\\' || c == u':' || c == QChar::ReplacementCharacter) return false;
    for (const QStringView part : QStringView(name).split(u'/'))
        if (part.isEmpty() || part == u"." || part == u"..") return false;
    return true;
}

struct Entry {
    QString name;
    int method = 0;
    quint32 crc = 0;
    qint64 packed = 0;
    qint64 unpacked = 0;
    qint64 header = 0;
};

Result<QByteArray> unpack(const QByteArray& archive, const Entry& entry)
{
    const qint64 at = entry.header;
    if (at > archive.size() - kLocalHeaderSize || number(archive, at, 4) != kLocalHeader) return fail(u"the archive is damaged"_s);
    const qint64 start = at + kLocalHeaderSize + number(archive, at + 26, 2) + number(archive, at + 28, 2);
    if (start > archive.size() || entry.packed > archive.size() - start) return fail(u"the archive is damaged"_s);
    const QByteArrayView data = QByteArrayView(archive).sliced(start, entry.packed);

    Result<QByteArray> content = entry.method == kDeflated ? inflate(data, entry.unpacked) : Result<QByteArray>(data.toByteArray());
    if (content && (content->size() != entry.unpacked || crc32(*content) != entry.crc)) return fail(u"the archive is damaged"_s);
    return content;
}

} // namespace

Result<ArchiveEntries> readArchive(const QByteArray& archive)
{
    if (archive.size() > kMaxArchiveBytes) return fail(u"the file is larger than %1 MB"_s.arg(kMaxArchiveBytes / (1024 * 1024)));
    qint64 end = archive.size() - kEndRecordSize;
    const qint64 earliest = std::max<qint64>(0, end - 0xffff); // A comment may follow the end record.
    while (end >= earliest && number(archive, end, 4) != kEndRecord) --end;
    if (end < earliest) return fail(u"this is not a package"_s);

    const int count = static_cast<int>(number(archive, end + 10, 2));
    if (count > kMaxEntries) return fail(u"the package holds too many files"_s);
    qint64 at = number(archive, end + 16, 4);

    ArchiveEntries entries;
    QSet<QString> seen;
    qint64 total = 0;
    for (int i = 0; i < count; ++i) {
        if (at > end - kCentralHeaderSize || number(archive, at, 4) != kCentralHeader) return fail(u"the archive is damaged"_s);
        const qint64 nameLength = number(archive, at + 28, 2);
        const qint64 next = at + kCentralHeaderSize + nameLength + number(archive, at + 30, 2) + number(archive, at + 32, 2);
        if (next > end) return fail(u"the archive is damaged"_s);

        Entry entry;
        const quint32 flags = number(archive, at + 8, 2);
        entry.method = static_cast<int>(number(archive, at + 10, 2));
        entry.crc = number(archive, at + 16, 4);
        entry.packed = number(archive, at + 20, 4);
        entry.unpacked = number(archive, at + 24, 4);
        entry.header = number(archive, at + 42, 4);
        entry.name = QString::fromUtf8(QByteArrayView(archive).sliced(at + kCentralHeaderSize, nameLength));
        const quint32 unixMode = number(archive, at + 38, 4) >> 16;
        at = next;

        if (entry.name.endsWith(u'/') && entry.unpacked == 0) continue; // A folder.
        if (!isSafeName(entry.name)) return fail(u"the package contains a file with an unsafe name"_s);
        if ((unixMode & 0170000u) == 0120000u) return fail(u"'%1' is a link, which packages may not contain"_s.arg(entry.name));
        if (seen.contains(entry.name.toCaseFolded())) return fail(u"'%1' appears twice"_s.arg(entry.name));
        seen.insert(entry.name.toCaseFolded());
        if (flags & kEncryptedFlag) return fail(u"the package is protected by a password"_s);
        if (entry.method != kStored && entry.method != kDeflated) return fail(u"'%1' uses an unsupported compression"_s.arg(entry.name));
        total += entry.unpacked;
        if (entry.unpacked > kMaxEntryBytes || total > kMaxUnpackedBytes) return fail(u"the package is too large when unpacked"_s);

        auto content = unpack(archive, entry);
        if (!content) return std::unexpected(content.error());
        entries.emplace(entry.name, std::move(*content));
    }
    return entries;
}

QByteArray writeArchive(const ArchiveEntries& entries)
{
    QByteArray out;
    QByteArray directory;
    for (const auto& [name, content] : entries) {
        // qCompress() wraps the DEFLATE data in a length, a two-byte header and a checksum.
        const QByteArray wrapped = qCompress(content, 9);
        const QByteArray deflated = wrapped.sliced(6, wrapped.size() - 10);
        const bool smaller = deflated.size() < content.size();
        const QByteArray& data = smaller ? deflated : content;
        const QByteArray path = name.toUtf8();

        QByteArray shared; // The fields both headers have in common.
        append(shared, 20, 2);
        append(shared, kUtf8Flag, 2);
        append(shared, smaller ? kDeflated : kStored, 2);
        append(shared, 0, 2);
        append(shared, kNoDate, 2);
        append(shared, crc32(content), 4);
        append(shared, static_cast<quint32>(data.size()), 4);
        append(shared, static_cast<quint32>(content.size()), 4);
        append(shared, static_cast<quint32>(path.size()), 2);
        append(shared, 0, 2);

        append(directory, kCentralHeader, 4);
        append(directory, 20, 2);
        directory += shared;
        append(directory, 0, 4); // Comment length and disk number.
        append(directory, 0, 2); // Internal attributes.
        append(directory, 0, 4); // External attributes.
        append(directory, static_cast<quint32>(out.size()), 4);
        directory += path;

        append(out, kLocalHeader, 4);
        out += shared + path + data;
    }
    const auto start = static_cast<quint32>(out.size());
    const auto count = static_cast<quint32>(entries.size());
    out += directory;
    append(out, kEndRecord, 4);
    append(out, 0, 4);
    append(out, count, 2);
    append(out, count, 2);
    append(out, static_cast<quint32>(directory.size()), 4);
    append(out, start, 4);
    append(out, 0, 2);
    return out;
}

} // namespace deskbud
