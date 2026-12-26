// MG-3678: must-sound guards (owner decisions 140 and 141) with a versioned kit key map; see the header.
// Each function follows its review-scripts original line by line (scripts/experiments/review/review_evidence.py), so
// the two agree on the same inputs; accept.py compares them on every call (parity oracle).
#include "midigenesis/analysis/must_sound.h"

#include <algorithm>
#include <iterator>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <tuple>
#include <utility>

#include "midigenesis/analysis/lead_map.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart.h"

namespace mg::analysis::sound {

Result<Keymap> profileKeymap(std::string_view profile) {
    if (profile != "industrial")
        return Error{"sound.keymap_profile", "unknown keymap profile '" + std::string(profile) + "' (known: industrial)"};
    // The kit the album-1 checkpoint 01 renders used (full5; full4 differs only on lane 18). MG-3685 amendment 001.
    const auto text = embeddedResource("kit.keymap.industrial-full5");
    if (text.empty()) return Error{"sound.keymap_profile", "the build carries no kit.keymap.industrial-full5 resource"};
    return readKeymap(text);
}

std::vector<std::string> keymapProfiles() { return {"industrial"}; }

namespace {

using midi::NoteEvent;
using mg::Tick;
using Events = std::vector<NoteEvent>;

Error keymapError(const std::string& message) { return Error{"sound.keymap", message}; }

// ---- canonical JSON (Python json.dumps(sort_keys=True, separators=(",", ":"), ensure_ascii=True)) ----

void appendHex4(std::string& out, unsigned v) {
    char buf[8];
    std::snprintf(buf, sizeof buf, "\\u%04x", v & 0xFFFFu);
    out += buf;
}

// Decodes one UTF-8 code point at s[i]; invalid bytes are taken as Latin-1 (one byte).
unsigned nextCodePoint(std::string_view s, std::size_t& i) {
    const auto b0 = static_cast<unsigned char>(s[i]);
    auto cont = [&](std::size_t k) { return k < s.size() && (static_cast<unsigned char>(s[k]) & 0xC0) == 0x80; };
    if (b0 < 0x80) { ++i; return b0; }
    if ((b0 & 0xE0) == 0xC0 && cont(i + 1)) {
        const unsigned cp = ((b0 & 0x1Fu) << 6) | (static_cast<unsigned char>(s[i + 1]) & 0x3Fu);
        i += 2;
        return cp;
    }
    if ((b0 & 0xF0) == 0xE0 && cont(i + 1) && cont(i + 2)) {
        const unsigned cp = ((b0 & 0x0Fu) << 12) | ((static_cast<unsigned char>(s[i + 1]) & 0x3Fu) << 6) |
                            (static_cast<unsigned char>(s[i + 2]) & 0x3Fu);
        i += 3;
        return cp;
    }
    if ((b0 & 0xF8) == 0xF0 && cont(i + 1) && cont(i + 2) && cont(i + 3)) {
        const unsigned cp = ((b0 & 0x07u) << 18) | ((static_cast<unsigned char>(s[i + 1]) & 0x3Fu) << 12) |
                            ((static_cast<unsigned char>(s[i + 2]) & 0x3Fu) << 6) | (static_cast<unsigned char>(s[i + 3]) & 0x3Fu);
        i += 4;
        return cp;
    }
    ++i;
    return b0;
}

void appendString(std::string& out, std::string_view s) {
    out += '"';
    for (std::size_t i = 0; i < s.size();) {
        const unsigned cp = nextCodePoint(s, i);
        switch (cp) {
            case '"': out += "\\\""; continue;
            case '\\': out += "\\\\"; continue;
            case '\n': out += "\\n"; continue;
            case '\r': out += "\\r"; continue;
            case '\t': out += "\\t"; continue;
            case '\b': out += "\\b"; continue;
            case '\f': out += "\\f"; continue;
            default: break;
        }
        if (cp >= 0x20 && cp < 0x7F) {
            out += static_cast<char>(cp);
        } else if (cp < 0x10000) {
            appendHex4(out, cp);
        } else {
            const unsigned v = cp - 0x10000;
            appendHex4(out, 0xD800 + (v >> 10));
            appendHex4(out, 0xDC00 + (v & 0x3FF));
        }
    }
    out += '"';
}

void appendDouble(std::string& out, double d) {
    if (std::isnan(d)) { out += "NaN"; return; }
    if (std::isinf(d)) { out += d > 0 ? "Infinity" : "-Infinity"; return; }
    char buf[64];
    auto r = std::to_chars(buf, buf + sizeof buf, d);
    std::string text(buf, r.ptr);
    if (text.find_first_of(".en") == std::string::npos) text += ".0";  // Python writes 1.0, not 1
    out += text;
}

void appendCanonical(std::string& out, const Json& v) {
    switch (v.type()) {
        case Json::Type::Null: out += "null"; return;
        case Json::Type::Bool: out += v.asBool() ? "true" : "false"; return;
        case Json::Type::Int: out += std::to_string(v.asInt()); return;
        case Json::Type::Double: appendDouble(out, v.asDouble()); return;
        case Json::Type::String: appendString(out, v.asString()); return;
        case Json::Type::Array: {
            out += '[';
            bool first = true;
            for (const auto& x : v.asArray()) {
                if (!first) out += ',';
                first = false;
                appendCanonical(out, x);
            }
            out += ']';
            return;
        }
        case Json::Type::Object: {
            out += '{';
            bool first = true;
            for (const auto& [k, x] : v.asObject()) {  // std::map: UTF-8 byte order is code point order
                if (!first) out += ',';
                first = false;
                appendString(out, k);
                out += ':';
                appendCanonical(out, x);
            }
            out += '}';
            return;
        }
    }
}

// ---- the key order of the "lanes" object (Json keeps objects sorted; the word match takes the file's first lane) ----

struct Scanner {
    std::string_view s;
    std::size_t i = 0;
    void ws() { while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\n' || s[i] == '\r')) ++i; }
    static void putUtf8(std::string& out, unsigned cp) {
        if (cp < 0x80) out += static_cast<char>(cp);
        else if (cp < 0x800) { out += static_cast<char>(0xC0 | (cp >> 6)); out += static_cast<char>(0x80 | (cp & 0x3F)); }
        else if (cp < 0x10000) {
            out += static_cast<char>(0xE0 | (cp >> 12)); out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        } else {
            out += static_cast<char>(0xF0 | (cp >> 18)); out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F)); out += static_cast<char>(0x80 | (cp & 0x3F));
        }
    }
    unsigned hex4() {
        unsigned v = 0;
        for (int k = 0; k < 4 && i < s.size(); ++k, ++i) {
            const char c = s[i];
            v = v * 16 + static_cast<unsigned>(c >= '0' && c <= '9' ? c - '0' : (c | 0x20) - 'a' + 10);
        }
        return v;
    }
    std::string str() {  // at '"'
        std::string out;
        ++i;
        while (i < s.size() && s[i] != '"') {
            if (s[i] != '\\') { out += s[i++]; continue; }
            ++i;
            const char c = i < s.size() ? s[i++] : '"';
            switch (c) {
                case 'n': out += '\n'; break;
                case 'r': out += '\r'; break;
                case 't': out += '\t'; break;
                case 'b': out += '\b'; break;
                case 'f': out += '\f'; break;
                case 'u': {
                    unsigned cp = hex4();
                    if (cp >= 0xD800 && cp < 0xDC00 && i + 1 < s.size() && s[i] == '\\' && s[i + 1] == 'u') {
                        i += 2;
                        const unsigned lo = hex4();
                        cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                    }
                    putUtf8(out, cp);
                    break;
                }
                default: out += c; break;
            }
        }
        ++i;
        return out;
    }
    void skip() {
        ws();
        if (i >= s.size()) return;
        if (s[i] == '"') { str(); return; }
        if (s[i] == '{' || s[i] == '[') {
            const char close = s[i] == '{' ? '}' : ']';
            ++i;
            ws();
            while (i < s.size() && s[i] != close) {
                skip();
                ws();
                if (i < s.size() && (s[i] == ',' || s[i] == ':')) ++i;
                ws();
            }
            ++i;
            return;
        }
        while (i < s.size() && s[i] != ',' && s[i] != '}' && s[i] != ']' && s[i] != ' ' && s[i] != '\n' && s[i] != '\r' &&
               s[i] != '\t')
            ++i;
    }
    // Keys of an object (at '{') in file order, first occurrence only.
    std::vector<std::string> keys(const std::string& want, std::vector<std::string>* inner) {
        std::vector<std::string> out;
        ws();
        if (i >= s.size() || s[i] != '{') return out;
        ++i;
        ws();
        while (i < s.size() && s[i] == '"') {
            std::string k = str();
            ws();
            if (i < s.size() && s[i] == ':') ++i;
            ws();
            if (inner && k == want && i < s.size() && s[i] == '{' && inner->empty()) *inner = keys({}, nullptr);
            else skip();
            if (std::find(out.begin(), out.end(), k) == out.end()) out.push_back(std::move(k));
            ws();
            if (i < s.size() && s[i] == ',') ++i;
            ws();
        }
        if (i < s.size() && s[i] == '}') ++i;
        return out;
    }
};

bool isKey(const Json& v) { return v.isInt() && v.asInt() >= 0 && v.asInt() <= 127; }
bool spanOf(const Json& v, Span& out) {
    if (!v.isArray() || v.size() != 2 || !isKey(v.asArray()[0]) || !isKey(v.asArray()[1])) return false;
    out = {static_cast<int>(v.asArray()[0].asInt()), static_cast<int>(v.asArray()[1].asInt())};
    return out.lo <= out.hi;
}
bool spansOf(const Json& v, std::vector<Span>& out) {
    if (!v.isArray()) return false;
    for (const auto& x : v.asArray()) {
        Span s;
        if (!spanOf(x, s)) return false;
        out.push_back(s);
    }
    return true;
}

// Python's repr for the review scripts' cell sort (sorted(cells, key=str)): Latin-1 text compared by code point.
std::string pyRepr(const std::string& latin1) {
    const bool single = latin1.find('\'') == std::string::npos || latin1.find('"') != std::string::npos;
    const char q = single ? '\'' : '"';
    std::string out(1, q);
    for (const char ch : latin1) {
        const auto c = static_cast<unsigned char>(ch);
        if (c == '\\') out += "\\\\";
        else if (c == static_cast<unsigned char>(q)) { out += '\\'; out += q; }
        else if (c == '\t') out += "\\t";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c < 0x20 || (c >= 0x7F && c <= 0xA0) || c == 0xAD) {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\x%02x", c);
            out += buf;
        } else out += static_cast<char>(c);
    }
    out += q;
    return out;
}
std::string pyOpt(const std::optional<int>& v) { return v ? std::to_string(*v) : "None"; }

