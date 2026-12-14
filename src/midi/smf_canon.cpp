// MG-3572: canonical Standard MIDI listing (mid-canon/1). Independent of every MIDI writer in the repository.
#include "midigenesis/midi/smf_canon.h"

#include <cstdio>

#include "midigenesis/core/project.h"

namespace mg::midi::canon {

namespace {

struct Reader {
    const std::vector<std::uint8_t>& b;
    std::size_t p = 0, end = 0;
    bool fail = false;
    std::uint8_t byte() {
        if (p >= end) {
            fail = true;
            return 0;
        }
        return b[p++];
    }
    std::uint32_t var() {
        std::uint32_t v = 0;
        for (int i = 0; i < 4; ++i) {
            const std::uint8_t c = byte();
            v = (v << 7) | (c & 0x7Fu);
            if (!(c & 0x80u)) return v;
        }
        fail = true;
        return v;
    }
};

std::uint32_t be(const std::vector<std::uint8_t>& b, std::size_t p, int n) {
    std::uint32_t v = 0;
    for (int i = 0; i < n; ++i) v = (v << 8) | b[p + static_cast<std::size_t>(i)];
    return v;
}

// Printable text: bytes 0x20..0x7E kept, backslash and quote escaped, everything else as \xHH.
std::string quoted(const std::vector<std::uint8_t>& b, std::size_t from, std::size_t n) {
    std::string out = "\"";
    char buf[8];
    for (std::size_t i = 0; i < n; ++i) {
        const std::uint8_t c = b[from + i];
        if (c == '\\' || c == '"') {
            out += '\\';
            out += static_cast<char>(c);
        } else if (c >= 0x20 && c < 0x7F) {
            out += static_cast<char>(c);
        } else {
            std::snprintf(buf, sizeof buf, "\\x%02X", c);
            out += buf;
        }
    }
    return out + "\"";
}

std::string line(std::uint64_t tick, const char* kind, std::initializer_list<long long> fields) {
    std::string s = std::to_string(tick) + " " + kind;
    for (long long f : fields) s += " " + std::to_string(f);
    return s;
}

bool decodeTrack(const std::vector<std::uint8_t>& b, std::size_t from, std::size_t to, CanonListing::Track& t, std::string& why) {
    Reader r{b, from, to};
    std::uint64_t tick = 0;
    std::uint8_t status = 0;
    bool named = false;
    while (r.p < r.end) {
        tick += r.var();
        if (r.fail) break;
        std::uint8_t c = r.byte();
        if (c == 0xFF) {
            const std::uint8_t kind = r.byte();
            const std::uint32_t n = r.var();
            if (r.fail || r.p + n > r.end) {
                r.fail = true;
                break;
            }
            const std::size_t at = r.p;
            r.p += n;
            switch (kind) {
                case 0x03:
                    if (!named && tick == 0) t.name = quoted(b, at, n);
                    named = true;
                    break;
                case 0x51:
                    if (n == 3) t.events.push_back(line(tick, "tempo", {static_cast<long long>(be(b, at, 3))}));
                    else t.events.push_back(std::to_string(tick) + " tempo-bad " + quoted(b, at, n));
                    break;
                case 0x58:
                    if (n == 4) t.events.push_back(line(tick, "metre", {b[at], b[at + 1], b[at + 2], b[at + 3]}));
                    else t.events.push_back(std::to_string(tick) + " metre-bad " + quoted(b, at, n));
                    break;
                case 0x59:
                    if (n == 2) t.events.push_back(line(tick, "key", {static_cast<std::int8_t>(b[at]), b[at + 1]}));
                    break;
                case 0x06: t.events.push_back(std::to_string(tick) + " marker " + quoted(b, at, n)); break;
                case 0x2F: r.p = r.end; break;  // end of track; its tick is left out
                default: break;                  // text, copyright, instrument, lyric, cue, names, device, port, prefix, sequencer
            }
            status = 0;  // running status is cancelled by a meta event
            continue;
        }
        if (c == 0xF0 || c == 0xF7) {
            const std::uint32_t n = r.var();
            if (r.fail || r.p + n > r.end) {
                r.fail = true;
                break;
            }
            r.p += n;
            status = 0;
            continue;
        }
        std::uint8_t d1 = 0;
        if (c & 0x80) {
            status = c;
            d1 = r.byte();
        } else {
            if (!status) {
                why = "data byte without a status at tick " + std::to_string(tick);
                return false;
            }
            d1 = c;
        }
        const int ch = status & 0x0F;
        switch (status & 0xF0) {
            case 0x80: {
                r.byte();
                t.events.push_back(line(tick, "off", {ch, d1}));
                break;
            }
            case 0x90: {
                const std::uint8_t v = r.byte();
                if (v == 0) t.events.push_back(line(tick, "off", {ch, d1}));
                else t.events.push_back(line(tick, "on", {ch, d1, v}));
                break;
            }
            case 0xA0: t.events.push_back(line(tick, "poly", {ch, d1, r.byte()})); break;
            case 0xB0: t.events.push_back(line(tick, "cc", {ch, d1, r.byte()})); break;
            case 0xC0: t.events.push_back(line(tick, "program", {ch, d1})); break;
            case 0xD0: t.events.push_back(line(tick, "pressure", {ch, d1})); break;
            case 0xE0: {
                const std::uint8_t d2 = r.byte();
                t.events.push_back(line(tick, "bend", {ch, static_cast<long long>(d1 | (d2 << 7))}));
                break;
            }
            default: why = "unexpected status byte"; return false;
        }
        if (r.fail) break;
    }
    if (r.fail) {
        why = "track data ends inside an event";
        return false;
    }
    return true;
}

}  // namespace

std::string CanonListing::text() const {
    std::string out;
    for (const auto& h : header) out += h + "\n";
    for (std::size_t i = 0; i < tracks.size(); ++i) {
        out += "track " + std::to_string(i) + " name " + (tracks[i].name.empty() ? std::string("\"\"") : tracks[i].name) + "\n";
        for (const auto& e : tracks[i].events) out += e + "\n";
    }
    return out;
}

std::string CanonListing::sha256() const { return mg::sha256Hex(text()); }

CanonListing decodeCanonical(const std::vector<std::uint8_t>& b) {
    CanonListing c;
    if (b.size() < 14 || be(b, 0, 4) != 0x4D546864u) {
        c.reason = "not a Standard MIDI file (no MThd)";
        return c;
    }
    const std::uint32_t hlen = be(b, 4, 4);
    if (hlen < 6 || 8 + static_cast<std::size_t>(hlen) > b.size()) {
        c.reason = "header chunk too short";
        return c;
    }
    const std::uint32_t format = be(b, 8, 2), count = be(b, 10, 2), division = be(b, 12, 2);
    if (format > 1) {
        c.reason = "format " + std::to_string(format) + " is not read";
        return c;
    }
    if (division & 0x8000u) {
        c.reason = "SMPTE timing is not read";
        return c;
    }
    c.header = {kCanonRules, "format " + std::to_string(format) + " ppq " + std::to_string(division) + " tracks " + std::to_string(count)};
    std::size_t p = 8 + hlen;
    while (p + 8 <= b.size() && c.tracks.size() < count) {
        const std::uint32_t id = be(b, p, 4), len = be(b, p + 4, 4);
        if (p + 8 + static_cast<std::size_t>(len) > b.size()) {
            c.reason = "chunk " + std::to_string(c.tracks.size()) + " runs past the end of the file";
            return c;
        }
        if (id == 0x4D54726Bu) {
            CanonListing::Track t;
            std::string why;
            if (!decodeTrack(b, p + 8, p + 8 + len, t, why)) {
                c.reason = "track " + std::to_string(c.tracks.size()) + ": " + why;
                return c;
            }
            c.tracks.push_back(std::move(t));
        }
        p += 8 + len;
    }
    if (c.tracks.size() != count) {
        c.reason = "header names " + std::to_string(count) + " tracks, the file holds " + std::to_string(c.tracks.size());
        return c;
    }
    c.ok = true;
    return c;
}

std::string compareCanonical(const CanonListing& a, const CanonListing& b) {
    for (std::size_t i = 0; i < a.header.size() || i < b.header.size(); ++i) {
        const std::string x = i < a.header.size() ? a.header[i] : "missing", y = i < b.header.size() ? b.header[i] : "missing";
        if (x != y) return "header: " + x + " | " + y;
    }
    for (std::size_t t = 0; t < a.tracks.size() || t < b.tracks.size(); ++t) {
        if (t >= a.tracks.size()) return "track " + std::to_string(t) + " missing in rebuilt";
        if (t >= b.tracks.size()) return "track " + std::to_string(t) + " missing in delivered";
        const auto& x = a.tracks[t];
        const auto& y = b.tracks[t];
        if (x.name != y.name) return "track " + std::to_string(t) + " name: " + x.name + " | " + y.name;
        for (std::size_t e = 0; e < x.events.size() || e < y.events.size(); ++e) {
            const std::string l = e < x.events.size() ? x.events[e] : "missing", r = e < y.events.size() ? y.events[e] : "missing";
            if (l != r) {
                const std::string& known = l != "missing" ? l : r;
                return "track " + std::to_string(t) + " event " + std::to_string(e) + " tick " + known.substr(0, known.find(' ')) + ": " + l + " | " + r;
            }
        }
    }
    return {};
}

}  // namespace mg::midi::canon
