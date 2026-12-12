#include "assets/ZipArchive.h"

#include <array>
#include <span>

namespace deskbud {

namespace {

constexpr int kMaxCodeBits = 15;

// Reads bits from low to high. Past the end it returns zeros and remembers that it did.
class BitReader {
public:
    explicit BitReader(QByteArrayView data) : m_data(data) {}

    [[nodiscard]] int bits(int count)
    {
        int value = 0;
        for (int i = 0; i < count; ++i) value |= bit() << i;
        return value;
    }
    [[nodiscard]] int bit()
    {
        const qsizetype byte = m_position >> 3;
        if (byte >= m_data.size()) {
            m_exhausted = true;
            return 0;
        }
        return (static_cast<unsigned char>(m_data[byte]) >> (m_position++ & 7)) & 1;
    }
    // Moves to the next whole byte and takes `count` of them; empty when there are not enough.
    [[nodiscard]] QByteArrayView bytes(qsizetype count)
    {
        const qsizetype start = (m_position + 7) >> 3;
        if (count > m_data.size() - start) {
            m_exhausted = true;
            return {};
        }
        m_position = (start + count) << 3;
        return m_data.sliced(start, count);
    }
    [[nodiscard]] bool exhausted() const { return m_exhausted; }

private:
    QByteArrayView m_data;
    qsizetype m_position = 0;
    bool m_exhausted = false;
};

// Canonical Huffman code, decoded one bit at a time.
class HuffmanCode {
public:
    // False when the lengths describe more codes than fit.
    [[nodiscard]] bool assign(std::span<const std::uint8_t> lengths)
    {
        m_counts.fill(0);
        for (const std::uint8_t length : lengths) ++m_counts[length];
        m_counts[0] = 0;
        int left = 1;
        std::array<int, kMaxCodeBits + 2> offsets{};
        for (int length = 1; length <= kMaxCodeBits; ++length) {
            const int count = m_counts[static_cast<std::size_t>(length)];
            left = (left << 1) - count;
            if (left < 0) return false;
            offsets[static_cast<std::size_t>(length) + 1] = offsets[static_cast<std::size_t>(length)] + count;
        }
        for (std::size_t symbol = 0; symbol < lengths.size(); ++symbol)
            if (lengths[symbol] != 0) m_symbols[static_cast<std::size_t>(offsets[lengths[symbol]]++)] = static_cast<std::uint16_t>(symbol);
        return true;
    }
    // -1 for a code that does not exist.
    [[nodiscard]] int decode(BitReader& in) const
    {
        int code = 0, first = 0, index = 0;
        for (int length = 1; length <= kMaxCodeBits; ++length) {
            code |= in.bit();
            const int count = m_counts[static_cast<std::size_t>(length)];
            if (code - count < first) return m_symbols[static_cast<std::size_t>(index + code - first)];
            index += count;
            first = (first + count) << 1;
            code <<= 1;
        }
        return -1;
    }

private:
    std::array<int, kMaxCodeBits + 1> m_counts{};
    std::array<std::uint16_t, 288> m_symbols{};
};

constexpr std::array<int, 29> kLengthBase{3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
constexpr std::array<int, 29> kLengthBits{0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
constexpr std::array<int, 30> kDistanceBase{1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
constexpr std::array<int, 30> kDistanceBits{0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};

struct Block {
    HuffmanCode literals;
    HuffmanCode distances;
};

bool readFixedCodes(Block& block)
{
    std::array<std::uint8_t, 288> literals{};
    for (std::size_t i = 0; i < literals.size(); ++i) literals[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
    std::array<std::uint8_t, 30> distances{};
    distances.fill(5);
    return block.literals.assign(literals) && block.distances.assign(distances);
}

bool readDynamicCodes(BitReader& in, Block& block)
{
    static constexpr std::array<std::uint8_t, 19> order{16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
    const int literalCount = in.bits(5) + 257;
    const int distanceCount = in.bits(5) + 1;
    const int lengthCount = in.bits(4) + 4;
    if (literalCount > 286 || distanceCount > 30) return false;

    std::array<std::uint8_t, 19> codeLengths{};
    for (int i = 0; i < lengthCount; ++i) codeLengths[order[static_cast<std::size_t>(i)]] = static_cast<std::uint8_t>(in.bits(3));
    HuffmanCode lengthCode;
    if (!lengthCode.assign(codeLengths)) return false;

    std::array<std::uint8_t, 316> lengths{};
    const int total = literalCount + distanceCount;
    for (int i = 0; i < total;) {
        const int symbol = lengthCode.decode(in);
        if (symbol < 0 || in.exhausted()) return false;
        if (symbol < 16) {
            lengths[static_cast<std::size_t>(i++)] = static_cast<std::uint8_t>(symbol);
            continue;
        }
        if (symbol == 16 && i == 0) return false;
        const std::uint8_t repeated = symbol == 16 ? lengths[static_cast<std::size_t>(i - 1)] : std::uint8_t{0};
        const int times = symbol == 16 ? 3 + in.bits(2) : symbol == 17 ? 3 + in.bits(3) : 11 + in.bits(7);
        if (i + times > total) return false;
        for (int k = 0; k < times; ++k) lengths[static_cast<std::size_t>(i++)] = repeated;
    }
    const std::span<const std::uint8_t> all(lengths);
    return block.literals.assign(all.first(static_cast<std::size_t>(literalCount)))
           && block.distances.assign(all.subspan(static_cast<std::size_t>(literalCount), static_cast<std::size_t>(distanceCount)));
}

bool expandBlock(BitReader& in, const Block& block, QByteArray& out, qsizetype limit)
{
    for (;;) {
        const int symbol = block.literals.decode(in);
        if (symbol < 0 || in.exhausted()) return false;
        if (symbol == 256) return true;
        if (symbol < 256) {
            if (out.size() >= limit) return false;
            out.append(static_cast<char>(symbol));
            continue;
        }
        const auto lengthCode = static_cast<std::size_t>(symbol - 257);
        if (lengthCode >= kLengthBase.size()) return false;
        const int length = kLengthBase[lengthCode] + in.bits(kLengthBits[lengthCode]);
        const int distanceSymbol = block.distances.decode(in);
        if (distanceSymbol < 0 || distanceSymbol >= static_cast<int>(kDistanceBase.size())) return false;
        const auto distanceCode = static_cast<std::size_t>(distanceSymbol);
        const int distance = kDistanceBase[distanceCode] + in.bits(kDistanceBits[distanceCode]);
        if (distance > out.size() || length > limit - out.size()) return false;
        for (int i = 0; i < length; ++i) out.append(out.at(out.size() - distance)); // May overlap itself.
    }
}

bool copyStored(BitReader& in, QByteArray& out, qsizetype limit)
{
    const QByteArrayView header = in.bytes(4);
    if (header.size() != 4) return false;
    const auto byte = [&](int i) { return static_cast<int>(static_cast<unsigned char>(header[i])); };
    const int length = byte(0) | byte(1) << 8;
    if ((length ^ 0xffff) != (byte(2) | byte(3) << 8) || length > limit - out.size()) return false;
    const QByteArrayView data = in.bytes(length);
    if (data.size() != length) return false;
    out.append(data);
    return true;
}

} // namespace

Result<QByteArray> inflate(QByteArrayView data, qsizetype size)
{
    BitReader in(data);
    QByteArray out;
    out.reserve(size);
    for (bool last = false; !last;) {
        last = in.bit() == 1;
        Block block;
        bool good = false;
        switch (in.bits(2)) {
        case 0: good = copyStored(in, out, size); break;
        case 1: good = readFixedCodes(block) && expandBlock(in, block, out, size); break;
        case 2: good = readDynamicCodes(in, block) && expandBlock(in, block, out, size); break;
        default: break;
        }
        if (!good || in.exhausted()) return fail(QStringLiteral("the compressed data is damaged"));
    }
    if (out.size() != size) return fail(QStringLiteral("the compressed data is damaged"));
    return out;
}

} // namespace deskbud