Json opt(const std::optional<int>& v) { return v ? Json(static_cast<std::int64_t>(*v)) : Json(); }

// The dialect most of whose own track names stand in `names`; none when neither or both equally.
std::optional<chart::Dialect> dialectOf(const std::set<std::string>& names) {
    auto count = [&](chart::Dialect d) {
        const auto& lanes = chart::dialectInfo(d).lanes;
        return std::count_if(lanes.begin(), lanes.end(), [&](const auto& l) { return names.count(l.trackName) > 0; });
    };
    const auto industrial = count(chart::Dialect::Industrial), funk = count(chart::Dialect::Funk);
    if (industrial == funk) return std::nullopt;
    return industrial > funk ? chart::Dialect::Industrial : chart::Dialect::Funk;
}

// The lane number in front of a name: 11 for "11 Chord chops guitar" and "11"; -1 when there is none.
int laneNumber(const std::string& name) {
    int n = -1;
    const auto r = std::from_chars(name.data(), name.data() + name.size(), n);
    const bool ends = r.ptr == name.data() + name.size() || *r.ptr == ' ';
    return r.ec == std::errc() && ends && n >= 0 ? n : -1;
}

// MG-4847: finds the map's lane of a track: the exact track name, else the track's exact lane code, else the lane number.
// Words are never compared. Two entries with one number give no lane, and a map of the other dialect gives none at all,
// because the same number is another instrument there.
class LaneFinder {
public:
    LaneFinder(const Keymap& map, const Events& events) : map_(map), song_(dialectOf(namesOf(events))) {
        std::set<std::string> names;
        for (const auto& l : map.lanes) names.insert(l.name);
        mapDialect_ = dialectOf(names);
    }
    // "" when the map can be used.
    std::string unused() const {
        if (!song_ || !mapDialect_ || *song_ == *mapDialect_) return {};
        return std::string("the key map is for the ") + chart::dialectName(*mapDialect_) + " lanes, and this song is " + chart::dialectName(*song_) +
               ": no key was checked against it";
    }
    const LaneSpec* find(const std::string& track) const {
        if (!unused().empty()) return nullptr;
        if (const LaneSpec* l = named(track)) return l;
        for (const auto d : {chart::Dialect::Industrial, chart::Dialect::Funk})
            if (!song_ || *song_ == d)
                for (const auto& lane : chart::dialectInfo(d).lanes)
                    if (lane.trackName == track)
                        if (const LaneSpec* l = named(lane.code)) return l;
        const int number = laneNumber(track);
        const LaneSpec* found = nullptr;
        for (const auto& l : map_.lanes) {
            if (number < 0 || laneNumber(l.name) != number) continue;
            if (found) return nullptr;
            found = &l;
        }
        return found;
    }

private:
    static std::set<std::string> namesOf(const Events& events) {
        std::set<std::string> names;
        for (const auto& e : events) names.insert(latin1ToUtf8(e.trackName));
        return names;
    }
    const LaneSpec* named(const std::string& name) const {
        for (const auto& l : map_.lanes)
            if (l.name == name) return &l;
        return nullptr;
    }
    const Keymap& map_;
    std::optional<chart::Dialect> song_, mapDialect_;
};

