// MG-3851: in-house DEFLATE (RFC 1951). See include/midigenesis/workspace/deflate.h.
#include "midigenesis/workspace/deflate.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>

namespace mg::ws {
namespace {

// RFC 1951 3.2.5: base lengths and extra bits of length symbols 257..285, and of distance symbols 0..29.
constexpr std::array<std::uint16_t, 29> kLenBase = {3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15,  17,  19,  23, 27,
                                                    31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
constexpr std::array<std::uint8_t, 29> kLenExtra = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
constexpr std::array<std::uint16_t, 30> kDistBase = {1,   2,   3,   4,   5,   7,    9,    13,   17,   25,   33,   49,    65,    97,    129,
                                                     193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
constexpr std::array<std::uint8_t, 30> kDistExtra = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
// RFC 1951 3.2.7: the order in which the code-length code lengths are stored.
constexpr std::array<std::uint8_t, 19> kClOrder = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
constexpr int kMaxBits = 15;

// ---------------- reader ----------------

// Bits are read from the least significant bit of each byte first (RFC 1951 3.1.1).
struct BitReader {
    const unsigned char* data;
    std::size_t size;
    std::size_t pos = 0;
    std::uint32_t buf = 0;
    int count = 0;
    bool bits(int n, std::uint32_t& out) {
        while (count < n) {
            if (pos >= size) return false;
            buf |= static_cast<std::uint32_t>(data[pos++]) << count;
            count += 8;
        }
        out = buf & ((1u << n) - 1u);
        buf >>= n;
        count -= n;
        return true;
    }
};

// Canonical Huffman code by counts per length (RFC 1951 3.2.2), decoded one bit at a time.
struct Huffman {
    std::array<std::uint16_t, kMaxBits + 1> counts{};
    std::vector<std::uint16_t> symbols;
};

// Returns 0 for a complete code, > 0 for an incomplete one, < 0 for an over-subscribed one.
int buildHuffman(Huffman& h, const std::uint8_t* lengths, int n) {
    h.counts.fill(0);
    h.symbols.assign(static_cast<std::size_t>(n), 0);
    for (int s = 0; s < n; ++s) ++h.counts[lengths[s]];
    if (h.counts[0] == n) return 0;  // no codes: complete but unusable (caller decides)
    int left = 1;
    for (int len = 1; len <= kMaxBits; ++len) {
        left <<= 1;
        left -= h.counts[len];
        if (left < 0) return left;
    }
    std::array<std::uint16_t, kMaxBits + 2> offs{};
    for (int len = 1; len <= kMaxBits; ++len) offs[len + 1] = static_cast<std::uint16_t>(offs[len] + h.counts[len]);
    for (int s = 0; s < n; ++s)
        if (lengths[s] != 0) h.symbols[offs[lengths[s]]++] = static_cast<std::uint16_t>(s);
    return left;
}

// A code may be incomplete only when it holds a single code of length 1 (RFC 1951 3.2.7, as zlib and puff accept).
bool usable(const Huffman& h, int built, int n) {
    if (built < 0) return false;
    if (built > 0) return n - h.counts[0] == 1 && h.counts[1] == 1;
    return h.counts[0] != n;
}

// -1: stream ends early; -2: no code matches.
int decode(BitReader& br, const Huffman& h) {
    int code = 0, first = 0, index = 0;
    for (int len = 1; len <= kMaxBits; ++len) {
        std::uint32_t b = 0;
        if (!br.bits(1, b)) return -1;
        code |= static_cast<int>(b);
        const int count = h.counts[len];
        if (code - count < first) return h.symbols[static_cast<std::size_t>(index + (code - first))];
        index += count;
        first += count;
        first <<= 1;
        code <<= 1;
    }
    return -2;
}

struct Inflater {
    BitReader br;
    std::uint64_t declared;
    std::string out;
    std::string reason;

    bool fail(const char* why) {
        reason = why;
        return false;
    }
    bool put(char c) {
        if (out.size() >= declared) return fail("more data than declared");
        out.push_back(c);
        return true;
    }

    bool stored() {
        br.buf = 0;  // skip to the next byte boundary
        br.count = 0;
        if (br.pos + 4 > br.size) return fail("stream ends early");
        const unsigned char* p = br.data + br.pos;
        const unsigned len = p[0] | (p[1] << 8), nlen = p[2] | (p[3] << 8);
        if (len != (~nlen & 0xFFFFu)) return fail("stored length check");
        br.pos += 4;
        if (br.pos + len > br.size) return fail("stream ends early");
        if (out.size() + len > declared) return fail("more data than declared");
        out.append(reinterpret_cast<const char*>(br.data + br.pos), len);
        br.pos += len;
        return true;
    }

    bool codes(const Huffman& lit, const Huffman& dist) {
        for (;;) {
            const int sym = decode(br, lit);
            if (sym == -1) return fail("stream ends early");
            if (sym < 0) return fail("bad symbol");
            if (sym < 256) {
                if (!put(static_cast<char>(sym))) return false;
                continue;
            }
            if (sym == 256) return true;
            const int li = sym - 257;
            if (li >= 29) return fail("bad symbol");
            std::uint32_t extra = 0;
            if (!br.bits(kLenExtra[static_cast<std::size_t>(li)], extra)) return fail("stream ends early");
            const std::size_t len = kLenBase[static_cast<std::size_t>(li)] + extra;
            const int ds = decode(br, dist);
            if (ds == -1) return fail("stream ends early");
            if (ds < 0 || ds >= 30) return fail("bad symbol");
            if (!br.bits(kDistExtra[static_cast<std::size_t>(ds)], extra)) return fail("stream ends early");
            const std::size_t d = kDistBase[static_cast<std::size_t>(ds)] + extra;
            if (d > out.size()) return fail("distance too far back");
            if (out.size() + len > declared) return fail("more data than declared");
            const std::size_t from = out.size() - d;
            for (std::size_t i = 0; i < len; ++i) out.push_back(out[from + i]);  // may overlap its own output
        }
    }

    bool fixed() {
        static const auto tables = [] {
            std::array<std::uint8_t, 288> l{};
            for (int s = 0; s < 144; ++s) l[static_cast<std::size_t>(s)] = 8;
            for (int s = 144; s < 256; ++s) l[static_cast<std::size_t>(s)] = 9;
            for (int s = 256; s < 280; ++s) l[static_cast<std::size_t>(s)] = 7;
            for (int s = 280; s < 288; ++s) l[static_cast<std::size_t>(s)] = 8;
            std::array<std::uint8_t, 30> d{};
            d.fill(5);
            std::pair<Huffman, Huffman> t;
            buildHuffman(t.first, l.data(), 288);
            buildHuffman(t.second, d.data(), 30);
            return t;
        }();
        return codes(tables.first, tables.second);
    }

    bool dynamic() {
        std::uint32_t hlit = 0, hdist = 0, hclen = 0;
        if (!br.bits(5, hlit) || !br.bits(5, hdist) || !br.bits(4, hclen)) return fail("stream ends early");
        const int nlen = static_cast<int>(hlit) + 257, ndist = static_cast<int>(hdist) + 1, ncode = static_cast<int>(hclen) + 4;
        if (nlen > 286 || ndist > 30) return fail("bad code lengths");
        std::array<std::uint8_t, 19> cl{};
        for (int i = 0; i < ncode; ++i) {
            std::uint32_t v = 0;
            if (!br.bits(3, v)) return fail("stream ends early");
            cl[kClOrder[static_cast<std::size_t>(i)]] = static_cast<std::uint8_t>(v);
        }
        Huffman lencode;
        if (buildHuffman(lencode, cl.data(), 19) != 0 || lencode.counts[0] == 19) return fail("bad code lengths");
        std::array<std::uint8_t, 316> lengths{};
        for (int i = 0; i < nlen + ndist;) {
            const int sym = decode(br, lencode);
            if (sym == -1) return fail("stream ends early");
            if (sym < 0) return fail("bad code lengths");
            if (sym < 16) {
                lengths[static_cast<std::size_t>(i++)] = static_cast<std::uint8_t>(sym);
                continue;
            }
            std::uint8_t value = 0;
            std::uint32_t rep = 0;
            if (sym == 16) {
                if (i == 0) return fail("bad code lengths");
                value = lengths[static_cast<std::size_t>(i - 1)];
                if (!br.bits(2, rep)) return fail("stream ends early");
                rep += 3;
            } else if (sym == 17) {
                if (!br.bits(3, rep)) return fail("stream ends early");
                rep += 3;
            } else {
                if (!br.bits(7, rep)) return fail("stream ends early");
                rep += 11;
            }
            if (i + static_cast<int>(rep) > nlen + ndist) return fail("bad code lengths");
            while (rep--) lengths[static_cast<std::size_t>(i++)] = value;
        }
        if (lengths[256] == 0) return fail("bad code lengths");  // no end-of-block code
        Huffman lit, dist;
        const int bl = buildHuffman(lit, lengths.data(), nlen);
        if (!usable(lit, bl, nlen)) return fail("bad code lengths");
        const int bd = buildHuffman(dist, lengths.data() + nlen, ndist);
        if (!usable(dist, bd, ndist) && !(dist.counts[0] == ndist)) return fail("bad code lengths");
        return codes(lit, dist);
    }

    bool run() {
        for (;;) {
            std::uint32_t last = 0, type = 0;
            if (!br.bits(1, last) || !br.bits(2, type)) return fail("stream ends early");
            bool ok = false;
            if (type == 0) ok = stored();
            else if (type == 1) ok = fixed();
            else if (type == 2) ok = dynamic();
            else return fail("reserved block type");
            if (!ok) return false;
            if (last) break;
        }
        if (br.pos != br.size) return fail("trailing bytes after the stream");
        if (out.size() != declared) return fail("less data than declared");
        return true;
    }
};

// ---------------- writer ----------------

struct BitWriter {
    std::string out;
    std::uint32_t buf = 0;
    int count = 0;
    void bits(std::uint32_t v, int n) {  // least significant bit first
        buf |= v << count;
        count += n;
        while (count >= 8) {
            out.push_back(static_cast<char>(buf & 0xFFu));
            buf >>= 8;
            count -= 8;
        }
    }
    void code(std::uint32_t c, int n) {  // Huffman codes are packed starting with their most significant bit
        std::uint32_t r = 0;
        for (int i = 0; i < n; ++i) r |= ((c >> i) & 1u) << (n - 1 - i);
        bits(r, n);
    }
    void flush() {
        if (count > 0) out.push_back(static_cast<char>(buf & 0xFFu));
        buf = 0;
        count = 0;
    }
};

void fixedLiteral(BitWriter& w, int s) {
    if (s < 144) w.code(0x30u + static_cast<std::uint32_t>(s), 8);
    else if (s < 256) w.code(0x190u + static_cast<std::uint32_t>(s - 144), 9);
    else if (s < 280) w.code(static_cast<std::uint32_t>(s - 256), 7);
    else w.code(0xC0u + static_cast<std::uint32_t>(s - 280), 8);
}

void fixedMatch(BitWriter& w, std::size_t len, std::size_t dist) {
    std::size_t li = 28;
    while (kLenBase[li] > len) --li;
    fixedLiteral(w, static_cast<int>(257 + li));
    if (kLenExtra[li]) w.bits(static_cast<std::uint32_t>(len - kLenBase[li]), kLenExtra[li]);
    std::size_t di = 29;
    while (kDistBase[di] > dist) --di;
    w.code(static_cast<std::uint32_t>(di), 5);
    if (kDistExtra[di]) w.bits(static_cast<std::uint32_t>(dist - kDistBase[di]), kDistExtra[di]);
}

}  // namespace

std::string deflateBytes(std::string_view input) {
    constexpr std::size_t kWindow = 32768, kMinMatch = 3, kMaxMatch = 258;
    constexpr int kChain = 64;
    constexpr std::size_t kHashBits = 15;
    const auto* d = reinterpret_cast<const unsigned char*>(input.data());
    const std::size_t n = input.size();
    std::vector<std::int64_t> head(std::size_t{1} << kHashBits, -1), prev(kWindow, -1);
    const auto hash = [&](std::size_t i) {
        const std::uint32_t v = (static_cast<std::uint32_t>(d[i]) << 16) | (static_cast<std::uint32_t>(d[i + 1]) << 8) | d[i + 2];
        return static_cast<std::size_t>((v * 2654435761u) >> (32 - kHashBits));
    };
    const auto insert = [&](std::size_t i) {
        if (i + kMinMatch > n) return;
        const std::size_t h = hash(i);
        prev[i % kWindow] = head[h];
        head[h] = static_cast<std::int64_t>(i);
    };
    BitWriter w;
    w.bits(1, 1);  // BFINAL: one block
    w.bits(1, 2);  // BTYPE 01: fixed Huffman
    std::size_t i = 0;
    while (i < n) {
        std::size_t bestLen = 0, bestDist = 0;
        if (i + kMinMatch <= n) {
            std::int64_t cand = head[hash(i)];
            const std::size_t limit = std::min(kMaxMatch, n - i);
            for (int steps = 0; cand >= 0 && steps < kChain; ++steps) {
                const auto c = static_cast<std::size_t>(cand);
                if (c >= i || i - c > kWindow) break;
                std::size_t len = 0;
                while (len < limit && d[c + len] == d[i + len]) ++len;
                if (len > bestLen) {
                    bestLen = len;
                    bestDist = i - c;
                    if (len == limit) break;
                }
                const std::int64_t next = prev[c % kWindow];
                if (next >= cand) break;  // the slot was reused by a newer position: the chain ends
                cand = next;
            }
        }
        if (bestLen >= kMinMatch) {
            fixedMatch(w, bestLen, bestDist);
            for (std::size_t k = 0; k < bestLen; ++k) insert(i + k);
            i += bestLen;
        } else {
            fixedLiteral(w, d[i]);
            insert(i);
            ++i;
        }
    }
    fixedLiteral(w, 256);  // end of block
    w.flush();
    return std::move(w.out);
}

Result<std::string> inflateBytes(std::string_view stream, std::uint64_t declaredSize) {
    Inflater f{BitReader{reinterpret_cast<const unsigned char*>(stream.data()), stream.size()}, declaredSize, {}, {}};
    if (declaredSize <= (std::uint64_t{1} << 30)) f.out.reserve(static_cast<std::size_t>(declaredSize));
    if (!f.run()) return Result<std::string>::fail(kDeflateError, "the compressed data is damaged: " + f.reason);
    return std::move(f.out);
}

}  // namespace mg::ws
