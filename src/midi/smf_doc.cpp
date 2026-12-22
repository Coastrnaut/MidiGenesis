// MG-917 (Round 7 G3): smf.py's event model over readSmf, its writer, the E64 rebuild, the E07 compare and the two
// private writers of the experiment scripts (validity.py smf_bytes, e59 write_smf). Header: midigenesis/midi/smf_doc.h.
// Qt-free; integer arithmetic and std::to_chars only, so the output is the same on every platform.
#include "midigenesis/midi/smf_doc.h"

#include "midigenesis/core/portable_math.h"  // MG-3786

#include <algorithm>
#include <charconv>
#include <cmath>
#include <deque>
#include <map>
#include <numeric>
#include <set>
#include <string_view>
#include <tuple>

#include "midigenesis/midi/smf.h"

namespace mg::midi::doc {

namespace {

using Bytes = std::vector<std::uint8_t>;

std::string toHex(const std::vector<std::uint8_t>& d) {
    static const char* digits = "0123456789abcdef";
    std::string s;
    s.reserve(d.size() * 2);
    for (auto c : d) {
        s.push_back(digits[c >> 4]);
        s.push_back(digits[c & 15]);
    }
    return s;
}

Result<Bytes> fromHex(const std::string& s) {
    auto val = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    if (s.size() % 2) return Result<Bytes>::fail("smf.doc.hex", "a hex payload has an odd number of digits");
    Bytes out;
    for (std::size_t i = 0; i < s.size(); i += 2) {
        int h = val(s[i]), l = val(s[i + 1]);
        if (h < 0 || l < 0) return Result<Bytes>::fail("smf.doc.hex", "a hex payload has a character that is not a hex digit");
        out.push_back(static_cast<std::uint8_t>(h * 16 + l));
    }
    return out;
}

std::string latin1ToUtf8(const std::string& raw) {
    std::string out;
    for (unsigned char c : raw) {
        if (c < 0x80) {
            out.push_back(static_cast<char>(c));
        } else {
            out.push_back(static_cast<char>(0xC0 | (c >> 6)));
            out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
        }
    }
    return out;
}

Result<std::string> utf8ToLatin1(const std::string& s) {
    std::string out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            out.push_back(static_cast<char>(c));
        } else if ((c == 0xC2 || c == 0xC3) && i + 1 < s.size() && (static_cast<unsigned char>(s[i + 1]) & 0xC0) == 0x80) {
            out.push_back(static_cast<char>(((c & 0x1F) << 6) | (static_cast<unsigned char>(s[i + 1]) & 0x3F)));
            ++i;
        } else {
            return Result<std::string>::fail("smf.doc.track_name", "a track name has a character outside Latin-1");
        }
    }
    return out;
}

void vlq(Bytes& out, std::uint64_t v) {
    std::uint8_t tmp[10];
    int n = 0;
    tmp[n++] = static_cast<std::uint8_t>(v & 0x7F);
    while (v > 0x7F) {
        v >>= 7;
        tmp[n++] = static_cast<std::uint8_t>((v & 0x7F) | 0x80);
    }
    while (n) out.push_back(tmp[--n]);
}

void be(Bytes& out, std::uint64_t v, int width) {
    for (int k = width - 1; k >= 0; --k) out.push_back(static_cast<std::uint8_t>((v >> (8 * k)) & 0xFF));
}

void chunk(Bytes& out, const char* tag, const Bytes& body) {
    out.insert(out.end(), tag, tag + 4);
    be(out, body.size(), 4);
    out.insert(out.end(), body.begin(), body.end());
}

const char* kindName(Kind k) {
    switch (k) {
        case Kind::On: return "on";
        case Kind::Off: return "off";
        case Kind::Tempo: return "tempo";
        case Kind::Metre: return "metre";
        case Kind::Meta: return "meta";
        case Kind::Ctl: return "ctl";
    }
    return "meta";
}

Status rangeError(const std::string& what) { return Status::fail("smf.doc.event_range", what); }