ProvenCell cellOf(const NoteEvent& e, const std::string& name, std::optional<std::int64_t> gate) {
    return ProvenCell{name, e.pitch, e.velocity, e.cc7, e.cc11, gate};
}

Json countsOf(const std::map<std::string, int>& m) {
    JsonObject o;
    for (const auto& [k, v] : m) o[k] = static_cast<std::int64_t>(v);
    return Json(o);
}

}  // namespace

std::string latin1ToUtf8(const std::string& raw) {
    std::string out;
    out.reserve(raw.size());
    for (const char ch : raw) {
        const auto c = static_cast<unsigned char>(ch);
        if (c < 0x80) out += ch;
        else {
            out += static_cast<char>(0xC0 | (c >> 6));
            out += static_cast<char>(0x80 | (c & 0x3F));
        }
    }
    return out;
}

std::string canonicalAscii(const Json& value) {
    std::string out;
    appendCanonical(out, value);
    return out;
}

bool ProvenCell::operator<(const ProvenCell& o) const {
    return std::tie(track, key, velocity, cc7, cc11, gate) < std::tie(o.track, o.key, o.velocity, o.cc7, o.cc11, o.gate);
}
bool ProvenCell::operator==(const ProvenCell& o) const {
    return std::tie(track, key, velocity, cc7, cc11, gate) == std::tie(o.track, o.key, o.velocity, o.cc7, o.cc11, o.gate);
}

