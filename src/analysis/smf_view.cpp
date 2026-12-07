// MG-920/MG-921 (Round 7 G4): byte-level SMF view with the semantics of scripts/experiments/smf.py (see smf_view.h).
// Read-only, Qt-free.
#include "midigenesis/analysis/smf_view.h"

#include <algorithm>
#include <deque>
#include <map>
#include <set>
#include <utility>

namespace mg::analysis::smfview {

namespace {

using Bytes = std::string;

unsigned byteAt(const Bytes& b, std::size_t i) { return static_cast<unsigned char>(b[i]); }

unsigned long long beInt(const Bytes& b, std::size_t from, std::size_t n) {
    unsigned long long v = 0;
    for (std::size_t k = 0; k < n; ++k) v = (v << 8) | (from + k < b.size() ? byteAt(b, from + k) : 0u);
    return v;
}

// smf._varlen: 7-bit groups, high bit continues. False when the body ends inside the number.
bool varlen(const Bytes& b, std::size_t& i, std::size_t end, unsigned long long& out) {
    out = 0;
    while (true) {
        if (i >= end) return false;
        const unsigned c = byteAt(b, i++);
        out = (out << 7) | (c & 0x7Fu);
        if (!(c & 0x80u)) return true;
    }
}

}  // namespace

Result<SmfView> readSmf(const std::string& data) {
    if (data.size() < 4 || data.compare(0, 4, "MThd") != 0) return Result<SmfView>::fail("smf.not_smf", "not a Standard MIDI File");
    const auto trunc = [] { return Result<SmfView>::fail("smf.truncated", "an event runs past the end of its track chunk"); };
    const std::size_t hlen = static_cast<std::size_t>(beInt(data, 4, 4));
    SmfView v;
    v.format = static_cast<int>(beInt(data, 8, 2));
    const auto ntrk = static_cast<std::size_t>(beInt(data, 10, 2));
    v.ppq = static_cast<int>(beInt(data, 12, 2));
    std::size_t i = 8 + hlen;
    std::size_t tracks = 0;
    std::set<Metre> metres;
    while (i + 8 <= data.size() && tracks < ntrk) {
        const std::size_t size = static_cast<std::size_t>(beInt(data, i + 4, 4));
        const bool isTrack = data.compare(i, 4, "MTrk") == 0;
        const std::size_t begin = i + 8;
        const std::size_t end = std::min(data.size(), begin + size);  // Python slicing stops at the data end
        i = begin + size;
        if (!isTrack) continue;
        const int t = static_cast<int>(tracks);
        std::size_t j = begin;
        long long tick = 0;
        unsigned status = 0;
        std::map<std::pair<int, int>, std::deque<std::pair<long long, int>>> open;
        while (j < end) {
            unsigned long long delta = 0;
            if (!varlen(data, j, end, delta)) return trunc();
            tick += static_cast<long long>(delta);
            if (j >= end) return trunc();
            if (byteAt(data, j) & 0x80u) status = byteAt(data, j++);
            if (status == 0xFFu) {
                if (j >= end) return trunc();
                const unsigned kind = byteAt(data, j++);
                unsigned long long n = 0;
                if (!varlen(data, j, end, n)) return trunc();
                const std::size_t p = j;
                j += static_cast<std::size_t>(n);
                if (kind == 0x58u) {
                    if (n < 2 || p + 1 >= end) return trunc();
                    metres.insert(Metre{tick, static_cast<int>(byteAt(data, p)), 1LL << byteAt(data, p + 1)});
                }
            } else if (status == 0xF0u || status == 0xF7u) {
                unsigned long long n = 0;
                if (!varlen(data, j, end, n)) return trunc();
                j += static_cast<std::size_t>(n);
            } else {
                const unsigned hi = status & 0xF0u;
                const int ch = static_cast<int>(status & 0x0Fu);
                const std::size_t width = (hi == 0xC0u || hi == 0xD0u) ? 1 : 2;
                if (j + width > end) return trunc();
                const int d0 = static_cast<int>(byteAt(data, j));
                const int d1 = width == 2 ? static_cast<int>(byteAt(data, j + 1)) : 0;
                j += width;
                if (hi == 0x90u && d1 > 0) {
                    open[{ch, d0}].emplace_back(tick, d1);
                } else if (hi == 0x80u || hi == 0x90u) {
                    auto it = open.find({ch, d0});
                    if (it != open.end() && !it->second.empty()) {
                        const auto [on, vel] = it->second.front();
                        it->second.pop_front();
                        v.notes.push_back(SmfNote{t, on, d0, tick - on, vel, ch});
                    }
                }
            }
        }
        ++tracks;
    }
    std::sort(v.notes.begin(), v.notes.end());
    v.metres.assign(metres.begin(), metres.end());
    return v;
}

long long barTicks(const SmfView& v) {
    const long long num = v.metres.empty() ? 4 : v.metres.front().numerator;
    const long long den = v.metres.empty() ? 4 : v.metres.front().denominator;
    if (den == 0) return 0;
    const long long x = static_cast<long long>(v.ppq) * 4 * num;
    // Python floor division (operands are non-negative here).
    return x / den;
}

std::pair<long long, long long> barOf(long long tick, int ppq, const std::vector<Metre>& metres) {
    std::vector<Metre> ms = metres;
    std::sort(ms.begin(), ms.end());
    if (ms.empty()) ms.push_back(Metre{0, 4, 4});
    long long start = 0, num = 4, den = 4;
    std::size_t i = 0;
    while (true) {
        while (i < ms.size() && ms[i].tick <= start) {
            num = ms[i].numerator;
            den = ms[i].denominator;
            ++i;
        }
        const long long length = den ? static_cast<long long>(ppq) * 4 * num / den : 0;
        if (length <= 0) return {start, 0};  // never loops forever on a zero-length bar
        if (tick < start + length) return {start, length};
        start += length;
    }
}

}  // namespace mg::analysis::smfview
