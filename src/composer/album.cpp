// Album layer (MG-629). See include/midigenesis/composer/album.h and specs/629-mg-629-album-layer/.
#include "midigenesis/composer/album.h"
#include "midigenesis/composer/album_slots.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <limits>
#include <numeric>
#include <set>
#include <tuple>

#include "midigenesis/core/project.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/ids.h"

namespace mg::album {

namespace {

constexpr double kEps = 1e-9;

Error err(const char* code, std::string message) { return Error{code, std::move(message)}; }

std::string fmt(double v, int prec = 3) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.*f", prec, v);
    return buf;
}

bool hasControl(std::string_view s, bool allowNewline) {
    for (unsigned char ch : s) {
        if (ch == 0x7f) return true;
        if (ch < 0x20 && !(allowNewline && ch == '\n')) return true;
    }
    return false;
}

Status checkText(std::string_view what, std::string_view s, std::size_t minBytes, std::size_t maxBytes, bool allowNewline) {
    if (s.size() < minBytes || s.size() > maxBytes)
        return err("ws.album.text", std::string(what) + " must be " + std::to_string(minBytes) + ".." + std::to_string(maxBytes) + " bytes");
    if (!mgl::isValidUtf8(s)) return err("ws.album.text", std::string(what) + " is not valid UTF-8");
    if (hasControl(s, allowNewline)) return err("ws.album.text", std::string(what) + " contains control characters");
    return okStatus();
}

bool isLowerAlnum(char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'); }

bool validTrackId(std::string_view s) {
    if (s.empty() || s.size() > 32 || !isLowerAlnum(s[0])) return false;
    return std::all_of(s.begin(), s.end(), [](char c) { return isLowerAlnum(c) || c == '-'; });
}

bool validMotifName(std::string_view s) {
    if (s.empty() || s.size() > 32 || !(s[0] >= 'A' && s[0] <= 'Z')) return false;
    return std::all_of(s.begin(), s.end(), [](char c) { return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'; });
}

bool validPart(std::string_view s) {
    if (s.empty() || s.size() > 32) return false;
    return std::all_of(s.begin(), s.end(), [](char c) { return isLowerAlnum(c) || c == '_' || c == '-'; });
}

Status checkMotifBody(const Motif& m) {
    if (m.mgl.empty() || m.mgl.size() > kMaxMotifBytes)
        return err("ws.album.bible", "motif " + m.name + ": the MGL body must be 1.." + std::to_string(kMaxMotifBytes) + " bytes");
    for (unsigned char ch : m.mgl)
        if (ch < 0x20 || ch > 0x7e || ch == '{' || ch == '}')
            return err("ws.album.bible", "motif " + m.name + ": the MGL body must be printable ASCII without braces");
    const std::string doc = "MGL 1\nCOMPOSITION \"motif\"\nTHEME " + m.name + " { " + m.mgl + " }\n";
    auto parsed = mgl::parseText(doc);
    if (!parsed.ok() || parsed.document->themes.size() != 1 || !parsed.document->tracks.empty() || !parsed.document->sections.empty() ||
        !parsed.document->harmonies.empty() || !parsed.document->phrases.empty())
        return err("ws.album.bible", "motif " + m.name + " is not a valid MGL THEME body (MOTIF ...; RHYTHM ...)");
    const auto& theme = parsed.document->themes[0];
    if (theme.motif.empty()) return err("ws.album.bible", "motif " + m.name + " has no notes");
    for (const auto& p : theme.motif)
        if (!(p == "r" || p == "R" || mgl::isPitchName(p))) return err("ws.album.bible", "motif " + m.name + ": '" + p + "' is not a pitch");
    return okStatus();
}

const std::array<std::pair<const char*, int>, 9> kModes = {{{"major", 0},
                                                            {"ionian", 0},
                                                            {"minor", 3},
                                                            {"aeolian", 3},
                                                            {"dorian", 10},
                                                            {"phrygian", 8},
                                                            {"lydian", 7},
                                                            {"mixolydian", 5},
                                                            {"locrian", 1}}};

bool sameKey(const AlbumKey& a, const AlbumKey& b) { return a.tonic == b.tonic && a.mode == b.mode; }

// ---------------- JSON reading helpers ----------------

Status onlyKeys(const Json& j, std::string_view where, std::initializer_list<std::string_view> allowed) {
    if (!j.isObject()) return err("ws.album.field", std::string(where) + " must be an object");
    for (const auto& [k, v] : j.asObject()) {
        (void)v;
        if (std::find(allowed.begin(), allowed.end(), k) == allowed.end())
            return err("ws.album.field", std::string(where) + ": unknown field '" + k + "'");
    }
    return okStatus();
}

Result<std::string> str(const Json& j, std::string_view key, std::string_view where, bool required, std::string def = {}) {
    if (!j.contains(key)) {
        if (required) return err("ws.album.field", std::string(where) + ": missing '" + std::string(key) + "'");
        return def;
    }
    if (!j[key].isString()) return err("ws.album.field", std::string(where) + ": '" + std::string(key) + "' must be a string");
    return j[key].asString();
}

Result<std::int64_t> integer(const Json& j, std::string_view key, std::string_view where) {
    if (!j.contains(key)) return err("ws.album.field", std::string(where) + ": missing '" + std::string(key) + "'");
    if (!j[key].isInt()) return err("ws.album.field", std::string(where) + ": '" + std::string(key) + "' must be an integer");
    return j[key].asInt();
}

Result<double> number(const Json& j, std::string_view key, std::string_view where, bool required, double def = 0.0) {
    if (!j.contains(key)) {
        if (required) return err("ws.album.field", std::string(where) + ": missing '" + std::string(key) + "'");
        return def;
    }
    if (!j[key].isNumber()) return err("ws.album.field", std::string(where) + ": '" + std::string(key) + "' must be a number");
    const double v = j[key].asDouble();
    if (!std::isfinite(v)) return err("ws.album.field", std::string(where) + ": '" + std::string(key) + "' must be finite");
    return v;
}

Result<const JsonArray*> array(const Json& j, std::string_view key, std::string_view where) {
    if (!j.contains(key)) return err("ws.album.field", std::string(where) + ": missing '" + std::string(key) + "'");
    if (!j[key].isArray()) return err("ws.album.field", std::string(where) + ": '" + std::string(key) + "' must be an array");
    return &j[key].asArray();
}

#define MG_TRY(var, expr)                \
    auto var##_r = (expr);               \
    if (!var##_r.ok()) return var##_r.error(); \
    auto var = var##_r.value()

// ---------------- arc rules ----------------

struct Item {
    double energy = 0.5;
    int tempo = 120;
    std::optional<AlbumKey> key;
    std::string keyText;
    std::string form;
};

enum RuleIndex { kOpener, kAlternates, kTempoPeak, kCloserCalmer, kCloserNotWeakest, kNeighbours, kOrderRules };

// Failure counts of the order-dependent rules (0 = pass or not applicable).
std::array<std::size_t, kOrderRules> orderFailures(const std::vector<const Item*>& s, double margin) {
    std::array<std::size_t, kOrderRules> f{};
    const std::size_t n = s.size();
    if (n >= 2) {
        double best = -1.0;
        for (std::size_t i = 1; i < n; ++i) best = std::max(best, s[i]->energy);
        if (s[0]->energy < best - margin - kEps) f[kOpener] = 1;
        if (!(s[n - 1]->energy < s[0]->energy - kEps)) f[kCloserCalmer] = 1;
        for (std::size_t i = 0; i + 1 < n; ++i)
            if (s[i]->keyText == s[i + 1]->keyText && s[i]->tempo == s[i + 1]->tempo && s[i]->form == s[i + 1]->form) ++f[kNeighbours];
    }
    if (n >= 3) {
        for (std::size_t i = 1; i + 1 < n; ++i) {
            const double d1 = s[i]->energy - s[i - 1]->energy, d2 = s[i + 1]->energy - s[i]->energy;
            if (!((d1 > kEps && d2 < -kEps) || (d1 < -kEps && d2 > kEps))) ++f[kAlternates];
        }
        int interior = 0;
        double weakest = 2.0;
        for (std::size_t i = 1; i + 1 < n; ++i) {
            interior = std::max(interior, s[i]->tempo);
            weakest = std::min(weakest, s[i]->energy);
        }
        if (!(interior > s[0]->tempo && interior > s[n - 1]->tempo)) f[kTempoPeak] = 1;
        if (s[n - 1]->energy < weakest - margin - kEps) f[kCloserNotWeakest] = 1;
    }
    return f;
}

// MG-695 profile scores over items in order (lower is better).
std::size_t riseScore(const std::vector<const Item*>& s, double margin) {
    std::size_t f = 0;
    for (std::size_t i = 0; i + 1 < s.size(); ++i)
        if (s[i + 1]->energy < s[i]->energy - margin - kEps) ++f;
    return f;
}

std::size_t archScore(const std::vector<const Item*>& s, double margin) {
    const std::size_t n = s.size();
    if (n == 0) return 0;
    std::size_t p = 0;
    for (std::size_t i = 1; i < n; ++i)
        if (s[i]->energy > s[p]->energy + kEps) p = i;  // first maximum
    std::size_t f = 0;
    for (std::size_t i = 0; i + 1 < n; ++i) {
        if (i + 1 <= p && s[i + 1]->energy < s[i]->energy - margin - kEps) ++f;  // a fall before the peak
        if (i >= p && s[i + 1]->energy > s[i]->energy + margin + kEps) ++f;      // a rise after the peak
    }
    if (n >= 3 && (p == 0 || p == n - 1)) ++f;
    return f;
}

std::optional<std::size_t> profileScore(std::string_view name, const std::vector<const Item*>& s, double margin) {
    if (name == kArcTemplateClassic) {
        std::size_t total = 0;
        for (auto x : orderFailures(s, margin)) total += x;
        return total;
    }
    if (name == kOrderProfileRise) return riseScore(s, margin);
    if (name == kOrderProfileArch) return archScore(s, margin);
    return std::nullopt;
}

int keyFlowOf(const std::vector<const Item*>& s) {
    int total = 0;
    for (std::size_t i = 0; i + 1 < s.size(); ++i)
        if (s[i]->key && s[i + 1]->key) total += keyFlowDistance(*s[i]->key, *s[i + 1]->key);
    return total;
}

std::vector<Item> itemsOf(const std::vector<TrackReadings>& readings) {
    std::vector<Item> items;
    for (const auto& r : readings) {
        Item it;
        it.energy = r.energy;
        it.tempo = r.tempo;
        it.keyText = r.key;
        auto k = parseAlbumKey(r.key);
        if (k.ok()) it.key = k.value();
        it.form = r.form;
        items.push_back(std::move(it));
    }
    return items;
}

struct Cost {
    std::size_t violations = 0;
    int keyFlow = 0;
    bool operator<(const Cost& o) const { return std::tie(violations, keyFlow) < std::tie(o.violations, o.keyFlow); }
    bool operator==(const Cost&) const = default;
};

Cost costOf(const std::vector<Item>& items, const std::vector<std::size_t>& order, double margin, std::string_view profile) {
    std::vector<const Item*> s;
    s.reserve(order.size());
    for (auto i : order) s.push_back(&items[i]);
    Cost c;
    c.violations = profileScore(profile, s, margin).value_or(0);  // classic-v1: the sum of the order-rule failures
    c.keyFlow = keyFlowOf(s);
    return c;
}

std::string slugOf(std::string_view title) {
    std::string out;
    bool dash = false;
    for (unsigned char ch : title) {
        const bool alnum = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9');
        if (alnum) {
            if (dash && !out.empty()) out += '-';
            dash = false;
            out += static_cast<char>(ch >= 'A' && ch <= 'Z' ? ch - 'A' + 'a' : ch);
            if (out.size() >= 40) break;
        } else {
            dash = true;
        }
    }
    return out;
}

}  // namespace

// ---------------- schema ----------------

bool isArcSlot(std::string_view slot) {
    return slot == "opener" || slot == "up" || slot == "down" || slot == "closer" || slot == "unassigned";
}

// MG-3338. A mark may name a track that the album no longer has: the guard then calls it stale.
static Status checkRepriseMarks(const std::vector<analysis::RepriseMark>& marks) {
    if (marks.size() > kMaxRepriseMarks) return err("ws.album.reprise.count", "an album has at most 16 reprise marks");
    for (std::size_t i = 0; i < marks.size(); ++i) {
        const auto& m = marks[i];
        const std::string where = "reprise mark " + std::to_string(i + 1) + ": ";
        if (!validTrackId(m.from) || !validTrackId(m.to)) return err("ws.album.reprise.field", where + "both passages need the id of an album track");
        if (m.from == m.to) return err("ws.album.reprise.field", where + "the two passages must be in two different album tracks");
        for (const auto* part : {&m.fromPart, &m.toPart})
            if (auto s = checkText("part", *part, 1, 64, false); !s.ok()) return err("ws.album.reprise.field", where + s.error().message);
        for (const auto& [first, last] : {std::pair{m.fromBar, m.fromBarLast}, std::pair{m.toBar, m.toBarLast}})
            if (first < 1 || last > kMaxRepriseBar || first > last)
                return err("ws.album.reprise.field", where + "bars must be 1..2048, the first not after the last");
        if (auto s = checkText("note", m.note, 0, kMaxRepriseNoteBytes, false); !s.ok()) return err("ws.album.reprise.field", where + s.error().message);
        for (std::size_t k = 0; k < i; ++k) {
            auto samePassages = marks[k];
            samePassages.note = m.note;
            auto turned = samePassages;
            std::swap(turned.from, turned.to);
            std::swap(turned.fromPart, turned.toPart);
            std::swap(turned.fromBar, turned.toBar);
            std::swap(turned.fromBarLast, turned.toBarLast);
            if (samePassages == m || turned == m)
                return err("ws.album.reprise.duplicate", where + "mark " + std::to_string(k + 1) + " has the same two passages");
        }
    }
    return okStatus();
}

Status validateAlbum(const Album& a) {
    if (auto s = checkText("album title", a.title, 1, kMaxTitleBytes, false); !s.ok()) return s;
    if (auto s = checkText("album concept", a.albumConcept, 0, kMaxConceptBytes, true); !s.ok()) return s;
    if (!isOrderProfile(a.arcTemplate))
        return err("ws.album.field", "arc_template must be an order profile (classic-v1, rise-v1, arch-v1): '" + a.arcTemplate + "'");
    if (a.orderProfile && !isOrderProfile(*a.orderProfile))
        return err("ws.album.order_profile", "order_profile must be one of classic-v1, rise-v1, arch-v1: '" + *a.orderProfile + "'");
    if (a.relations)
        if (auto s = validateRelationPlan(*a.relations); !s.ok()) return s;  // MG-759 (pair count checked when measured)
    if (!std::isfinite(a.margin) || a.margin < 0.0 || a.margin > kMaxMargin) return err("ws.album.field", "margin must be 0..0.25");
    if (a.tracks.size() > kMaxTracks) return err("ws.album.size", "an album has at most 16 tracks");

    const Bible& b = a.bible;
    if (b.motifs.size() > kMaxMotifs) return err("ws.album.bible", "the bible has at most 8 motifs");
    std::set<std::string> names;
    for (const auto& m : b.motifs) {
        if (!validMotifName(m.name)) return err("ws.album.bible", "motif names are [A-Z][A-Z0-9_]{0,31}: '" + m.name + "'");
        if (!names.insert(m.name).second) return err("ws.album.bible", "duplicate motif name " + m.name);
        if (auto s = checkMotifBody(m); !s.ok()) return s;
    }
    if (b.harmonicSignature.size() > kMaxSignatureBytes) return err("ws.album.bible", "the harmonic signature is at most 64 bytes");
    if (!b.harmonicSignature.empty()) {
        std::size_t start = 0;
        while (true) {
            const auto dash = b.harmonicSignature.find('-', start);
            const std::string tok = b.harmonicSignature.substr(start, dash == std::string::npos ? std::string::npos : dash - start);
            if (!mgl::isRomanNumeral(tok))
                return err("ws.album.bible", "the harmonic signature must be roman numerals separated by '-' ('" + tok + "')");
            if (dash == std::string::npos) break;
            start = dash + 1;
        }
    }
    if (b.palette.size() > kMaxPalette) return err("ws.album.bible", "the palette has at most 32 parts");
    std::set<std::string> parts;
    for (const auto& p : b.palette) {
        if (!validPart(p.part)) return err("ws.album.bible", "palette parts are [a-z0-9_-]{1,32}: '" + p.part + "'");
        if (!parts.insert(p.part).second) return err("ws.album.bible", "duplicate palette part " + p.part);
        if (p.program < 0 || p.program > 127) return err("ws.album.bible", "palette program must be 0..127");
    }
    if (b.tempoBand.minBpm < kMinTempo || b.tempoBand.maxBpm > kMaxTempo || b.tempoBand.minBpm > b.tempoBand.maxBpm)
        return err("ws.album.bible", "the tempo band must be 20..300 BPM with min <= max");
    if (b.keys.empty() || b.keys.size() > kMaxKeys) return err("ws.album.bible", "the key set holds 1..6 keys");
    std::vector<AlbumKey> parsedKeys;
    for (const auto& k : b.keys) {
        auto pk = parseAlbumKey(k);
        if (!pk.ok()) return pk.error();
        for (const auto& other : parsedKeys)
            if (sameKey(other, pk.value())) return err("ws.album.bible", "duplicate key " + k + " in the key set");
        parsedKeys.push_back(pk.value());
    }

    std::set<std::string> ids;
    for (const auto& t : a.tracks) {
        if (!validTrackId(t.id)) return err("ws.album.track", "track ids are [a-z0-9][a-z0-9-]{0,31}: '" + t.id + "'");
        if (!ids.insert(t.id).second) return err("ws.album.track", "duplicate track id " + t.id);
        if (auto s = checkText("track title", t.title, 1, kMaxTitleBytes, false); !s.ok()) return s;
        if (auto k = parseAlbumKey(t.key); !k.ok()) return k.error();
        if (t.tempo < kMinTempo || t.tempo > kMaxTempo) return err("ws.album.track", "track " + t.id + ": tempo must be 20..300");
        if (!std::isfinite(t.energy) || t.energy < 0.0 || t.energy > 1.0) return err("ws.album.track", "track " + t.id + ": energy must be 0..1");
        if (!isArcSlot(t.slot)) return err("ws.album.track", "track " + t.id + ": slot must be opener, up, down, closer or unassigned");
        if (t.branch && !ws::BranchId::parse(*t.branch).ok())
            return err("ws.album.track", "track " + t.id + ": branch must be a branch id (brn_...)");
        if (auto s = checkSlotValues(t, b); !s.ok()) return s;  // MG-3826
        if (t.song) {  // MG-4154
            if (!t.branch) return err("ws.album.track", "track " + t.id + ": song values need the track's song branch");
            if (auto k = parseAlbumKey(t.song->key); !k.ok()) return k.error();
            if (t.song->tempo < kMinTempo || t.song->tempo > kMaxTempo) return err("ws.album.track", "track " + t.id + ": song tempo must be 20..300");
            if (!std::isfinite(t.song->energy) || t.song->energy < 0.0 || t.song->energy > 1.0)
                return err("ws.album.track", "track " + t.id + ": song energy must be 0..1");
            if (t.song->revision.empty()) return err("ws.album.track", "track " + t.id + ": song values need the song version they were read from");
        }
    }
    if (auto s = checkRepriseMarks(a.repriseMarks); !s.ok()) return s;
    if (a.laneLayout)
        if (auto s = exporter::checkLayout(*a.laneLayout); !s.ok()) return err("ws.album.lane_layout", s.error().message);
    if (canonicalAlbum(a).size() > kMaxAlbumBytes)
        return err("ws.album.size", std::string("the album's canonical form is larger than 12 KiB") + (a.laneLayout ? "; its lane layout is part of it" : ""));
    return okStatus();
}

Json repriseMarkToJson(const analysis::RepriseMark& m) {
    Json j = Json::object();
    const auto bars = [](int first, int last) {
        Json b = Json::array();
        b.push(Json(first));
        b.push(Json(last));
        return b;
    };
    j["from"] = m.from;
    j["from_part"] = m.fromPart;
    j["from_bars"] = bars(m.fromBar, m.fromBarLast);
    j["to"] = m.to;
    j["to_part"] = m.toPart;
    j["to_bars"] = bars(m.toBar, m.toBarLast);
    if (!m.note.empty()) j["note"] = m.note;
    return j;
}

Json albumToJson(const Album& a) {
    Json j = Json::object();
    j["schema"] = kAlbumSchema;
    j["title"] = a.title;
    j["concept"] = a.albumConcept;
    j["arc_template"] = a.arcTemplate;
    j["margin"] = a.margin;
    if (a.orderProfile) j["order_profile"] = *a.orderProfile;  // MG-695: only when chosen
    if (a.relations) j["relations"] = relationPlanToJson(*a.relations);  // MG-759: only when set
    if (a.laneLayout) j["lane_layout"] = exporter::layoutToJson(*a.laneLayout);  // MG-3542: only when set
    if (!a.repriseMarks.empty()) {  // MG-3338: only when there is one
        Json marks = Json::array();
        for (const auto& m : a.repriseMarks) marks.push(repriseMarkToJson(m));
        j["reprise_marks"] = marks;
    }
    Json b = Json::object();
    Json motifs = Json::array();
    for (const auto& m : a.bible.motifs) {
        Json x = Json::object();
        x["name"] = m.name;
        x["mgl"] = m.mgl;
        motifs.push(x);
    }
    b["motifs"] = motifs;
    b["harmonic_signature"] = a.bible.harmonicSignature;
    Json palette = Json::array();
    for (const auto& p : a.bible.palette) {
        Json x = Json::object();
        x["part"] = p.part;
        x["program"] = p.program;
        palette.push(x);
    }
    b["palette"] = palette;
    Json band = Json::object();
    band["min"] = a.bible.tempoBand.minBpm;
    band["max"] = a.bible.tempoBand.maxBpm;
    b["tempo_band"] = band;
    Json keys = Json::array();
    for (const auto& k : a.bible.keys) keys.push(Json(k));
    b["keys"] = keys;
    j["bible"] = b;
    Json tracks = Json::array();
    for (const auto& t : a.tracks) {
        Json x = Json::object();
        x["id"] = t.id;
        x["title"] = t.title;
        x["key"] = t.key;
        x["tempo"] = t.tempo;
        x["energy"] = t.energy;
        x["slot"] = t.slot;
        if (t.branch) x["branch"] = *t.branch;
        // MG-3826: only when stated.
        if (t.brightness) x["brightness"] = *t.brightness;
        if (t.metre) x["metre"] = *t.metre;
        if (t.formTemplate) x["form_template"] = *t.formTemplate;
        if (t.bars) x["bars"] = *t.bars;
        if (t.motif) x["motif"] = *t.motif;
        if (t.transform) x["transform"] = *t.transform;
        if (t.song) {  // MG-4154: only when known
            Json v = Json::object();
            v["key"] = t.song->key;
            v["tempo"] = t.song->tempo;
            v["energy"] = t.song->energy;
            v["revision"] = t.song->revision;
            x["song"] = v;
        }
        tracks.push(x);
    }
    j["tracks"] = tracks;
    return j;
}

std::string canonicalAlbum(const Album& a) { return albumToJson(a).dump(); }
std::string albumHash(const Album& a) { return sha256Hex(canonicalAlbum(a)); }

static Result<analysis::RepriseMark> repriseMarkFromJson(const Json& j) {
    const auto bad = [](const std::string& why) { return err("ws.album.reprise.field", why); };
    if (auto s = onlyKeys(j, "reprise mark", {"from", "from_part", "from_bars", "to", "to_part", "to_bars", "note"}); !s.ok())
        return bad(s.error().message);
    analysis::RepriseMark m;
    for (const auto& [key, text] : {std::pair<const char*, std::string*>{"from", &m.from}, {"from_part", &m.fromPart}, {"to", &m.to},
                                    {"to_part", &m.toPart}, {"note", &m.note}}) {
        auto v = str(j, key, "reprise mark", text != &m.note);
        if (!v.ok()) return bad(v.error().message);
        *text = v.value();
    }
    for (const auto& [key, first, last] : {std::tuple<const char*, int*, int*>{"from_bars", &m.fromBar, &m.fromBarLast}, {"to_bars", &m.toBar, &m.toBarLast}}) {
        const Json& b = j[key];
        if (!b.isArray() || b.size() != 2 || !b.asArray()[0].isInt() || !b.asArray()[1].isInt())
            return bad(std::string("reprise mark: '") + key + "' must be two whole numbers");
        const auto lo = b.asArray()[0].asInt(), hi = b.asArray()[1].asInt();
        if (lo < 1 || hi < lo || hi > kMaxRepriseBar) return bad("reprise mark: bars must be 1..2048, the first not after the last");
        *first = static_cast<int>(lo);
        *last = static_cast<int>(hi);
    }
    return m;
}

Result<Album> albumFromJson(const Json& j) {
    if (!j.isObject()) return err("ws.album.field", "an album is a JSON object");
    if (!j.contains("schema") || !j["schema"].isString() || j["schema"].asString() != kAlbumSchema)
        return err("ws.album.schema", "schema must be \"mg.album/1\"");
    if (auto s = onlyKeys(j, "album", {"schema", "title", "concept", "arc_template", "margin", "order_profile", "relations", "lane_layout", "reprise_marks", "bible", "tracks"});
        !s.ok())
        return s.error();
    Album a;
    MG_TRY(title, str(j, "title", "album", true));
    a.title = title;
    MG_TRY(concept_, str(j, "concept", "album", false));
    a.albumConcept = concept_;
    MG_TRY(tmpl, str(j, "arc_template", "album", false, kArcTemplateClassic));
    a.arcTemplate = tmpl;
    MG_TRY(margin, number(j, "margin", "album", false, kDefaultMargin));
    a.margin = margin;
    if (j.contains("order_profile")) {
        MG_TRY(profile, str(j, "order_profile", "album", true));
        a.orderProfile = profile;
    }
    if (j.contains("relations")) {  // MG-759
        auto rel = parseRelationPlan(j["relations"]);
        if (!rel.ok()) return rel.error();
        a.relations = std::move(rel).take();
    }
    if (j.contains("lane_layout")) {  // MG-3542
        auto layout = exporter::layoutFromJson(j["lane_layout"]);
        if (!layout.ok()) return err("ws.album.lane_layout", layout.error().message);
        a.laneLayout = std::move(layout).take();
    }
    if (j.contains("reprise_marks")) {  // MG-3338
        if (!j["reprise_marks"].isArray()) return err("ws.album.reprise.field", "reprise_marks must be a list");
        for (const auto& e : j["reprise_marks"].asArray()) {
            auto m = repriseMarkFromJson(e);
            if (!m.ok()) return m.error();
            a.repriseMarks.push_back(std::move(m).take());
        }
    }

    if (!j.contains("bible")) return err("ws.album.field", "album: missing 'bible'");
    const Json& b = j["bible"];
    if (auto s = onlyKeys(b, "bible", {"motifs", "harmonic_signature", "palette", "tempo_band", "keys"}); !s.ok()) return s.error();
    MG_TRY(motifs, array(b, "motifs", "bible"));
    for (const auto& m : *motifs) {
        if (auto s = onlyKeys(m, "motif", {"name", "mgl"}); !s.ok()) return s.error();
        MG_TRY(name, str(m, "name", "motif", true));
        MG_TRY(body, str(m, "mgl", "motif", true));
        a.bible.motifs.push_back({name, body});
    }
    MG_TRY(sig, str(b, "harmonic_signature", "bible", false));
    a.bible.harmonicSignature = sig;
    MG_TRY(palette, array(b, "palette", "bible"));
    for (const auto& p : *palette) {
        if (auto s = onlyKeys(p, "palette entry", {"part", "program"}); !s.ok()) return s.error();
        MG_TRY(part, str(p, "part", "palette entry", true));
        MG_TRY(program, integer(p, "program", "palette entry"));
        if (program < -1 || program > 1000) return err("ws.album.bible", "palette program must be 0..127");
        a.bible.palette.push_back({part, static_cast<int>(program)});
    }
    if (!b.contains("tempo_band")) return err("ws.album.field", "bible: missing 'tempo_band'");
    const Json& band = b["tempo_band"];
    if (auto s = onlyKeys(band, "tempo_band", {"min", "max"}); !s.ok()) return s.error();
    MG_TRY(lo, integer(band, "min", "tempo_band"));
    MG_TRY(hi, integer(band, "max", "tempo_band"));
    if (lo < 0 || hi < 0 || lo > 100000 || hi > 100000) return err("ws.album.bible", "the tempo band must be 20..300 BPM");
    a.bible.tempoBand = {static_cast<int>(lo), static_cast<int>(hi)};
    MG_TRY(keys, array(b, "keys", "bible"));
    for (const auto& k : *keys) {
        if (!k.isString()) return err("ws.album.field", "bible: keys must be strings");
        a.bible.keys.push_back(k.asString());
    }

    MG_TRY(tracks, array(j, "tracks", "album"));
    for (const auto& t : *tracks) {
        if (auto s = onlyKeys(t, "track", {"id", "title", "key", "tempo", "energy", "slot", "branch", "brightness", "metre", "form_template", "bars", "motif", "transform", "song"});
            !s.ok())
            return s.error();
        Track tr;
        MG_TRY(id, str(t, "id", "track", true));
        tr.id = id;
        MG_TRY(ttitle, str(t, "title", "track", true));
        tr.title = ttitle;
        MG_TRY(key, str(t, "key", "track", true));
        tr.key = key;
        MG_TRY(tempo, integer(t, "tempo", "track"));
        if (tempo < 0 || tempo > 100000) return err("ws.album.track", "track " + id + ": tempo must be 20..300");
        tr.tempo = static_cast<int>(tempo);
        MG_TRY(energy, number(t, "energy", "track", true));
        tr.energy = energy;
        MG_TRY(slot, str(t, "slot", "track", false, "unassigned"));
        tr.slot = slot;
        if (t.contains("branch")) {
            MG_TRY(branch, str(t, "branch", "track", true));
            tr.branch = branch;
        }
        // MG-3826: the optional slot fields; validateAlbum checks their values.
        for (const auto& [name, field] : {std::pair<const char*, std::optional<std::string>*>{"brightness", &tr.brightness}, {"metre", &tr.metre},
                                          {"form_template", &tr.formTemplate}, {"motif", &tr.motif}, {"transform", &tr.transform}}) {
            if (!t.contains(name)) continue;
            MG_TRY(text, str(t, name, "track", true));
            *field = text;
        }
        if (t.contains("bars")) {
            MG_TRY(bars, integer(t, "bars", "track"));
            if (bars < 1 || bars > 2048) return err("ws.album.slot_field", "track " + id + ": bars must be 1 to 2048");
            tr.bars = static_cast<int>(bars);
        }
        if (t.contains("song")) {  // MG-4154
            const Json& v = t["song"];
            if (auto s = onlyKeys(v, "track song", {"key", "tempo", "energy", "revision"}); !s.ok()) return s.error();
            SongValues sv;
            MG_TRY(skey, str(v, "key", "track song", true));
            sv.key = skey;
            MG_TRY(stempo, integer(v, "tempo", "track song"));
            if (stempo < 0 || stempo > 100000) return err("ws.album.track", "track " + id + ": song tempo must be 20..300");
            sv.tempo = static_cast<int>(stempo);
            MG_TRY(senergy, number(v, "energy", "track song", true));
            sv.energy = senergy;
            MG_TRY(srev, str(v, "revision", "track song", true));
            sv.revision = srev;
            tr.song = std::move(sv);
        }
        a.tracks.push_back(std::move(tr));
    }
    if (auto s = validateAlbum(a); !s.ok()) return s.error();
    return a;
}

// ---------------- keys ----------------

Result<AlbumKey> parseAlbumKey(std::string_view text) {
    const auto bad = [&] {
        return Result<AlbumKey>::fail("ws.album.key", "'" + std::string(text) + "' is not an album key such as \"D major\" or \"F# minor\"");
    };
    const auto space = text.find(' ');
    if (space == std::string_view::npos || space == 0 || space > 2) return bad();
    const std::string_view tonic = text.substr(0, space), mode = text.substr(space + 1);
    static const int kPc[7] = {9, 11, 0, 2, 4, 5, 7};  // A..G
    if (tonic[0] < 'A' || tonic[0] > 'G') return bad();
    int pc = kPc[tonic[0] - 'A'];
    if (tonic.size() == 2) {
        if (tonic[1] == '#') pc += 1;
        else if (tonic[1] == 'b') pc += 11;
        else return bad();
    }
    pc %= 12;
    for (const auto& [name, offset] : kModes) {
        if (mode == name) {
            AlbumKey k;
            k.tonic = pc;
            k.mode = name;
            const int relMajor = (pc + offset) % 12;
            int f = (relMajor * 7) % 12;
            if (f > 6) f -= 12;
            k.fifths = f;
            return k;
        }
    }
    return bad();
}

std::string albumKeyName(const mgl::KeySpec& key) {
    std::string mode = key.mode;
    std::transform(mode.begin(), mode.end(), mode.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return key.tonic + " " + mode;
}

int keyFlowDistance(const AlbumKey& a, const AlbumKey& b) {
    const int d = std::abs(a.fifths - b.fifths) % 12;
    return std::min(d, 12 - d);
}

// ---------------- readings ----------------

std::optional<double> planEnergyOf(const mgl::Document& plan) {
    double weighted = 0.0;
    long long bars = 0;
    for (const auto& s : plan.sections) {
        if (s.bars <= 0) continue;
        weighted += s.energy.value_or(0.5) * s.bars;
        bars += s.bars;
    }
    if (bars == 0) return std::nullopt;
    return weighted / static_cast<double>(bars);
}

double combinedEnergy(const TrackReadings& r) {
    double sum = 0.0;
    int n = 0;
    if (r.planEnergy) {
        sum += *r.planEnergy;
        ++n;
    }
    if (r.notesPerSecond) {
        sum += std::min(*r.notesPerSecond / kNotesPerSecondFull, 1.0);
        ++n;
    }
    if (r.meanVelocity) {
        sum += *r.meanVelocity / 127.0;
        ++n;
    }
    return n == 0 ? r.energy : sum / n;
}

namespace {
// The score's declared key as "<tonic> <mode>" (mode lower case), any mode; nothing when the score declares none. A plan without
// KEY is compiled in the default key, which nobody declared; a score in another key had it set in the song.
std::optional<std::string> declaredKeyName(const Composition& score, const mgl::Document* plan) {
    if (!score.keyDeclared || (plan && !plan->key && score.key == KeySignature{})) return std::nullopt;
    static const char* const kPc[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    std::string mode = score.key.scale;
    std::transform(mode.begin(), mode.end(), mode.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return std::string(kPc[((score.key.tonic % 12) + 12) % 12]) + " " + mode;
}
}  // namespace

TrackReadings measuredReadings(const Track& t, const Composition& score, const mgl::Document* plan) {
    TrackReadings r;
    r.trackId = t.id;
    r.measured = true;
    r.energy = t.energy;
    std::size_t notes = 0;
    double velocity = 0.0;
    for (const auto& tr : score.tracks)
        for (const auto& n : tr.notes) {
            ++notes;
            velocity += n.velocity;
        }
    r.notes = notes;
    r.seconds = score.timeMap.tickToSeconds(score.endTick());
    if (notes > 0 && r.seconds > 0.0) r.notesPerSecond = static_cast<double>(notes) / r.seconds;
    if (notes > 0) r.meanVelocity = velocity / static_cast<double>(notes);
    if (plan) r.planEnergy = planEnergyOf(*plan);
    if (plan && !plan->tempos.empty()) r.tempo = static_cast<int>(std::lround(plan->tempos.front().bpm));
    else if (!score.timeMap.tempos().empty()) r.tempo = static_cast<int>(std::lround(score.timeMap.bpmAt(0)));
    else r.tempo = t.tempo;
    // MG-4154 (research reading 2): without a plan's KEY, the score's declared key, then the stored song key, then the
    // track's key. That last one is the song's own key on a track stored before MG-4154 from a song file (add-track wrote
    // the song's key there); with a plan (auto album, add-track --mgl) it is the plan's, so it is marked keyPlanned.
    if (plan && plan->key) r.key = albumKeyName(*plan->key);
    else if (auto k = declaredKeyName(score, plan)) r.key = *k;
    else if (t.song) r.key = t.song->key;
    else {
        r.key = t.key;
        r.keyPlanned = plan != nullptr;
    }
    std::string form;
    if (plan) {
        for (const auto& s : plan->sections) {
            std::string type = s.type.value_or(s.name);
            std::transform(type.begin(), type.end(), type.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            if (!form.empty()) form += '-';
            form += type;
        }
    } else {
        for (const auto& s : score.sections) {
            if (!form.empty()) form += '-';
            form += s.type.empty() ? s.label : s.type;
        }
    }
    r.form = form;
    r.energy = combinedEnergy(r);
    return r;
}

TrackReadings plannedReadings(const Track& t) {
    TrackReadings r;
    r.trackId = t.id;
    r.measured = false;
    r.energy = t.energy;
    r.tempo = t.tempo;
    r.key = t.key;
    return r;
}

PlanEntry planEntry(const Track& t) {
    PlanEntry e;
    e.trackId = t.id;
    const PlannedValues stored{t.key, t.tempo, t.energy};
    if (t.song) {
        e.planned = stored;
        e.song = PlannedValues{t.song->key, t.song->tempo, t.song->energy};
        e.songVersion = t.song->revision;
    } else if (t.branch) {
        e.song = stored;  // stored before MG-4154: the song's values over the plan; the plan is unknown
    } else {
        e.planned = stored;
    }
    if (e.planned && e.song) {
        auto pk = parseAlbumKey(e.planned->key);
        auto sk = parseAlbumKey(e.song->key);
        if (!(pk.ok() && sk.ok() && sameKey(pk.value(), sk.value()))) e.differs.push_back("key");
        if (e.planned->tempo != e.song->tempo) e.differs.push_back("tempo");
    }
    return e;
}

Json planEntryToJson(const PlanEntry& e) {
    const auto values = [](const PlannedValues& v) {
        Json j = Json::object();
        j["key"] = v.key;
        j["tempo"] = v.tempo;
        j["energy"] = v.energy;
        return j;
    };
    Json j = Json::object();
    j["track"] = e.trackId;
    j["planned"] = e.planned ? values(*e.planned) : Json("unknown");
    if (e.song) {
        j["song"] = values(*e.song);
        j["song_version"] = e.songVersion ? *e.songVersion : std::string("unknown");
    }
    Json d = Json::array();
    for (const auto& x : e.differs) d.push(Json(x));
    j["differs"] = d;
    if (e.songNote) j["song_note"] = *e.songNote;  // MG-4154: only then, so other entries keep their bytes
    return j;
}

std::string planEntryLine(const PlanEntry& e) {
    const auto values = [](const PlannedValues& v) {
        char energy[16];
        std::snprintf(energy, sizeof energy, "%.2f", v.energy);
        return v.key + " " + std::to_string(v.tempo) + " " + energy;
    };
    std::string s = "plan " + e.trackId + ": planned " + (e.planned ? values(*e.planned) : std::string("unknown"));
    s += " | song " + (e.song ? values(*e.song) + " (" + (e.songVersion ? *e.songVersion : std::string("version unknown")) + ")"
                              : e.songNote ? *e.songNote : std::string("none yet"));
    s += " | differs: ";
    if (e.differs.empty()) s += "none";
    for (std::size_t i = 0; i < e.differs.size(); ++i) s += (i ? ", " : "") + e.differs[i];
    return s;
}

std::optional<SongValues> songValuesOf(const Composition& score, const mgl::Document* plan, std::string revision) {
    SongValues v;
    v.revision = std::move(revision);
    if (plan && plan->key) {
        v.key = albumKeyName(*plan->key);
        v.tempo = !plan->tempos.empty() ? static_cast<int>(std::lround(plan->tempos.front().bpm)) : 120;
        v.energy = planEnergyOf(*plan).value_or(0.5);
        return v;
    }
    auto key = declaredKeyName(score, plan);
    if (!key) return std::nullopt;
    v.key = *key;
    v.tempo = static_cast<int>(std::lround(score.timeMap.bpmAt(0)));
    v.energy = 0.5;
    return v;
}

std::string albumCannotHold(const SongValues& v) {
    if (!parseAlbumKey(v.key).ok()) return "the song's key " + v.key + " is not one an album can hold";
    if (v.tempo < kMinTempo || v.tempo > kMaxTempo) return "the song's tempo " + std::to_string(v.tempo) + " BPM is outside the album's 20..300";
    if (!std::isfinite(v.energy) || v.energy < 0.0 || v.energy > 1.0) return "the song's energy is outside 0..1";
    return {};
}

PlanEntry planEntryWith(const Track& t, const std::optional<SongValues>& now) {
    if (t.song || !t.branch) return planEntry(t);
    PlanEntry e;
    e.trackId = t.id;
    if (now && !albumCannotHold(*now).empty()) {
        // Stored with the plan only (research reading 2): the stored values are the plan, `now` the song.
        Track with = t;
        with.song = *now;
        return planEntry(with);
    }
    if (now) {
        e.song = PlannedValues{now->key, now->tempo, now->energy};
        e.songVersion = now->revision;
    } else {
        e.planned = PlannedValues{t.key, t.tempo, t.energy};  // said to be planned, never shown as the song's
    }
    return e;
}

std::string trackValuesText(const PlanEntry& e) {
    const auto values = [](const PlannedValues& v) { return v.key + ", " + std::to_string(v.tempo) + " BPM"; };
    if (!e.song && e.songNote) return (e.planned ? "planned " + values(*e.planned) : std::string("plan unknown")) + "; " + *e.songNote;
    if (!e.song) return e.planned ? "planned " + values(*e.planned) : std::string("plan unknown, no song yet");
    std::string s = "song " + values(*e.song);
    if (!e.planned) return s + ", plan unknown";
    if (e.differs.empty()) return s + ", as planned";
    s += "; planned " + values(*e.planned) + " (";
    for (std::size_t i = 0; i < e.differs.size(); ++i) s += (i ? " and " : "") + e.differs[i];
    return s + " differs)";
}

Json readingsToJson(const TrackReadings& r) {
    Json j = Json::object();
    j["track"] = r.trackId;
    j["source"] = r.measured ? "measured" : "planned";
    if (r.planEnergy) j["plan_energy"] = *r.planEnergy;
    if (r.notesPerSecond) j["notes_per_second"] = *r.notesPerSecond;
    if (r.meanVelocity) j["mean_velocity"] = *r.meanVelocity;
    j["energy"] = r.energy;
    j["tempo"] = r.tempo;
    j["key"] = r.key;
    if (r.keyPlanned) j["key_source"] = "planned";  // MG-4154: only then, so other readings keep their bytes
    j["form"] = r.form;
    j["seconds"] = r.seconds;
    j["notes"] = static_cast<std::uint64_t>(r.notes);
    return j;
}

// ---------------- arc template ----------------

std::string_view outcomeName(Outcome o) {
    switch (o) {
        case Outcome::Pass: return "pass";
        case Outcome::Fail: return "fail";
        case Outcome::NotApplicable: return "not_applicable";
        case Outcome::NotCounted: return "not_counted";
    }
    return "pass";
}

std::vector<std::string> templateSlots(std::size_t n) {
    std::vector<std::string> s;
    for (std::size_t i = 0; i < n; ++i) {
        if (i == 0) s.push_back("opener");
        else if (i + 1 == n) s.push_back("closer");
        else s.push_back(i % 2 == 1 ? "down" : "up");
    }
    return s;
}

const std::vector<OrderProfile>& orderProfiles() {
    static const std::vector<OrderProfile> profiles = {
        {kArcTemplateClassic,
         "number of failures of the classic order rules: opener_strongest, energy_alternates (per step), tempo_peak_interior, "
         "closer_calmer, closer_not_weakest, neighbours_distinct (per pair)"},
        {kOrderProfileRise, "number of steps whose energy falls by more than the margin"},
        {kOrderProfileArch,
         "with p the first highest-energy position: steps before p that fall by more than the margin, plus steps after p that rise "
         "by more than the margin, plus 1 when p is the first or last position of an album of 3 or more tracks"},
    };
    return profiles;
}

bool isOrderProfile(std::string_view name) {
    const auto& p = orderProfiles();
    return std::any_of(p.begin(), p.end(), [&](const OrderProfile& x) { return x.name == name; });
}

std::optional<std::size_t> orderProfileScore(std::string_view name, const std::vector<TrackReadings>& readings, double margin) {
    const std::vector<Item> items = itemsOf(readings);
    std::vector<const Item*> s;
    for (const auto& it : items) s.push_back(&it);
    return profileScore(name, s, margin);
}

// MG-1421: the same comparisons as orderFailures, riseScore and archScore, one site per failure counted.
std::optional<std::vector<OrderFailureSite>> orderFailureSites(std::string_view name, const std::vector<TrackReadings>& readings,
                                                               double margin) {
    const std::vector<Item> items = itemsOf(readings);
    std::vector<const Item*> s;
    for (const auto& it : items) s.push_back(&it);
    const std::size_t n = s.size();
    std::vector<OrderFailureSite> out;
    auto add = [&](const char* rule, std::size_t from) { out.push_back({rule, from, from + 1}); };
    if (name == kArcTemplateClassic) {
        if (n >= 2) {
            double best = -1.0;
            for (std::size_t i = 1; i < n; ++i) best = std::max(best, s[i]->energy);
            if (s[0]->energy < best - margin - kEps) add("opener", 0);
        }
        if (n >= 3) {
            for (std::size_t i = 1; i + 1 < n; ++i) {
                const double d1 = s[i]->energy - s[i - 1]->energy, d2 = s[i + 1]->energy - s[i]->energy;
                if (!((d1 > kEps && d2 < -kEps) || (d1 < -kEps && d2 > kEps))) add("alternates", i);
            }
            int interior = 0;
            for (std::size_t i = 1; i + 1 < n; ++i) interior = std::max(interior, s[i]->tempo);
            if (!(interior > s[0]->tempo && interior > s[n - 1]->tempo)) add("tempo_peak", 0);
        }
        if (n >= 2 && !(s[n - 1]->energy < s[0]->energy - kEps)) add("closer_calmer", n - 2);
        if (n >= 3) {
            double weakest = 2.0;
            for (std::size_t i = 1; i + 1 < n; ++i) weakest = std::min(weakest, s[i]->energy);
            if (s[n - 1]->energy < weakest - margin - kEps) add("closer_not_weakest", n - 2);
        }
        if (n >= 2)
            for (std::size_t i = 0; i + 1 < n; ++i)
                if (s[i]->keyText == s[i + 1]->keyText && s[i]->tempo == s[i + 1]->tempo && s[i]->form == s[i + 1]->form)
                    add("neighbours", i);
        return out;
    }
    if (name == kOrderProfileRise) {
        for (std::size_t i = 0; i + 1 < n; ++i)
            if (s[i + 1]->energy < s[i]->energy - margin - kEps) add("rise_fall", i);
        return out;
    }
    if (name == kOrderProfileArch) {
        if (n == 0) return out;
        std::size_t p = 0;
        for (std::size_t i = 1; i < n; ++i)
            if (s[i]->energy > s[p]->energy + kEps) p = i;
        for (std::size_t i = 0; i + 1 < n; ++i) {
            if (i + 1 <= p && s[i + 1]->energy < s[i]->energy - margin - kEps) add("arch_fall_before_peak", i);
            if (i >= p && s[i + 1]->energy > s[i]->energy + margin + kEps) add("arch_rise_after_peak", i);
        }
        if (n >= 3 && (p == 0 || p == n - 1)) add("arch_peak_at_end", p == 0 ? 0 : n - 2);
        return out;
    }
    return std::nullopt;
}

// ---------------- MG-1418 user order profile ----------------
Result<UserOrderProfile> parseUserOrderProfile(const Json& j) {
    using R = Result<UserOrderProfile>;
    const char* code = "ws.album.order_profile_file";
    if (!j.isObject() || j["schema"].asString() != kUserOrderProfileSchema)
        return R::fail(code, std::string("the profile file needs \"schema\": \"") + kUserOrderProfileSchema + "\"");
    UserOrderProfile p;
    p.name = j["name"].asString();
    if (p.name.empty() || p.name.size() > 64) return R::fail(code, "the profile needs a name of 1..64 characters");
    if (!j["bands"].isObject()) return R::fail(code, "the profile needs a \"bands\" object");
    for (const auto& [k, v] : j["bands"].asObject()) {
        std::optional<std::pair<double, double>>* slot = k == "energy_step" ? &p.energyStep : k == "tempo_ratio" ? &p.tempoRatio
                                                         : k == "key_distance" ? &p.keyDistance : nullptr;
        if (!slot) return R::fail(code, "unknown band '" + k + "' (energy_step, tempo_ratio, key_distance)");
        if (!v.isArray() || v.size() != 2 || !v.asArray()[0].isNumber() || !v.asArray()[1].isNumber())
            return R::fail(code, "band '" + k + "' must be [low, high]");
        const double lo = v.asArray()[0].asDouble(), hi = v.asArray()[1].asDouble();
        if (!std::isfinite(lo) || !std::isfinite(hi) || lo > hi) return R::fail(code, "band '" + k + "' needs finite low <= high");
        *slot = std::make_pair(lo, hi);
    }
    if (!p.energyStep && !p.tempoRatio && !p.keyDistance) return R::fail(code, "the profile needs at least one band");
    return p;
}

Json userOrderProfileJson(const UserOrderProfile& p) {
    Json j = Json::object();
    j["schema"] = kUserOrderProfileSchema;
    j["name"] = p.name;
    Json b = Json::object();
    auto band = [&](const char* k, const std::optional<std::pair<double, double>>& v) {
        if (!v) return;
        Json a = Json::array();
        a.push(Json(v->first));
        a.push(Json(v->second));
        b[k] = a;
    };
    band("energy_step", p.energyStep);
    band("tempo_ratio", p.tempoRatio);
    band("key_distance", p.keyDistance);
    j["bands"] = b;
    return j;
}

std::vector<std::size_t> userOrderProfileBreaks(const UserOrderProfile& p, const std::vector<TrackReadings>& ordered) {
    std::vector<std::size_t> out;
    const auto inside = [](const std::pair<double, double>& b, double x) { return x >= b.first && x <= b.second; };
    for (std::size_t i = 0; i + 1 < ordered.size(); ++i) {
        const TrackReadings& a = ordered[i];
        const TrackReadings& b = ordered[i + 1];
        bool ok = true;
        if (p.energyStep) ok = ok && inside(*p.energyStep, combinedEnergy(b) - combinedEnergy(a));
        if (p.tempoRatio && a.tempo > 0) ok = ok && inside(*p.tempoRatio, static_cast<double>(b.tempo) / static_cast<double>(a.tempo));
        if (p.keyDistance) {
            auto ka = parseAlbumKey(a.key);
            auto kb = parseAlbumKey(b.key);
            if (ka.ok() && kb.ok()) ok = ok && inside(*p.keyDistance, static_cast<double>(keyFlowDistance(ka.value(), kb.value())));
        }
        if (!ok) out.push_back(i);
    }
    return out;
}

ArcReport checkArc(const Album& a, const std::vector<TrackReadings>& readings) {
    ArcReport r;
    r.arcTemplate = a.arcTemplate;
    r.margin = a.margin;
    r.readings = readings;
    r.slots = templateSlots(a.tracks.size());
    for (const auto& t : a.tracks) r.order.push_back(t.id);
    const std::size_t n = std::min(a.tracks.size(), readings.size());
    std::vector<Item> items = itemsOf(readings);
    items.resize(n);
    std::vector<const Item*> s;
    for (const auto& it : items) s.push_back(&it);
    const auto f = orderFailures(s, a.margin);
    const auto name = [&](std::size_t i) { return a.tracks[i].id; };

    auto add = [&](std::string id, bool applicable, std::size_t failures, std::string detail, bool orderDependent = true) {
        RuleResult x;
        x.id = std::move(id);
        x.orderDependent = orderDependent;
        x.failures = applicable ? failures : 0;
        x.outcome = !applicable ? Outcome::NotApplicable : failures ? Outcome::Fail : Outcome::Pass;
        x.detail = applicable ? std::move(detail) : std::string("needs more tracks");
        r.rules.push_back(std::move(x));
    };

    if (a.arcTemplate != kArcTemplateClassic) {  // MG-695: one rule, failures = the profile score
        std::string d = "energy";
        for (std::size_t i = 0; i < n; ++i) d += " " + fmt(items[i].energy);
        for (const auto& pr : orderProfiles())
            if (pr.name == a.arcTemplate) d += "; " + pr.rule;
        add(a.arcTemplate + "_order", n >= 2, profileScore(a.arcTemplate, s, a.margin).value_or(0), d);
    } else {
        {
            std::string d;
            if (n >= 2) {
                std::size_t best = 1;
                for (std::size_t i = 2; i < n; ++i)
                    if (items[i].energy > items[best].energy) best = i;
                d = "opener " + name(0) + " " + fmt(items[0].energy) + " vs strongest other " + name(best) + " " + fmt(items[best].energy) +
                    " (margin " + fmt(a.margin, 2) + ")";
            }
            add("opener_strongest", n >= 2, f[kOpener], d);
        }
        {
            std::string d = "energy";
            for (std::size_t i = 0; i < n; ++i) d += " " + fmt(items[i].energy);
            d += "; " + std::to_string(f[kAlternates]) + " step(s) without a change of direction";
            add("energy_alternates", n >= 3, f[kAlternates], d);
        }
        {
            std::string d = "tempo";
            for (std::size_t i = 0; i < n; ++i) d += " " + std::to_string(items[i].tempo);
            d += "; the highest interior tempo must exceed the opener's and the closer's";
            add("tempo_peak_interior", n >= 3, f[kTempoPeak], d);
        }
        {
            std::string d = n >= 2 ? "closer " + fmt(items[n - 1].energy) + " < opener " + fmt(items[0].energy) : std::string();
            add("closer_calmer", n >= 2, f[kCloserCalmer], d);
        }
        {
            std::string d;
            if (n >= 3) {
                double weakest = 2.0;
                for (std::size_t i = 1; i + 1 < n; ++i) weakest = std::min(weakest, items[i].energy);
                d = "closer " + fmt(items[n - 1].energy) + " >= weakest interior " + fmt(weakest) + " - margin " + fmt(a.margin, 2);
            }
            add("closer_not_weakest", n >= 3, f[kCloserNotWeakest], d);
        }
        add("neighbours_distinct", n >= 2, f[kNeighbours], std::to_string(f[kNeighbours]) + " neighbour pair(s) share key, tempo and form");
    }
    {
        std::size_t out = 0;
        std::string d;
        for (std::size_t i = 0; i < n; ++i)
            if (items[i].tempo < a.bible.tempoBand.minBpm || items[i].tempo > a.bible.tempoBand.maxBpm) {
                ++out;
                d += (d.empty() ? "" : ", ") + name(i) + " " + std::to_string(items[i].tempo);
            }
        add("tempo_in_band", n >= 1, out,
            "band " + std::to_string(a.bible.tempoBand.minBpm) + ".." + std::to_string(a.bible.tempoBand.maxBpm) + (d.empty() ? "" : "; outside: " + d),
            false);
    }
    {
        std::vector<AlbumKey> set;
        for (const auto& k : a.bible.keys)
            if (auto pk = parseAlbumKey(k); pk.ok()) set.push_back(pk.value());
        std::size_t out = 0;
        std::string d;
        for (std::size_t i = 0; i < n; ++i) {
            const bool in = items[i].key && std::any_of(set.begin(), set.end(), [&](const AlbumKey& k) { return sameKey(k, *items[i].key); });
            if (!in) {
                ++out;
                d += (d.empty() ? "" : ", ") + name(i) + " " + items[i].keyText;
            }
        }
        add("key_in_set", n >= 1, out, d.empty() ? "every track key is in the key set" : "outside the key set: " + d, false);
    }
    for (const auto& x : r.rules) {
        if (x.outcome != Outcome::Fail) continue;
        (x.orderDependent ? r.violations : r.findings) += x.failures;
    }
    r.keyFlow = keyFlowOf(s);
    r.pass = r.violations == 0 && r.findings == 0;
    return r;
}

const std::string& orderProfileInForce(const Album& a) { return a.orderProfile ? *a.orderProfile : a.arcTemplate; }

ArcReport checkArcForPerson(const Album& a, const std::vector<TrackReadings>& readings) {
    Album under = a;
    under.arcTemplate = orderProfileInForce(a);
    ArcReport r = checkArc(under, readings);
    if (under.arcTemplate == kArcTemplateClassic) {
        for (auto& x : r.rules)
            if (x.orderDependent && x.outcome != Outcome::NotApplicable) x.outcome = Outcome::NotCounted;
        r.violations = 0;
        r.pass = r.findings == 0;
        r.orderNote = kOrderNotCountedText;
    } else if (r.violations > 0) {
        r.orderNote = sequenceAlbum(under, readings).report.orderNote;
    }
    return r;
}

Json arcReportToJson(const ArcReport& r) {
    Json j = Json::object();
    j["template"] = r.arcTemplate;
    j["margin"] = r.margin;
    j["pass"] = r.pass;
    j["violations"] = static_cast<std::uint64_t>(r.violations);
    j["findings"] = static_cast<std::uint64_t>(r.findings);
    j["key_flow"] = r.keyFlow;
    j["energy_definition"] =
        "mean of bar-weighted plan ENERGY, min(notes per second / 32, 1) and mean velocity / 127 (planned energy when not measured)";
    Json order = Json::array(), tracks = Json::array(), rules = Json::array();
    for (std::size_t i = 0; i < r.order.size(); ++i) {
        order.push(Json(r.order[i]));
        if (i < r.readings.size()) {
            Json t = readingsToJson(r.readings[i]);
            t["position"] = static_cast<std::uint64_t>(i + 1);
            t["slot"] = i < r.slots.size() ? r.slots[i] : std::string();
            tracks.push(t);
        }
    }
    for (const auto& x : r.rules) {
        Json y = Json::object();
        y["id"] = x.id;
        y["outcome"] = std::string(outcomeName(x.outcome));
        y["order_dependent"] = x.orderDependent;
        y["failures"] = static_cast<std::uint64_t>(x.failures);
        y["detail"] = x.detail;
        rules.push(y);
    }
    j["order"] = order;
    j["tracks"] = tracks;
    j["rules"] = rules;
    if (!r.orderNote.empty()) j["order_note"] = r.orderNote;
    return j;
}

SequenceResult sequenceAlbum(const Album& a, const std::vector<TrackReadings>& readings) {
    SequenceResult out;
    const std::string& profile = orderProfileInForce(a);  // MG-4798
    const std::size_t n = std::min(a.tracks.size(), readings.size());
    const std::vector<Item> items = [&] {
        auto v = itemsOf(readings);
        v.resize(n);
        return v;
    }();
    std::vector<std::size_t> best(n);
    std::iota(best.begin(), best.end(), std::size_t{0});
    if (n <= kExhaustiveLimit) {
        out.method = "exhaustive";
        std::vector<std::size_t> perm = best;
        Cost bestCost = costOf(items, perm, a.margin, profile);
        std::size_t evaluated = 1;
        while (std::next_permutation(perm.begin(), perm.end())) {
            ++evaluated;
            const Cost c = costOf(items, perm, a.margin, profile);
            if (c < bestCost) {  // strictly better: the earliest order in lexicographic index order wins ties
                bestCost = c;
                best = perm;
            }
        }
        out.evaluated = n == 0 ? 0 : evaluated;
    } else {
        out.method = "local_search";
        // Constructive start: the strongest track opens; then the weakest and strongest remaining alternate.
        std::vector<std::size_t> rest(n);
        std::iota(rest.begin(), rest.end(), std::size_t{0});
        std::stable_sort(rest.begin(), rest.end(), [&](std::size_t x, std::size_t y) { return items[x].energy > items[y].energy; });
        std::vector<std::size_t> perm = {rest.front()};
        rest.erase(rest.begin());
        for (std::size_t pos = 1; pos < n; ++pos) {
            if (pos % 2 == 1) {
                perm.push_back(rest.back());
                rest.pop_back();
            } else {
                perm.push_back(rest.front());
                rest.erase(rest.begin());
            }
        }
        Cost cost = costOf(items, perm, a.margin, profile);
        std::size_t evaluated = 1;
        while (true) {
            std::vector<std::size_t> bestNext;
            Cost bestNextCost = cost;
            for (std::size_t i = 0; i < n; ++i)
                for (std::size_t j = i + 1; j < n; ++j) {
                    std::vector<std::size_t> cand = perm;
                    std::swap(cand[i], cand[j]);
                    ++evaluated;
                    const Cost c = costOf(items, cand, a.margin, profile);
                    if (c < bestNextCost || (c == bestNextCost && !bestNext.empty() && cand < bestNext)) {
                        bestNextCost = c;
                        bestNext = std::move(cand);
                    }
                }
            if (bestNext.empty() || !(bestNextCost < cost)) break;
            perm = std::move(bestNext);
            cost = bestNextCost;
        }
        best = perm;
        out.evaluated = evaluated;
    }
    out.order = best;
    Album ordered = applySequence(a, out);
    ordered.arcTemplate = profile;
    std::vector<TrackReadings> orderedReadings;
    for (auto i : best) orderedReadings.push_back(readings[i]);
    out.report = checkArc(ordered, orderedReadings);
    if (out.report.violations > 0)
        out.report.orderNote = out.method == "exhaustive" ? "no order of these tracks passes " + profile
                                                          : "no order that passes " + profile + " was found; not every order was tried";
    return out;
}

Album applySequence(const Album& a, const SequenceResult& s) {
    Album out = a;
    if (s.order.size() != a.tracks.size()) return out;
    out.tracks.clear();
    for (auto i : s.order) out.tracks.push_back(a.tracks[i]);
    const auto slots = templateSlots(out.tracks.size());
    for (std::size_t i = 0; i < out.tracks.size(); ++i) out.tracks[i].slot = slots[i];
    return out;
}

Json sequenceToJson(const Album& a, const SequenceResult& s) {
    Json j = Json::object();
    j["method"] = s.method;
    j["evaluated"] = static_cast<std::uint64_t>(s.evaluated);
    Json order = Json::array();
    for (auto i : s.order)
        if (i < a.tracks.size()) order.push(Json(a.tracks[i].id));
    j["order"] = order;
    j["arc"] = arcReportToJson(s.report);
    j["tie_break"] = "fewest template violations, then key flow, then input order";
    return j;
}

// ---------------- export ----------------

std::string trackFileStem(std::size_t position, const Track& t) {
    char num[16];
    std::snprintf(num, sizeof num, "%02zu", position);
    std::string slug = slugOf(t.title);
    if (slug.empty()) slug = t.id;
    return std::string(num) + "-" + slug;
}

Result<std::vector<ExportFile>> exportBundle(const Album& a, std::string_view revisionToken, const std::vector<ExportTrackInput>& inputs,
                                             const ArcReport& report) {
    using R = Result<std::vector<ExportFile>>;
    if (a.tracks.empty()) return R::fail("ws.album.size", "the album has no tracks to export");
    if (inputs.size() != a.tracks.size()) return R::fail("ws.album.export", "export inputs do not match the album's tracks");
    for (std::size_t i = 0; i < a.tracks.size(); ++i) {
        if (!inputs[i].score) return R::fail("ws.album.export_track", "track '" + a.tracks[i].id + "' has no song version yet; nothing was exported");
        if (!inputs[i].plan) return R::fail("ws.album.export_plan", "track '" + a.tracks[i].id + "' has no MGL plan; nothing was exported");
    }
    std::vector<ExportFile> files;
    Json tracks = Json::array();
    for (std::size_t i = 0; i < a.tracks.size(); ++i) {
        const Track& t = a.tracks[i];
        const std::string stem = trackFileStem(i + 1, t);
        midi::SmfExportReport midiReport;  // MG-830: shown by the CLI, never written into the album folder
        const auto smf = midi::writeSmf(midi::compositionToSmf(*inputs[i].score, midi::SmfExportVersion::V3, &midiReport));
        ExportFile mid{stem + ".mid", std::string(smf.begin(), smf.end()), {}, std::move(midiReport)};
        mid.sha256 = sha256Hex(mid.bytes);
        auto text = mgl::formatText(*inputs[i].plan);
        if (!text.ok()) return R::fail("ws.album.export", "the plan of track '" + t.id + "' cannot be written as MGL text; nothing was exported");
        ExportFile mgl{stem + ".mgl", *text.text, {}};
        mgl.sha256 = sha256Hex(mgl.bytes);
        Json x = Json::object();
        x["position"] = static_cast<std::uint64_t>(i + 1);
        x["id"] = t.id;
        x["title"] = t.title;
        x["slot"] = t.slot;
        x["branch"] = t.branch ? Json(*t.branch) : Json();
        x["revision"] = inputs[i].revision;
        x["mid"] = mid.name;
        x["mgl"] = mgl.name;
        x["mid_sha256"] = mid.sha256;
        x["mgl_sha256"] = mgl.sha256;
        if (i < report.readings.size()) x["readings"] = readingsToJson(report.readings[i]);
        tracks.push(x);
        files.push_back(std::move(mid));
        files.push_back(std::move(mgl));
    }
    Json m = Json::object();
    m["schema"] = kExportSchema;
    m["revision"] = std::string(revisionToken);
    m["album"] = albumToJson(a);
    m["tracks"] = tracks;
    m["arc"] = arcReportToJson(report);
    ExportFile manifest{"manifest.json", m.dump(1) + "\n", {}};
    manifest.sha256 = sha256Hex(manifest.bytes);
    files.push_back(std::move(manifest));
    return files;
}

}  // namespace mg::album