Result<Keymap> readKeymap(std::string_view text) {
    auto parsed = Json::parse(text);
    if (!parsed) return keymapError("keymap: not JSON: " + parsed.error().message);
    const Json& data = parsed.value();
    const std::string expected = std::string("keymap: expected schema ") + kKeymapSchema + " with lanes";
    if (!data.isObject() || !data["schema"].isString() || data["schema"].asString() != kKeymapSchema || !data["lanes"].isObject())
        return keymapError(expected);
    for (const auto& [k, v] : data.asObject())
        if (k != "schema" && k != "lanes" && k != "note" && k != "sources") return keymapError(expected);
    Scanner scan{text};
    std::vector<std::string> order;
    scan.keys("lanes", &order);
    for (const auto& [k, v] : data["lanes"].asObject())  // a key the scanner missed keeps sorted order after the others
        if (std::find(order.begin(), order.end(), k) == order.end()) order.push_back(k);
    Keymap km;
    for (const auto& lane : order) {
        if (!data["lanes"].contains(lane)) continue;
        const Json& spec = data["lanes"][lane];
        const std::string where = "keymap: lane " + lane;
        if (lane.empty() || !spec.isObject()) return keymapError(where + ": unknown fields");
        for (const auto& [k, v] : spec.asObject())
            if (k != "shift" && k != "ranges" && k != "keys" && k != "probed") return keymapError(where + ": unknown fields");
        const std::string bounds = where + ": shift -127..127, ranges [[low, high]], keys and probed 0..127";
        LaneSpec ls;
        ls.name = lane;
        if (spec.contains("shift")) {
            const Json& s = spec["shift"];
            if (!s.isInt() || s.asInt() < -127 || s.asInt() > 127) return keymapError(bounds);
            ls.shift = static_cast<int>(s.asInt());
        }
        if (spec.contains("keys")) {
            if (!spec["keys"].isArray()) return keymapError(bounds);
            for (const auto& k : spec["keys"].asArray()) {
                if (!isKey(k)) return keymapError(bounds);
                ls.keys.push_back(static_cast<int>(k.asInt()));
            }
        }
        if (spec.contains("ranges") && !spansOf(spec["ranges"], ls.ranges)) return keymapError(bounds);
        if (spec.contains("probed") && !spec["probed"].isNull()) {
            std::vector<Span> p;
            if (!spansOf(spec["probed"], p)) return keymapError(bounds);
            ls.probed = std::move(p);
        }
        km.lanes.push_back(std::move(ls));
    }
    km.sources = data.contains("sources") ? data["sources"] : Json::object();
    km.sha256 = sha256Hex(canonicalAscii(data));
    return km;
}

KeyState keyState(const LaneSpec& lane, int written) {
    const int t = written + lane.shift;
    if (t < 0 || t > 127) return KeyState::Silent;
    if (std::find(lane.keys.begin(), lane.keys.end(), t) != lane.keys.end()) return KeyState::Ok;
    for (const auto& r : lane.ranges)
        if (r.lo <= t && t <= r.hi) return KeyState::Ok;
    if (lane.probed) {
        bool inside = false;
        for (const auto& r : *lane.probed) inside = inside || (r.lo <= t && t <= r.hi);
        if (!inside) return KeyState::Unknown;
    }
    return KeyState::Silent;
}

const LaneSpec* keymapLaneFor(const Keymap& keymap, const std::string& code, const std::string& trackName) {
    for (const auto& name : {code, trackName})
        for (const auto& l : keymap.lanes)
            if (l.name == name) return &l;
    // the digits before the first space of a name, as a number; -1 when the name does not begin so
    const auto numberOf = [](const std::string& name) {
        int n = 0;
        std::size_t i = 0;
        for (; i < name.size() && i < 4 && name[i] >= '0' && name[i] <= '9'; ++i) n = n * 10 + (name[i] - '0');
        return i > 0 && i < name.size() && name[i] == ' ' ? n : -1;
    };
    const int wanted = numberOf(trackName);
    if (wanted < 0) return nullptr;
    const LaneSpec* found = nullptr;
    for (const auto& l : keymap.lanes) {
        if (numberOf(l.name) != wanted) continue;
        if (found) return nullptr;
        found = &l;
    }
    return found;
}