Result<Bytes> eventBytes(const Event& e) {
    Bytes b;
    auto byteOk = [](std::int64_t v, std::int64_t hi) { return v >= 0 && v <= hi; };
    switch (e.kind) {
        case Kind::On:
            if (!byteOk(e.a, 15) || !byteOk(e.b, 127) || !byteOk(e.c, 127)) return rangeError("a note-on needs channel 0-15, pitch and velocity 0-127").error();
            return Bytes{static_cast<std::uint8_t>(0x90 | e.a), static_cast<std::uint8_t>(e.b), static_cast<std::uint8_t>(e.c)};
        case Kind::Off:
            if (!byteOk(e.a, 15) || !byteOk(e.b, 127)) return rangeError("a note-off needs channel 0-15 and pitch 0-127").error();
            return Bytes{static_cast<std::uint8_t>(0x80 | e.a), static_cast<std::uint8_t>(e.b), 0};
        case Kind::Tempo:
            if (!byteOk(e.a, 0xFFFFFF)) return rangeError("a tempo must fit three bytes").error();
            b = {0xFF, 0x51, 0x03};
            be(b, static_cast<std::uint64_t>(e.a), 3);
            return b;
        case Kind::Metre: {
            if (!byteOk(e.a, 255) || e.b < 1) return rangeError("a metre needs a numerator 0-255 and a denominator of at least 1").error();
            int bits = 0;
            for (std::uint64_t v = static_cast<std::uint64_t>(e.b); v; v >>= 1) ++bits;
            return Bytes{0xFF, 0x58, 4, static_cast<std::uint8_t>(e.a), static_cast<std::uint8_t>(bits - 1), 24, 8};
        }
        case Kind::Meta:
        case Kind::Ctl: {
            auto data = fromHex(e.hex);
            if (!data) return data.error();
            if (!byteOk(e.a, 255)) return rangeError("a meta type or status must be 0-255").error();
            if (e.kind == Kind::Meta) {
                b = {0xFF, static_cast<std::uint8_t>(e.a)};
                vlq(b, data.value().size());
            } else {
                b = {static_cast<std::uint8_t>(e.a)};
                if (e.a == 0xF0 || e.a == 0xF7) vlq(b, data.value().size());
            }
            b.insert(b.end(), data.value().begin(), data.value().end());
            return b;
        }
    }
    return b;
}

// A tick scaled by num/den as a reduced fraction (E07 uses Fraction(ppq_a, ppq_b)).
struct Frac {
    std::int64_t n = 0, d = 1;
    auto operator<=>(const Frac&) const = default;
};
Frac scaled(std::int64_t t, std::int64_t num, std::int64_t den) {
    std::int64_t n = t * num, d = den;
    std::int64_t g = std::gcd(n < 0 ? -n : n, d);
    if (g == 0) g = 1;
    return Frac{n / g, d / g};
}

using NoteKey = std::tuple<std::string, Frac, std::int64_t, Frac, std::int64_t, std::int64_t>;

std::map<NoteKey, std::int64_t> namedNotes(const Doc& d, std::int64_t num, std::int64_t den) {
    std::map<NoteKey, std::int64_t> out;
    for (const auto& n : notes(d))
        ++out[NoteKey{d.tracks[static_cast<std::size_t>(n[0])].name, scaled(n[1], num, den), n[2], scaled(n[3], num, den), n[4], n[5]}];
    return out;
}