const char* keyStateName(KeyState s) {
    return s == KeyState::Ok ? "ok" : s == KeyState::Silent ? "silent" : "unknown";
}

Result<std::vector<ProvenCell>> readProven(const Json& value) {
    const Json& list = value.isObject() ? value["cells"] : value;
    if (!list.isArray()) return Error{"sound.proven", "proven cells: expected an array of {track, key, velocity, cc7, cc11, gate_ticks}"};
    std::vector<ProvenCell> out;
    for (const auto& c : list.asArray()) {
        auto optInt = [](const Json& v, std::optional<int>& o) {
            if (v.isNull()) return true;
            if (!v.isInt()) return false;
            o = static_cast<int>(v.asInt());
            return true;
        };
        ProvenCell p;
        if (!c.isObject() || !c["track"].isString() || !c["key"].isInt() || !c["velocity"].isInt() || !optInt(c["cc7"], p.cc7) ||
            !optInt(c["cc11"], p.cc11) || (!c["gate_ticks"].isNull() && !c["gate_ticks"].isInt()))
            return Error{"sound.proven", "proven cells: each needs track (text), key, velocity and integer-or-null cc7, cc11, gate_ticks"};
        p.track = c["track"].asString();
        p.key = static_cast<int>(c["key"].asInt());
        p.velocity = static_cast<int>(c["velocity"].asInt());
        if (c["gate_ticks"].isInt()) p.gate = c["gate_ticks"].asInt();
        out.push_back(std::move(p));
    }
    return out;
}

Json silentNew(const Keymap& keymap, const Events& finalEvents, const Events& parentEvents, const Events* originalEvents,
               const std::vector<Events>& chain, bool reportOnly, const std::vector<ProvenCell>& provenList, Tick tolerance,
               const midi::Matcher* matcher) {
    const std::set<ProvenCell> proven(provenList.begin(), provenList.end());
    auto link = [&](const Events& ref, const Events& cand) {
        std::map<std::size_t, std::size_t> m;
        const auto pairing = matcher ? midi::matchEvents(ref, cand, *matcher).pairing : midi::pairEvents(ref, cand, tolerance);
        for (const auto& p : pairing.pairs) m[p.b] = p.a;
        return m;
    };
    auto nameOf = [](const NoteEvent& e) { return latin1ToUtf8(e.trackName); };
    std::vector<std::pair<std::string, const Events*>> refs{{"parent", &parentEvents}};
    std::map<std::string, std::map<std::size_t, std::size_t>> links;
    links["parent"] = link(parentEvents, finalEvents);
    if (originalEvents) {
        refs.emplace_back("original", originalEvents);
        if (!chain.empty()) {
            std::vector<const Events*> steps;
            for (const auto& c : chain) steps.push_back(&c);
            steps.push_back(&parentEvents);
            steps.push_back(&finalEvents);
            std::map<std::size_t, std::size_t> m;
            for (std::size_t i = 0; i < steps[0]->size(); ++i) m[i] = i;
            for (std::size_t k = 0; k + 1 < steps.size(); ++k) {
                std::map<std::size_t, std::size_t> next;
                for (const auto& [c, r] : link(*steps[k], *steps[k + 1]))
                    if (auto it = m.find(r); it != m.end()) next[c] = it->second;
                m = std::move(next);
            }
            links["original"] = std::move(m);
        } else {
            links["original"] = link(*originalEvents, finalEvents);
        }
    }
    // The candidate's notes per track name, tracks in order of first appearance.
    std::vector<std::pair<std::string, std::vector<std::size_t>>> tracks;
    std::vector<std::string> rawName;
    for (std::size_t j = 0; j < finalEvents.size(); ++j) {
        const std::string name = nameOf(finalEvents[j]);
        auto it = std::find_if(tracks.begin(), tracks.end(), [&](const auto& t) { return t.first == name; });
        if (it == tracks.end()) {
            tracks.push_back({name, {}});
            rawName.push_back(finalEvents[j].trackName);
            it = std::prev(tracks.end());
        }
        it->second.push_back(j);
    }
    std::map<std::string, int> perLane, unknownLanes, reviewLanes, byRef;
    for (const auto& r : refs) byRef[r.first] = 0;
    JsonArray first;
    std::map<std::string, Json> cells;  // Python's str(tuple) -> cell
    int resolvedByGroup = 0;
    const LaneFinder finder(keymap, finalEvents);
    for (std::size_t t = 0; t < tracks.size(); ++t) {
        const auto& [name, idx] = tracks[t];
        const LaneSpec* spec = finder.find(name);
        const std::string lane = spec ? spec->name : name;
        std::set<int> played;
        if (!spec) {
            const Events& base = originalEvents ? *originalEvents : parentEvents;
            for (const auto& e : base)
                if (nameOf(e) == name) played.insert(e.pitch);
        }
        auto state = [&](int k) { return spec ? keyState(*spec, k) : (played.count(k) ? KeyState::Ok : KeyState::Unknown); };
        std::set<std::size_t> hit, unk, review, groupBound;
        for (const std::size_t j : idx) {
            const NoteEvent& n = finalEvents[j];
            const KeyState mine = state(n.pitch);
            if (mine == KeyState::Ok || proven.count(cellOf(n, name, std::nullopt))) continue;
            for (const auto& [ref, data] : refs) {
                const auto& lk = links[ref];
                std::optional<std::size_t> i;
                KeyState was;
                if (auto it = lk.find(j); it == lk.end()) {
                    // Group bound: the reference has as many notes at this onset as the candidate and none is silent (or,
                    // for an unknown note, all sound); a group moved as a whole is found at the one reference onset
                    // within tolerance ticks.
                    std::vector<const NoteEvent*> laneRef, group;
                    for (const auto& e : *data)
                        if (nameOf(e) == name) laneRef.push_back(&e);
                    for (const auto* e : laneRef)
                        if (e->onset == n.onset) group.push_back(e);
                    if (group.empty()) {
                        std::set<Tick> near;
                        for (const auto* e : laneRef)
                            if ((e->onset > n.onset ? e->onset - n.onset : n.onset - e->onset) <= tolerance) near.insert(e->onset);
                        if (near.size() == 1)
                            for (const auto* e : laneRef)
                                if (e->onset == *near.begin()) group.push_back(e);
                    }
                    std::size_t size = 0;
                    for (const std::size_t k : idx) size += finalEvents[k].onset == n.onset ? 1 : 0;
                    std::set<KeyState> states;
                    for (const auto* e : group) states.insert(state(e->pitch));
                    const bool allOk = states.size() == 1 && *states.begin() == KeyState::Ok;
                    if (group.size() != size || group.empty() || states.count(KeyState::Silent) ||
                        (mine == KeyState::Unknown && !allOk)) {
                        review.insert(j);
                        continue;
                    }
                    groupBound.insert(j);
                    was = KeyState::Ok;
                } else {
                    i = it->second;
                    was = state((*data)[*i].pitch);
                }
                if (mine == KeyState::Silent && was != KeyState::Silent) {
                    if (!hit.count(j)) ++byRef[ref];
                    hit.insert(j);
                    if (first.size() < 10) {
                        JsonObject f;
                        f["lane"] = lane;
                        f["track"] = name;
                        f["reference"] = ref;
                        f["tick"] = static_cast<std::int64_t>(n.onset);
                        f["key"] = static_cast<std::int64_t>(n.pitch);
                        f["id"] = n.id;
                        f["trigger"] = static_cast<std::int64_t>(n.pitch + (spec ? spec->shift : 0));
                        f["was"] = i ? Json(static_cast<std::int64_t>((*data)[*i].pitch)) : Json();
                        first.push_back(Json(f));
                    }
                } else if (mine == KeyState::Unknown && was == KeyState::Ok) {
                    unk.insert(j);
                }
            }
        }
        for (const auto j : hit) review.erase(j);
        for (const auto j : unk) review.erase(j);
        for (const auto j : groupBound) resolvedByGroup += (hit.count(j) || unk.count(j)) ? 1 : 0;
        std::set<std::size_t> counted = hit;
        counted.insert(unk.begin(), unk.end());
        counted.insert(review.begin(), review.end());
        for (const auto j : counted) {
            const NoteEvent& e = finalEvents[j];
            const std::optional<int> shift = spec ? std::optional<int>(spec->shift) : std::nullopt;
            const std::string key = "(" + pyRepr(rawName[t]) + ", " + std::to_string(e.pitch) + ", " + std::to_string(e.velocity) + ", " +
                                    pyOpt(e.cc7) + ", " + pyOpt(e.cc11) + ", " + pyOpt(shift) + ")";
            JsonObject c;
            c["track"] = name;
            c["key"] = static_cast<std::int64_t>(e.pitch);
            c["velocity"] = static_cast<std::int64_t>(e.velocity);
            c["cc7"] = opt(e.cc7);
            c["cc11"] = opt(e.cc11);
            c["shift"] = opt(shift);
            cells.emplace(key, Json(c));
        }
        if (!hit.empty()) perLane[name] = static_cast<int>(hit.size());
        if (!unk.empty()) unknownLanes[name] = static_cast<int>(unk.size());
        if (!review.empty()) reviewLanes[name] = static_cast<int>(review.size());
    }
    int total = 0, unknown = 0, unresolved = 0;
    for (const auto& [k, v] : perLane) total += v;
    for (const auto& [k, v] : unknownLanes) unknown += v;
    for (const auto& [k, v] : reviewLanes) unresolved += v;
    JsonArray codes;
    if (total) codes.push_back("silent_new");
    if (unknown) codes.push_back("needs_probe");
    if (unresolved) codes.push_back("needs_review");
    JsonObject split;
    std::set<std::string> splitLanes;
    for (const auto* m : {&perLane, &reviewLanes, &unknownLanes})
        for (const auto& [k, v] : *m) splitLanes.insert(k);
    for (const auto& k : splitLanes) {
        auto get = [&](const std::map<std::string, int>& m) {
            auto it = m.find(k);
            return static_cast<std::int64_t>(it == m.end() ? 0 : it->second);
        };
        JsonObject row;
        row["silent"] = get(perLane);
        row["unresolved"] = get(reviewLanes);
        row["unknown"] = get(unknownLanes);
        split[k] = Json(row);
    }
    JsonArray cellList;
    for (auto& [k, c] : cells) cellList.push_back(c);
    JsonObject out;
    out["schema"] = kKeymapSchema;
    out["keymap_sha256"] = keymap.sha256;
    out["keymap_sources"] = keymap.sources;
    out["rule"] = kSilentRule;
    out["silent_new"] = static_cast<std::int64_t>(total);
    out["blocking_total"] = static_cast<std::int64_t>(total + unresolved);
    out["resolved_by_group_bound"] = static_cast<std::int64_t>(resolvedByGroup);
    out["split"] = Json(split);
    out["lanes"] = countsOf(perLane);
    out["by_reference"] = countsOf(byRef);
    out["unknown_new"] = static_cast<std::int64_t>(unknown);
    out["unknown_lanes"] = countsOf(unknownLanes);
    out["unresolved_new"] = static_cast<std::int64_t>(unresolved);
    out["unresolved_lanes"] = countsOf(reviewLanes);
    out["pairing"] = "event ids (midigenesis events pair, tolerance " + std::to_string(tolerance) + ")" +
                     (chain.empty() ? "" : ", O carried along the parent chain");
    out["first"] = Json(first);
    out["cells"] = Json(cellList);
    {   // MG-3678 amendment 001: receipts carry no controller state, so a cell with cc7 or cc11 set is never cleared.
        JsonArray stuck;
        for (const auto& c : cellList)
            if (!c["cc7"].isNull() || !c["cc11"].isNull()) stuck.push_back(c);
        JsonObject u;
        u["reason"] = "controller state";
        u["count"] = static_cast<std::int64_t>(stuck.size());
        u["cells"] = Json(stuck);
        out["unclearable"] = Json(u);
    }
    // Key receipts only (cells without a gate); gate cells belong to decision 141.
    out["receipts_cleared"] = static_cast<std::int64_t>(std::count_if(proven.begin(), proven.end(), [](const ProvenCell& c) { return !c.gate; }));
    out["blocking"] = !reportOnly;
    out["codes"] = Json(codes);
    out["refused"] = !reportOnly && !codes.empty();
    return Json(out);
}