std::string lowerAscii(std::string s) {
    for (auto& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

bool endsWith(const std::string& s, const std::string& t) { return s.size() >= t.size() && s.compare(s.size() - t.size(), t.size(), t) == 0; }

// e07 covered(): an SMF drop-report item covers a difference of its track (or of any track when it names none).
bool covered(const std::string& kind, const Json& track, const JsonArray& items) {
    for (const auto& it : items) {
        if (!it.isObject()) continue;
        const std::string target = it["target"].isString() ? lowerAscii(it["target"].asString()) : std::string();
        if (!endsWith(target, ".mid") && !endsWith(target, ".midi")) continue;
        const std::string ikind = it["kind"].isString() ? lowerAscii(it["kind"].asString()) : std::string();
        const Json& itrack = it["trackName"];
        if (kind == "notes" && (itrack.isNull() || itrack == track)) return true;
        if ((kind == "tempo" || kind == "metre") &&
            (ikind.find(kind) != std::string::npos || ikind.find("time_signature") != std::string::npos || (itrack.isNull() && it["track"].isNull())))
            return true;
    }
    return false;
}

}  // namespace

double pyRound6(double x) {
    char buf[400];
    auto r = std::to_chars(buf, buf + sizeof buf, x, std::chars_format::fixed, 6);
    double v = x;
    std::from_chars(buf, r.ptr, v);
    return v;
}

Result<Doc> read(const std::vector<std::uint8_t>& bytes) {
    auto f = readSmf(bytes);
    if (!f) return f.error();
    Doc d;
    d.format = f.value().format;
    d.ppq = f.value().division;
    for (const auto& rt : f.value().tracks) {
        Track t;
        for (const auto& re : rt.events) {
            Event e;
            e.tick = re.tick;
            if (re.isMeta()) {
                if (re.metaType == 0x2F) continue;
                if (re.metaType == 0x51) {
                    if (re.data.size() > 7) return Result<Doc>::fail("smf.doc.tempo", "a tempo payload longer than 7 bytes");
                    e.kind = Kind::Tempo;
                    for (auto c : re.data) e.a = (e.a << 8) | c;
                } else if (re.metaType == 0x58) {
                    if (re.data.size() < 2) return Result<Doc>::fail("smf.doc.metre", "a time signature payload shorter than 2 bytes");
                    if (re.data[1] > 62) return Result<Doc>::fail("smf.doc.metre", "a time signature denominator above 2^62");
                    e.kind = Kind::Metre;
                    e.a = re.data[0];
                    e.b = std::int64_t(1) << re.data[1];
                } else {
                    if (re.metaType == 0x03 && t.name.empty()) t.name.assign(re.data.begin(), re.data.end());
                    e.kind = Kind::Meta;
                    e.a = re.metaType;
                    e.hex = toHex(re.data);
                }
            } else if (re.isSysEx()) {
                e.kind = Kind::Ctl;
                e.a = re.status;
                e.hex = toHex(re.data);
            } else {
                const int hi = re.kind();
                if (hi == 0x90 && re.data.size() == 2 && re.data[1] > 0) {
                    e.kind = Kind::On;
                    e.a = re.channel();
                    e.b = re.data[0];
                    e.c = re.data[1];
                } else if (hi == 0x80 || hi == 0x90) {
                    e.kind = Kind::Off;
                    e.a = re.channel();
                    e.b = re.data.empty() ? 0 : re.data[0];
                } else {
                    e.kind = Kind::Ctl;
                    e.a = re.status;
                    e.hex = toHex(re.data);
                }
            }
            t.events.push_back(std::move(e));
        }
        d.tracks.push_back(std::move(t));
    }
    return d;
}

std::vector<Note> notes(const Doc& d) {
    std::vector<Note> out;
    for (std::size_t t = 0; t < d.tracks.size(); ++t) {
        std::map<std::pair<std::int64_t, std::int64_t>, std::deque<std::pair<std::int64_t, std::int64_t>>> open;
        for (const auto& e : d.tracks[t].events) {
            if (e.kind == Kind::On) {
                open[{e.a, e.b}].push_back({e.tick, e.c});
            } else if (e.kind == Kind::Off) {
                auto it = open.find({e.a, e.b});
                if (it == open.end() || it->second.empty()) continue;
                auto [on, vel] = it->second.front();
                it->second.pop_front();
                out.push_back(Note{static_cast<std::int64_t>(t), on, e.b, e.tick - on, vel, e.a});
            }
        }
    }
    std::sort(out.begin(), out.end());
    return out;
}

std::vector<std::array<std::int64_t, 2>> tempoMap(const Doc& d) {
    std::set<std::array<std::int64_t, 2>> s;
    for (const auto& t : d.tracks)
        for (const auto& e : t.events)
            if (e.kind == Kind::Tempo) s.insert({e.tick, e.a});
    return {s.begin(), s.end()};
}

std::vector<std::array<std::int64_t, 3>> metreMap(const Doc& d) {
    std::set<std::array<std::int64_t, 3>> s;
    for (const auto& t : d.tracks)
        for (const auto& e : t.events)
            if (e.kind == Kind::Metre) s.insert({e.tick, e.a, e.b});
    return {s.begin(), s.end()};
}

Json eventJson(const Event& e) {
    Json j = Json::array();
    j.push(Json(e.tick));
    j.push(kindName(e.kind));
    switch (e.kind) {
        case Kind::On:
            j.push(Json(e.a));
            j.push(Json(e.b));
            j.push(Json(e.c));
            break;
        case Kind::Off:
        case Kind::Metre:
            j.push(Json(e.a));
            j.push(Json(e.b));
            break;
        case Kind::Tempo:
            j.push(Json(e.a));
            break;
        case Kind::Meta:
        case Kind::Ctl:
            j.push(Json(e.a));
            j.push(e.hex);
            break;
    }
    return j;
}

Result<Event> eventFromJson(const Json& j) {
    using R = Result<Event>;
    if (!j.isArray() || j.size() < 3 || !j.asArray()[0].isInt() || !j.asArray()[1].isString())
        return R::fail("smf.doc.event", "an event is an array [tick, kind, values...]");
    const auto& a = j.asArray();
    Event e;
    e.tick = a[0].asInt();
    if (e.tick < 0) return R::fail("smf.doc.event", "an event tick is negative");
    const std::string k = a[1].asString();
    auto ints = [&](std::size_t n) {
        if (a.size() != 2 + n) return false;
        for (std::size_t i = 2; i < a.size(); ++i)
            if (!a[i].isInt()) return false;
        return true;
    };
    if (k == "on" && ints(3)) {
        e.kind = Kind::On;
        e.c = a[4].asInt();
    } else if (k == "off" && ints(2)) {
        e.kind = Kind::Off;
    } else if (k == "tempo" && ints(1)) {
        e.kind = Kind::Tempo;
    } else if (k == "metre" && ints(2)) {
        e.kind = Kind::Metre;
    } else if ((k == "meta" || k == "ctl") && a.size() == 4 && a[2].isInt() && a[3].isString()) {
        e.kind = k == "meta" ? Kind::Meta : Kind::Ctl;
        e.hex = lowerAscii(a[3].asString());
    } else {
        return R::fail("smf.doc.event", "unknown event kind or wrong values: " + j.dump());
    }
    e.a = a[2].asInt();
    if (e.kind == Kind::On || e.kind == Kind::Off || e.kind == Kind::Metre) e.b = a[3].asInt();
    return e;
}

Json toJson(const Doc& d) {
    Json j = Json::object();
    j["format"] = Json(static_cast<std::int64_t>(d.format));
    j["ppq"] = Json(static_cast<std::int64_t>(d.ppq));
    Json tracks = Json::array();
    for (const auto& t : d.tracks) {
        Json tj = Json::object();
        tj["name"] = latin1ToUtf8(t.name);
        Json ev = Json::array();
        for (const auto& e : t.events) ev.push(eventJson(e));
        tj["events"] = std::move(ev);
        tracks.push(std::move(tj));
    }
    j["tracks"] = std::move(tracks);
    return j;
}

Result<Doc> fromJson(const Json& j) {
    using R = Result<Doc>;
    if (!j.isObject() || !j["format"].isInt() || !j["ppq"].isInt() || !j["tracks"].isArray())
        return R::fail("smf.doc.shape", "the song needs format, ppq and tracks (as studio smf dump prints them)");
    Doc d;
    d.format = static_cast<int>(j["format"].asInt());
    d.ppq = static_cast<int>(j["ppq"].asInt());
    if (j["format"].asInt() < 0 || j["format"].asInt() > 0xFFFF || j["ppq"].asInt() < 1 || j["ppq"].asInt() > 0x7FFF)
        return R::fail("smf.doc.shape", "format must be 0-65535 and ppq 1-32767");
    for (const auto& tj : j["tracks"].asArray()) {
        if (!tj.isObject() || !tj["events"].isArray()) return R::fail("smf.doc.shape", "a track needs an events array");
        Track t;
        auto name = utf8ToLatin1(tj["name"].isString() ? tj["name"].asString() : std::string());
        if (!name) return name.error();
        t.name = name.value();
        for (const auto& ej : tj["events"].asArray()) {
            auto e = eventFromJson(ej);
            if (!e) return e.error();
            t.events.push_back(e.value());
        }
        d.tracks.push_back(std::move(t));
    }
    return d;
}

Json notesJson(const std::vector<Note>& n) {
    Json j = Json::array();
    for (const auto& x : n) {
        Json r = Json::array();
        for (auto v : x) r.push(Json(v));
        j.push(std::move(r));
    }
    return j;
}

Result<std::vector<Note>> notesFromJson(const Json& j) {
    using R = Result<std::vector<Note>>;
    if (!j.isArray()) return R::fail("smf.doc.notes", "notes is an array of [track, onset, pitch, duration, velocity, channel]");
    std::vector<Note> out;
    for (const auto& r : j.asArray()) {
        if (!r.isArray() || r.size() != 6) return R::fail("smf.doc.notes", "a note is [track, onset, pitch, duration, velocity, channel]");
        Note n{};
        for (std::size_t i = 0; i < 6; ++i) {
            if (!r.asArray()[i].isInt()) return R::fail("smf.doc.notes", "note values are whole numbers");
            n[i] = r.asArray()[i].asInt();
        }
        out.push_back(n);
    }
    return out;
}

Json firstDifference(const Doc& a, const Doc& b) {
    if (a.ppq != b.ppq || a.format != b.format) {
        Json j = Json::object();
        j["track"] = Json();
        j["track_name"] = "header";
        j["event_index"] = Json();
        j["tick"] = Json(static_cast<std::int64_t>(0));
        Json x = Json::array(), y = Json::array();
        x.push(Json(static_cast<std::int64_t>(a.format)));
        x.push(Json(static_cast<std::int64_t>(a.ppq)));
        y.push(Json(static_cast<std::int64_t>(b.format)));
        y.push(Json(static_cast<std::int64_t>(b.ppq)));
        j["a"] = std::move(x);
        j["b"] = std::move(y);
        return j;
    }
    static const std::vector<Event> none;
    const std::size_t nt = std::max(a.tracks.size(), b.tracks.size());
    for (std::size_t t = 0; t < nt; ++t) {
        const auto& ea = t < a.tracks.size() ? a.tracks[t].events : none;
        const auto& eb = t < b.tracks.size() ? b.tracks[t].events : none;
        for (std::size_t k = 0; k < std::max(ea.size(), eb.size()); ++k) {
            const Event* x = k < ea.size() ? &ea[k] : nullptr;
            const Event* y = k < eb.size() ? &eb[k] : nullptr;
            if (x && y && *x == *y) continue;
            Json j = Json::object();
            j["track"] = Json(static_cast<std::int64_t>(t));
            j["track_name"] = latin1ToUtf8(t < a.tracks.size() ? a.tracks[t].name : b.tracks[t].name);
            j["event_index"] = Json(static_cast<std::int64_t>(k));
            j["tick"] = Json((x ? x : y)->tick);
            j["a"] = x ? eventJson(*x) : Json();
            j["b"] = y ? eventJson(*y) : Json();
            return j;
        }
    }
    return Json();
}

Result<std::vector<std::uint8_t>> write(const Doc& d) {
    using R = Result<Bytes>;
    if (d.format < 0 || d.format > 0xFFFF || d.ppq < 0 || d.ppq > 0xFFFF || d.tracks.size() > 0xFFFF)
        return R::fail("smf.doc.shape", "format, track count and ppq must fit two bytes");
    Bytes out{'M', 'T', 'h', 'd'};
    be(out, 6, 4);
    be(out, static_cast<std::uint64_t>(d.format), 2);
    be(out, d.tracks.size(), 2);
    be(out, static_cast<std::uint64_t>(d.ppq), 2);
    for (const auto& t : d.tracks) {
        Bytes body;
        std::int64_t last = 0;
        for (const auto& e : t.events) {
            if (e.tick < last)
                return R::fail("smf.doc.ticks_decrease", "event ticks decrease in track '" + latin1ToUtf8(t.name) + "': " + std::to_string(e.tick) +
                                                             " after " + std::to_string(last));
            auto eb = eventBytes(e);
            if (!eb) return eb.error();
            vlq(body, static_cast<std::uint64_t>(e.tick - last));
            body.insert(body.end(), eb.value().begin(), eb.value().end());
            last = e.tick;
        }
        body.insert(body.end(), {0x00, 0xFF, 0x2F, 0x00});
        chunk(out, "MTrk", body);
    }
    return out;
}

Result<Doc> rebuild(const Doc& d, const std::vector<Note>& ns) {
    Doc out = d;
    for (auto& t : out.tracks)
        t.events.erase(std::remove_if(t.events.begin(), t.events.end(), [](const Event& e) { return e.kind == Kind::On || e.kind == Kind::Off; }),
                       t.events.end());
    for (const auto& n : ns) {
        if (n[0] < 0 || static_cast<std::size_t>(n[0]) >= out.tracks.size())
            return Result<Doc>::fail("smf.doc.notes", "a note names track " + std::to_string(n[0]) + ", which the song does not have");
        auto& ev = out.tracks[static_cast<std::size_t>(n[0])].events;
        Event on;
        on.tick = n[1];
        on.kind = Kind::On;
        on.a = n[5];
        on.b = n[2];
        on.c = n[4];
        Event off;
        off.tick = n[1] + n[3];
        off.kind = Kind::Off;
        off.a = n[5];
        off.b = n[2];
        ev.push_back(on);
        ev.push_back(off);
    }
    auto rank = [](const Event& e) { return e.kind == Kind::Off ? 1 : e.kind == Kind::On ? 2 : 0; };
    for (auto& t : out.tracks)
        std::stable_sort(t.events.begin(), t.events.end(), [&](const Event& x, const Event& y) {
            return x.tick != y.tick ? x.tick < y.tick : rank(x) < rank(y);
        });
    return out;
}

Json compareNotes(const Doc& a, const Doc& b, const Json* dropItems) {
    const auto na = namedNotes(a, 1, 1);
    const auto nb = namedNotes(b, a.ppq, b.ppq);
    std::int64_t notesA = 0, notesB = 0, exact = 0, lost = 0, added = 0;
    std::map<std::pair<std::string, std::string>, std::int64_t> diffs;  // (kind, track name) -> count
    for (const auto& [k, c] : na) notesA += c;
    for (const auto& [k, c] : nb) notesB += c;
    std::set<NoteKey> keys;
    for (const auto& [k, c] : na) keys.insert(k);
    for (const auto& [k, c] : nb) keys.insert(k);
    std::map<std::pair<Frac, std::int64_t>, std::int64_t> pa, pb;
    for (const auto& k : keys) {
        auto ia = na.find(k);
        auto ib = nb.find(k);
        const std::int64_t ca = ia == na.end() ? 0 : ia->second, cb = ib == nb.end() ? 0 : ib->second;
        exact += std::min(ca, cb);
        if (ca > cb) lost += ca - cb;
        if (cb > ca) added += cb - ca;
        if (ca != cb) diffs[{"notes", std::get<0>(k)}] += ca > cb ? ca - cb : cb - ca;
        if (ca) pa[{std::get<1>(k), std::get<2>(k)}] += ca;
        if (cb) pb[{std::get<1>(k), std::get<2>(k)}] += cb;
    }
    std::set<std::array<Frac, 2>> ta, tb;
    for (const auto& x : tempoMap(a)) ta.insert({Frac{x[0], 1}, Frac{x[1], 1}});
    for (const auto& x : tempoMap(b)) tb.insert({scaled(x[0], a.ppq, b.ppq), Frac{x[1], 1}});
    std::set<std::array<Frac, 3>> ma, mb;
    for (const auto& x : metreMap(a)) ma.insert({Frac{x[0], 1}, Frac{x[1], 1}, Frac{x[2], 1}});
    for (const auto& x : metreMap(b)) mb.insert({scaled(x[0], a.ppq, b.ppq), Frac{x[1], 1}, Frac{x[2], 1}});
    auto symdiff = [](const auto& x, const auto& y) {
        std::int64_t n = 0;
        for (const auto& v : x) n += !y.count(v);
        for (const auto& v : y) n += !x.count(v);
        return n;
    };
    const bool tempoSame = ta == tb, metreSame = ma == mb;
    if (!tempoSame) diffs[{"tempo", "\x01none"}] = symdiff(ta, tb);
    if (!metreSame) diffs[{"metre", "\x01none"}] = symdiff(ma, mb);
    std::int64_t tp = 0, sa = 0, sb = 0;
    for (const auto& [k, c] : pa) {
        sa += c;
        auto it = pb.find(k);
        if (it != pb.end()) tp += std::min(c, it->second);
    }
    for (const auto& [k, c] : pb) sb += c;
    const std::int64_t fp = sb - tp, fn = sa - tp;
    const double prec = tp + fp ? static_cast<double>(tp) / static_cast<double>(tp + fp) : 1.0;
    const double rec = tp + fn ? static_cast<double>(tp) / static_cast<double>(tp + fn) : 1.0;
    // Rows sorted as e07 sorts them: by kind, then str(track) (None prints as "None").
    struct Row {
        std::string kind, sortKey;
        Json track;
        std::int64_t count;
    };
    std::vector<Row> rows;
    for (const auto& [k, c] : diffs) {
        const bool none = k.second == "\x01none";
        rows.push_back(Row{k.first, none ? std::string("None") : k.second, none ? Json() : Json(latin1ToUtf8(k.second)), c});
    }
    std::stable_sort(rows.begin(), rows.end(), [](const Row& x, const Row& y) { return std::tie(x.kind, x.sortKey) < std::tie(y.kind, y.sortKey); });
    Json jrows = Json::array(), reported = Json::array(), unreported = Json::array();
    for (const auto& r : rows) {
        Json o = Json::object();
        o["kind"] = r.kind;
        o["track"] = r.track;
        o["count"] = Json(r.count);
        if (dropItems) (covered(r.kind, r.track, dropItems->isArray() ? dropItems->asArray() : JsonArray{}) ? reported : unreported).push(o);
        jrows.push(std::move(o));
    }
    Json f1 = Json::object();
    f1["tp"] = Json(tp);
    f1["fp"] = Json(fp);
    f1["fn"] = Json(fn);
    f1["precision"] = Json(pyRound6(prec));
    f1["recall"] = Json(pyRound6(rec));
    f1["f1"] = Json(prec + rec != 0.0 ? pyRound6(2 * prec * rec / (prec + rec)) : 0.0);
    f1["unmatched"] = Json(fp + fn);
    Json j = Json::object();
    j["notes_a"] = Json(notesA);
    j["notes_b"] = Json(notesB);
    j["exact"] = Json(exact);
    j["lost"] = Json(lost);
    j["added"] = Json(added);
    j["diffs"] = std::move(jrows);
    j["f1"] = std::move(f1);
    j["tempo_identical"] = tempoSame;
    j["metre_identical"] = metreSame;
    if (dropItems) {
        j["reported"] = std::move(reported);
        j["unreported"] = std::move(unreported);
        j["drop_items"] = Json(static_cast<std::int64_t>(dropItems->isArray() ? dropItems->size() : 0));
    }
    return j;
}

Result<std::vector<std::uint8_t>> writeVoices(const Json& doc) {
    using R = Result<Bytes>;
    if (!doc.isObject() || !doc["voices"].isArray()) return R::fail("smf.doc.voices", "the voices layout needs {voices: [{name, notes}]}");
    const auto& voices = doc["voices"].asArray();
    if (voices.size() > 16) return R::fail("smf.doc.voices", "at most 16 voices (one channel each)");
    std::vector<Bytes> tracks;
    tracks.push_back(Bytes{0x00, 0xFF, 0x51, 0x03, 0x07, 0xA1, 0x20, 0x00, 0xFF, 0x58, 0x04, 0x04, 0x02, 0x18, 0x08, 0x00, 0xFF, 0x2F, 0x00});
    for (std::size_t ch = 0; ch < voices.size(); ++ch) {
        const Json& v = voices[ch];
        if (!v.isObject() || !v["name"].isString() || !v["notes"].isArray()) return R::fail("smf.doc.voices", "a voice needs name and notes");
        const std::string name = v["name"].asString();
        for (unsigned char c : name)
            if (c >= 0x80) return R::fail("smf.doc.voices", "a voice name must be ASCII");
        struct Ev {
            std::int64_t tick;
            int order;
            Bytes data;
        };
        std::vector<Ev> events;
        for (const auto& nt : v["notes"].asArray()) {
            if (!nt["tick"].isInt() || !nt["dur"].isInt() || !nt["pitch"].isInt()) return R::fail("smf.doc.voices", "a note needs whole tick, dur and pitch");
            const std::int64_t tick = nt["tick"].asInt(), dur = nt["dur"].asInt(), pitch = nt["pitch"].asInt();
            if (pitch < 0 || pitch > 127 || tick < 0 || dur < 0) return R::fail("smf.doc.event_range", "a voice note needs pitch 0-127 and tick, dur >= 0");
            events.push_back(Ev{tick + dur, 0, Bytes{static_cast<std::uint8_t>(0x80 | ch), static_cast<std::uint8_t>(pitch), 0}});
            events.push_back(Ev{tick, 1, Bytes{static_cast<std::uint8_t>(0x90 | ch), static_cast<std::uint8_t>(pitch), 80}});
        }
        std::stable_sort(events.begin(), events.end(), [](const Ev& x, const Ev& y) { return std::tie(x.tick, x.order) < std::tie(y.tick, y.order); });
        Bytes body{0x00, 0xFF, 0x03};
        vlq(body, name.size());
        body.insert(body.end(), name.begin(), name.end());
        std::int64_t last = 0;
        for (const auto& e : events) {
            vlq(body, static_cast<std::uint64_t>(e.tick - last));
            body.insert(body.end(), e.data.begin(), e.data.end());
            last = e.tick;
        }
        body.insert(body.end(), {0x00, 0xFF, 0x2F, 0x00});
        tracks.push_back(std::move(body));
    }
    Bytes head;
    be(head, 1, 2);
    be(head, tracks.size(), 2);
    be(head, 480, 2);
    Bytes out;
    chunk(out, "MThd", head);
    for (const auto& t : tracks) chunk(out, "MTrk", t);
    return out;
}

Result<std::vector<std::uint8_t>> writeControl(std::int64_t tempoUsec, int num, int den, const std::vector<ControlNote>& ns) {
    using R = Result<Bytes>;
    if (tempoUsec < 0 || tempoUsec > 0xFFFFFF || num < 0 || num > 255 || den < 1)
        return R::fail("smf.doc.event_range", "the control needs a tempo that fits three bytes, a numerator 0-255 and a denominator >= 1");
    struct Ev {
        std::int64_t tick;
        int order;
        Bytes data;
    };
    std::vector<Ev> ev;
    for (const auto& n : ns) {
        if (n.pitch < 0 || n.pitch > 127 || n.velocity < 0 || n.velocity > 127 || n.onset < 0 || n.duration < 0)
            return R::fail("smf.doc.event_range", "a control note needs pitch and velocity 0-127 and onset, duration >= 0");
        ev.push_back(Ev{n.onset + n.duration, 0, Bytes{0x80, static_cast<std::uint8_t>(n.pitch), 0}});
    }
    for (const auto& n : ns) ev.push_back(Ev{n.onset, 1, Bytes{0x90, static_cast<std::uint8_t>(n.pitch), static_cast<std::uint8_t>(n.velocity)}});
    std::sort(ev.begin(), ev.end(), [](const Ev& x, const Ev& y) { return std::tie(x.tick, x.order, x.data) < std::tie(y.tick, y.order, y.data); });
    Bytes body{0x00, 0xFF, 0x51, 0x03};
    be(body, static_cast<std::uint64_t>(tempoUsec), 3);
    body.insert(body.end(), {0x00, 0xFF, 0x58, 4, static_cast<std::uint8_t>(num), static_cast<std::uint8_t>(std::floor(pmath::log2(static_cast<double>(den)))), 24, 8});
    body.insert(body.end(), {0x00, 0xFF, 0x59, 0x02, 0x00, 0x00});
    std::int64_t now = 0;
    for (const auto& e : ev) {
        vlq(body, static_cast<std::uint64_t>(e.tick - now));
        body.insert(body.end(), e.data.begin(), e.data.end());
        now = e.tick;
    }
    body.insert(body.end(), {0x00, 0xFF, 0x2F, 0x00});
    Bytes head;
    be(head, 0, 2);
    be(head, 1, 2);
    be(head, 480, 2);
    Bytes out;
    chunk(out, "MThd", head);
    chunk(out, "MTrk", body);
    return out;
}

// ---- one cell of a song file (MG-3436) ----

namespace {

// A bar number 1..kMaxScopeBar written with digits only; 0 otherwise.
int barNumber(std::string_view t) {
    int v = 0;
    const auto r = std::from_chars(t.data(), t.data() + t.size(), v);
    const bool digits = !t.empty() && t[0] >= '0' && t[0] <= '9' && r.ec == std::errc{} && r.ptr == t.data() + t.size();
    return digits && v >= 1 && v <= kMaxScopeBar ? v : 0;
}

}  // namespace

Result<BarScope> parseBarScope(const std::string& text) {
    const std::string why = "'" + text + "' is not TRACK:BAR or TRACK:FIRST-LAST with bars counted from 1";
    const std::size_t colon = text.rfind(':');
    if (colon == std::string::npos || colon == 0) return Result<BarScope>::fail("smf.scope.syntax", why);
    const std::string_view bars = std::string_view(text).substr(colon + 1);
    const std::size_t dash = bars.find('-');
    BarScope s;
    s.track = text.substr(0, colon);
    s.from = barNumber(bars.substr(0, dash));
    s.to = dash == std::string_view::npos ? s.from : barNumber(bars.substr(dash + 1));
    if (s.from == 0 || s.to < s.from) return Result<BarScope>::fail("smf.scope.syntax", why);
    return s;
}

std::string barScopeText(const BarScope& s) {
    std::string out = s.track + ":" + std::to_string(s.from);
    if (s.to != s.from) out += "-" + std::to_string(s.to);
    return out;
}

Result<CellTicks> locateCell(const Doc& d, const BarScope& s) {
    CellTicks cell;
    std::size_t found = 0;
    for (std::size_t i = 0; i < d.tracks.size(); ++i)
        if (d.tracks[i].name == s.track) {
            cell.track = i;
            ++found;
        }
    if (found == 0) return Result<CellTicks>::fail("smf.scope.unknown_track", "the file has no track named '" + s.track + "'");
    if (found > 1) return Result<CellTicks>::fail("smf.scope.ambiguous_track", "the file has " + std::to_string(found) + " tracks named '" + s.track + "'");
    if (s.from < 1 || s.to < s.from || s.to > kMaxScopeBar)
        return Result<CellTicks>::fail("smf.scope.syntax", "bars " + std::to_string(s.from) + " to " + std::to_string(s.to) + " are not a bar range");

    const auto metres = metreMap(d);  // sorted by tick
    std::size_t next = 0;
    std::int64_t num = 4, den = 4;
    Tick at = 0;
    for (int bar = 1; bar <= s.to; ++bar) {
        if (next < metres.size() && metres[next][0] == at) {
            if (next + 1 < metres.size() && metres[next + 1][0] == at)
                return Result<CellTicks>::fail("smf.scope.metre", "two time signatures at tick " + std::to_string(at));
            num = metres[next][1];
            den = metres[next][2];
            ++next;
        }
        const std::int64_t whole = static_cast<std::int64_t>(d.ppq) * 4 * num;
        if (whole <= 0 || den <= 0 || whole % den != 0)
            return Result<CellTicks>::fail("smf.scope.metre", "a bar of " + std::to_string(num) + "/" + std::to_string(den) + " is not a whole number of ticks");
        if (bar == s.from) cell.begin = at;
        Tick end = at + whole / den;
        if (next < metres.size() && metres[next][0] < end) end = metres[next][0];  // a time signature starts a new bar
        at = end;
    }
    cell.end = at;
    return cell;
}

Result<std::vector<std::uint8_t>> outsideBytes(const std::vector<std::uint8_t>& smf, const BarScope& s) {
    auto doc = read(smf);
    if (!doc) return doc.error();
    const auto cell = locateCell(doc.value(), s);
    if (!cell) return cell.error();
    const auto file = readSmf(smf);
    if (!file) return file.error();

    // The cell's note events: each note-on in the range and the note-off it pairs with (first in, first out).
    const auto& events = file.value().tracks[cell.value().track].events;
    std::vector<bool> inCell(events.size(), false);
    std::map<std::pair<int, int>, std::deque<bool>> open;  // (channel, key) -> "starts in the cell", oldest first
    for (std::size_t i = 0; i < events.size(); ++i) {
        const RawEvent& e = events[i];
        if (e.isMeta() || e.isSysEx() || (e.kind() != 0x90 && e.kind() != 0x80) || e.data.size() < 2) continue;
        auto& sounding = open[{e.channel(), e.data[0]}];
        if (e.kind() == 0x90 && e.data[1] > 0) {
            inCell[i] = e.tick >= cell.value().begin && e.tick < cell.value().end;
            sounding.push_back(inCell[i]);
        } else if (!sounding.empty()) {
            inCell[i] = sounding.front();
            sounding.pop_front();
        }
    }

    Bytes out;
    std::size_t track = 0;
    for (std::size_t at = 0; at + 8 <= smf.size();) {
        std::size_t size = 0;
        for (std::size_t k = 4; k < 8; ++k) size = size << 8 | smf[at + k];
        const bool isTrack = std::equal(smf.begin() + static_cast<std::ptrdiff_t>(at), smf.begin() + static_cast<std::ptrdiff_t>(at + 4), "MTrk");
        const std::size_t end = std::min(smf.size(), at + 8 + size);
        if (isTrack && track == cell.value().track) {
            for (std::size_t i = 0; i < events.size(); ++i) {
                if (inCell[i]) continue;
                const RawEvent& e = events[i];
                vlq(out, static_cast<std::uint64_t>(e.tick));
                out.push_back(e.status);
                if (e.isMeta()) out.push_back(e.metaType);
                if (e.isMeta() || e.isSysEx()) vlq(out, e.data.size());
                out.insert(out.end(), e.data.begin(), e.data.end());
            }
        } else {
            out.insert(out.end(), smf.begin() + static_cast<std::ptrdiff_t>(at), smf.begin() + static_cast<std::ptrdiff_t>(end));
        }
        if (isTrack) ++track;
        at = end;
    }
    return out;
}

}  // namespace mg::midi::doc