Json lengthCheck(const Events& finalEvents, const Events& originalEvents, bool reportOnly, const std::vector<ProvenCell>& provenList,
                 const Keymap* keymap) {
    const std::set<ProvenCell> proven(provenList.begin(), provenList.end());
    std::map<std::string, Tick> oMin;
    for (const auto& e : originalEvents) {
        const std::string name = latin1ToUtf8(e.trackName);
        const Tick g = e.end - e.onset;
        auto it = oMin.find(name);
        if (it == oMin.end()) oMin[name] = g;
        else it->second = std::min(it->second, g);
    }
    struct Row {
        Tick oMin = 0, candMin = 0;
        int below = 0, exempt = 0, cleared = 0;
    };
    std::map<std::string, Row> lanes;
    std::optional<LaneFinder> finder;
    if (keymap) finder.emplace(*keymap, finalEvents);
    std::map<std::string, Json> cells;
    for (const auto& e : finalEvents) {
        const std::string name = latin1ToUtf8(e.trackName);
        const Tick gate = e.end - e.onset;
        auto om = oMin.find(name);
        if (om == oMin.end()) continue;
        auto [it, fresh] = lanes.try_emplace(name, Row{om->second, gate, 0, 0, 0});
        Row& row = it->second;
        row.candMin = std::min(row.candMin, gate);
        if (gate == om->second - 1) {
            ++row.exempt;
        } else if (gate < om->second - 1) {
            if (proven.count(cellOf(e, name, gate))) {
                ++row.cleared;
            } else {
                ++row.below;
                const LaneSpec* spec = finder ? finder->find(name) : nullptr;
                const std::string key = "(" + pyRepr(e.trackName) + ", " + std::to_string(e.pitch) + ", " + std::to_string(e.velocity) + ", " +
                                        pyOpt(e.cc7) + ", " + pyOpt(e.cc11) + ", " + std::to_string(gate) + ")";
                JsonObject c;
                c["track"] = name;
                c["key"] = static_cast<std::int64_t>(e.pitch);
                c["velocity"] = static_cast<std::int64_t>(e.velocity);
                c["gate_ticks"] = static_cast<std::int64_t>(gate);
                c["cc7"] = opt(e.cc7);
                c["cc11"] = opt(e.cc11);
                c["shift"] = spec ? Json(static_cast<std::int64_t>(spec->shift)) : Json();
                cells[key] = Json(c);
            }
        }
    }
    JsonObject laneOut;
    std::int64_t below = 0, exempt = 0;
    for (const auto& [name, r] : lanes) {
        if (!r.below && !r.exempt && !r.cleared) continue;
        JsonObject o;
        o["o_min"] = static_cast<std::int64_t>(r.oMin);
        o["cand_min"] = static_cast<std::int64_t>(r.candMin);
        o["below"] = static_cast<std::int64_t>(r.below);
        o["exempt_one_tick"] = static_cast<std::int64_t>(r.exempt);
        o["cleared"] = static_cast<std::int64_t>(r.cleared);
        laneOut[name] = Json(o);
        below += r.below;
        exempt += r.exempt;
    }
    JsonArray cellList;
    for (auto& [k, c] : cells) cellList.push_back(c);
    JsonArray codes;
    if (below) codes.push_back("needs_length_probe");
    JsonObject out;
    out["rule"] = kLengthRule;
    out["below"] = below;
    out["exempt_one_tick"] = exempt;
    out["lanes"] = Json(laneOut);
    out["cells"] = Json(cellList);
    out["blocking"] = !reportOnly;
    out["codes"] = Json(codes);
    out["refused"] = !reportOnly && below > 0;
    return Json(out);
}

Json absoluteSound(const Keymap& keymap, const Events& events) {
    std::map<std::string, std::pair<int, int>> lanes;  // track -> (silent, unknown)
    std::int64_t silent = 0, unknown = 0;
    JsonArray first;
    const LaneFinder finder(keymap, events);
    std::map<std::string, const LaneSpec*> found;
    for (const auto& e : events) {
        const std::string name = latin1ToUtf8(e.trackName);
        const auto known = found.find(name);
        const LaneSpec* spec = known != found.end() ? known->second : (found[name] = finder.find(name));
        const KeyState s = spec ? keyState(*spec, e.pitch) : KeyState::Unknown;
        if (s == KeyState::Ok) continue;
        auto& row = lanes[name];
        (s == KeyState::Silent ? row.first : row.second)++;
        (s == KeyState::Silent ? silent : unknown)++;
        if (first.size() < 10) {
            JsonObject f;
            f["track"] = name;
            f["lane"] = spec ? Json(spec->name) : Json();
            f["tick"] = static_cast<std::int64_t>(e.onset);
            f["key"] = static_cast<std::int64_t>(e.pitch);
            f["trigger"] = spec ? Json(static_cast<std::int64_t>(e.pitch + spec->shift)) : Json();
            f["state"] = keyStateName(s);
            first.push_back(Json(f));
        }
    }
    JsonObject laneOut;
    for (const auto& [k, v] : lanes) {
        JsonObject o;
        o["silent"] = static_cast<std::int64_t>(v.first);
        o["unknown"] = static_cast<std::int64_t>(v.second);
        laneOut[k] = Json(o);
    }
    JsonObject out;
    out["silent"] = silent;
    out["unknown"] = unknown;
    out["lanes"] = Json(laneOut);
    out["first"] = Json(first);
    return Json(out);
}

std::string keymapUnused(const Keymap& keymap, const Events& events) { return LaneFinder(keymap, events).unused(); }

std::string soundStatus(const Json& check) {
    const Json& silent = check["silent"];
    const Json& absolute = check["absolute"];
    const Json& lengths = check["lengths"];
    if ((silent.isObject() && silent["silent_new"].asInt() > 0) || (absolute.isObject() && absolute["silent"].asInt() > 0)) return "fail";
    if (check["keymap_sha256"].isNull() || check["keymap_unused"].isString()) return "pending";
    if (silent.isObject() && (silent["unknown_new"].asInt() > 0 || silent["unresolved_new"].asInt() > 0)) return "pending";
    if (absolute.isObject() && absolute["unknown"].asInt() > 0) return "pending";
    if (lengths.isObject() && lengths["below"].asInt() > 0) return "pending";
    return "pass";
}

}  // namespace mg::analysis::sound
