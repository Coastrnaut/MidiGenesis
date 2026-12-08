// MG-924 (Round 7, G5a): the MG-725 version 1 theory fixture generator, a statement-by-statement port of
// scripts/experiments/validity.py (lines 1-1700: tables, detector, grid search, plants, key passages, writers, split
// plan). Every Python ordering that decides bytes is kept: candidate and voicing order, `shuffled`, dict insertion
// order where it matters, stable sorts and the pf.crossed loop fall-through. Spec:
// specs/924-mg-924-studio-theory-fixtures-generate/. Regeneration must equal the committed fixtures byte for byte.
//
// Independence (I1): includes only core headers and midigenesis/theory/fixtures.h.
#include "midigenesis/theory/fixtures.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <iterator>
#include <mutex>
#include <optional>
#include <set>
#include <stdexcept>
#include <thread>
#include <tuple>
#include <unordered_map>
#include <utility>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/random.h"

namespace mg::theory::fixtures {

std::string dumpsCompact(const Json& value) { return value.dump() + "\n"; }
std::string dumpsIndent1(const Json& value) { return value.dump(1) + "\n"; }

std::string setHash(const std::map<std::string, std::string>& pathToSha256) {
    std::string text;
    for (const auto& [p, h] : pathToSha256) text += p + " " + h + "\n";
    return sha256Hex(text);
}

namespace {

// ---------------------------------------------------------------- constants (validity.py header)

constexpr int PPQ = 480;
constexpr int BAR = 1920;
constexpr std::int64_t SEED_FAMILY = 20261203;
constexpr int NP = -100000;  // "None" pitch
const char* const DEFINITIONS = "docs/lab/engineering/rounds/round6/contracts/theory-definitions.md";

const std::vector<std::string> RULES = {"vl.parallel_fifths", "vl.parallel_octaves_unisons", "vl.hidden_outer",
                                        "vl.voice_crossing", "vl.spacing_upper", "vl.range",
                                        "vl.unresolved_leading_tone", "vl.unresolved_seventh", "cad.type"};
const std::array<const char*, 12> NAMES = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};

struct Range {
    int lo, hi;
    bool operator==(const Range& o) const { return lo == o.lo && hi == o.hi; }
};

Range profileRange(const std::string& p) {
    if (p == "fixture.upper") return {60, 81};
    if (p == "fixture.middle") return {53, 74};
    if (p == "fixture.low_middle") return {48, 69};
    if (p == "fixture.lower") return {36, 64};
    if (p == "fixture.compass") return {41, 79};
    return {0, 127};  // example.open
}

const std::vector<std::pair<std::string, std::string>>& textureVoices(const std::string& t) {
    static const std::vector<std::pair<std::string, std::string>> two = {{"U", "fixture.upper"}, {"L", "fixture.lower"}};
    static const std::vector<std::pair<std::string, std::string>> chorale = {
        {"S", "fixture.upper"}, {"A", "fixture.middle"}, {"T", "fixture.low_middle"}, {"B", "fixture.lower"}};
    static const std::vector<std::pair<std::string, std::string>> pop = {{"M", "fixture.upper"},
                                                                         {"C1", "fixture.compass"},
                                                                         {"C2", "fixture.compass"},
                                                                         {"C3", "fixture.compass"},
                                                                         {"Bs", "fixture.lower"}};
    if (t == "two_voice") return two;
    if (t == "chorale") return chorale;
    return pop;
}

const std::vector<int>& scaleOf(const std::string& mode) {
    static const std::vector<int> major = {0, 2, 4, 5, 7, 9, 11}, minor = {0, 2, 3, 5, 7, 8, 11},
                                  natural = {0, 2, 3, 5, 7, 8, 10}, dorian = {0, 2, 3, 5, 7, 9, 10},
                                  mixo = {0, 2, 4, 5, 7, 9, 10};
    if (mode == "major") return major;
    if (mode == "minor") return minor;
    if (mode == "natural_minor") return natural;
    if (mode == "dorian") return dorian;
    if (mode == "mixolydian") return mixo;
    throw std::logic_error("scale " + mode);
}

int pmod(int a, int b) {
    int r = a % b;
    return r < 0 ? r + b : r;
}
int pdiv(int a, int b) {  // Python floor division
    int q = a / b;
    if ((a % b != 0) && ((a < 0) != (b < 0))) --q;
    return q;
}

struct RomanDef {
    int off;
    std::vector<int> ivs;
};

const RomanDef& romanDef(const std::string& mode, const std::string& roman) {
    static const std::map<std::string, RomanDef> major = {
        {"I", {0, {0, 4, 7}}},       {"ii", {2, {0, 3, 7}}},       {"iii", {4, {0, 3, 7}}},
        {"IV", {5, {0, 4, 7}}},      {"V", {7, {0, 4, 7}}},        {"vi", {9, {0, 3, 7}}},
        {"viio", {11, {0, 3, 6}}},   {"V7", {7, {0, 4, 7, 10}}},   {"ii7", {2, {0, 3, 7, 10}}},
        {"viih7", {11, {0, 3, 6, 10}}}, {"bVII", {10, {0, 4, 7}}}};
    static const std::map<std::string, RomanDef> minor = {
        {"i", {0, {0, 3, 7}}},       {"iio", {2, {0, 3, 6}}},      {"III", {3, {0, 4, 7}}},
        {"iv", {5, {0, 3, 7}}},      {"V", {7, {0, 4, 7}}},        {"VI", {8, {0, 4, 7}}},
        {"viio", {11, {0, 3, 6}}},   {"V7", {7, {0, 4, 7, 10}}},   {"iih7", {2, {0, 3, 6, 10}}},
        {"viio7", {11, {0, 3, 6, 9}}}, {"IV", {5, {0, 4, 7}}}};
    const auto& m = mode == "major" ? major : minor;
    auto it = m.find(roman);
    if (it == m.end()) throw std::logic_error("roman " + mode + " " + roman);
    return it->second;
}

std::string toMinor(const std::string& r) {
    static const std::map<std::string, std::string> m = {{"I", "i"},   {"ii", "iio"}, {"iii", "III"}, {"IV", "iv"},
                                                         {"vi", "VI"}, {"ii7", "iih7"}, {"viih7", "viio7"}};
    auto it = m.find(r);
    return it == m.end() ? r : it->second;
}
std::string toMajor(const std::string& r) {  // {v: k for k, v in TO_MINOR.items()}.get(r, r)
    static const std::map<std::string, std::string> m = {{"i", "I"},   {"iio", "ii"}, {"III", "iii"}, {"iv", "IV"},
                                                         {"VI", "vi"}, {"iih7", "ii7"}, {"viio7", "viih7"}};
    auto it = m.find(r);
    return it == m.end() ? r : it->second;
}

bool isDominant(const std::string& r) { return r == "V" || r == "V7" || r == "viio" || r == "viio7" || r == "viih7"; }

std::string suffixOf(const std::vector<int>& ivs) {
    if (ivs == std::vector<int>{0, 4, 7}) return "";
    if (ivs == std::vector<int>{0, 3, 7}) return "m";
    if (ivs == std::vector<int>{0, 3, 6}) return "dim";
    if (ivs == std::vector<int>{0, 4, 7, 10}) return "7";
    if (ivs == std::vector<int>{0, 3, 7, 10}) return "m7";
    if (ivs == std::vector<int>{0, 3, 6, 10}) return "m7b5";
    if (ivs == std::vector<int>{0, 3, 6, 9}) return "dim7";
    throw std::logic_error("suffix");
}

struct Key {
    int tonic = 0;
    std::string mode;  // major | minor (| dorian | mixolydian | major_first ... as cells)
};

std::vector<Key> allKeys() {
    std::vector<Key> ks;
    for (int t = 0; t < 12; ++t)
        for (const char* m : {"major", "minor"}) ks.push_back({t, m});
    return ks;
}

std::string keyId(const Key& k) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "k%02d%s", k.tonic, k.mode.substr(0, 3).c_str());
    return buf;
}

// ---------------------------------------------------------------- chords

struct Chord {
    std::string roman;
    int root_pc = 0;
    std::vector<int> pcs;
    int bass_pc = 0;
    int seventh_pc = -1;  // -1: None
    std::string symbol;
    int tick = 0, dur = 0;  // only for spans in a note list
};

bool hasPc(const std::vector<int>& pcs, int pc) { return std::find(pcs.begin(), pcs.end(), pc) != pcs.end(); }

Chord chord(const Key& key, const std::string& romanIn, const std::string& bass = "root") {
    const std::string roman = key.mode == "minor" ? toMinor(romanIn) : romanIn;
    const RomanDef& d = romanDef(key.mode, roman);
    Chord c;
    c.roman = roman;
    c.root_pc = (key.tonic + d.off) % 12;
    for (int i : d.ivs) c.pcs.push_back((c.root_pc + i) % 12);
    c.bass_pc = bass == "root" ? c.pcs[0] : bass == "third" ? c.pcs[1] : c.pcs[2];
    c.seventh_pc = c.pcs.size() == 4 ? c.pcs[3] : -1;
    c.symbol = NAMES[static_cast<std::size_t>(c.root_pc)] + suffixOf(d.ivs) +
               (bass == "root" ? std::string() : std::string("/") + NAMES[static_cast<std::size_t>(c.bass_pc)]);
    return c;
}

Json intArray(const std::vector<int>& v) {
    JsonArray a;
    for (int x : v) a.push_back(Json(x));
    return Json(std::move(a));
}
Json strArray(const std::vector<std::string>& v) {
    JsonArray a;
    for (const auto& x : v) a.push_back(Json(x));
    return Json(std::move(a));
}
Json optInt(int v) { return v < 0 ? Json() : Json(v); }
Json optStr(const std::optional<std::string>& s) { return s ? Json(*s) : Json(); }

Json chordJson(const Chord& c, bool span) {
    JsonObject o{{"roman", Json(c.roman)},       {"root_pc", Json(c.root_pc)}, {"pcs", intArray(c.pcs)},
                 {"bass_pc", Json(c.bass_pc)},   {"seventh_pc", optInt(c.seventh_pc)},
                 {"symbol", Json(c.symbol)}};
    if (span) {
        o["tick"] = Json(c.tick);
        o["dur"] = Json(c.dur);
    }
    return Json(std::move(o));
}

// ---------------------------------------------------------------- note list (mg.theory.notes/1)

struct NoteEv {
    int tick, dur, pitch;
};

struct Voice {
    std::string name;
    int rank = 0;
    std::string profile;
    Range range{0, 127};
    std::vector<NoteEv> notes;
};

struct Doc {
    std::string passage_id;
    int bars = 4;
    std::vector<Voice> voices;
    std::vector<Chord> chords;  // spans
    std::vector<int> phrase_ends;
    std::optional<Key> key;
};

Json docJson(const Doc& d) {
    JsonArray voices;
    for (const auto& v : d.voices) {
        JsonArray notes;
        for (const auto& n : v.notes)
            notes.push_back(Json(JsonObject{{"tick", Json(n.tick)}, {"dur", Json(n.dur)}, {"pitch", Json(n.pitch)}}));
        voices.push_back(Json(JsonObject{{"name", Json(v.name)},
                                         {"rank", Json(v.rank)},
                                         {"profile", Json(v.profile)},
                                         {"range", intArray({v.range.lo, v.range.hi})},
                                         {"notes", Json(std::move(notes))}}));
    }
    JsonArray chords;
    for (const auto& c : d.chords) chords.push_back(chordJson(c, true));
    JsonObject o{{"schema", Json("mg.theory.notes/1")},
                 {"passage_id", Json(d.passage_id)},
                 {"ppq", Json(PPQ)},
                 {"meter", intArray({4, 4})},
                 {"bars", Json(d.bars)},
                 {"voices", Json(std::move(voices))},
                 {"chords", Json(std::move(chords))},
                 {"phrase_ends", intArray(d.phrase_ends)}};
    o["key"] = d.key ? Json(JsonObject{{"tonic_pc", Json(d.key->tonic)}, {"mode", Json(d.key->mode)}}) : Json();
    return Json(std::move(o));
}

// ---------------------------------------------------------------- findings

struct Finding {
    std::string rule;
    std::optional<std::string> subtype;
    std::vector<std::string> voices;
    std::vector<int> tracks;
    int tick = 0;
    Json evidence = Json::object();
    std::string source = "construction";
    std::string defs;
    std::optional<std::string> severityOverride;
};

std::string severityOf(const std::string& rule, const std::optional<std::string>& sub) {
    const std::string k = rule + ":" + (sub ? *sub : std::string("None"));
    if (k == "vl.hidden_outer:fifth") return "info";
    if (rule == "cad.type") return "info";
    return "warning";
}

Json findingJson(const Finding& f) {
    const int bar = f.tick / BAR + 1;
    const double beat = static_cast<double>(f.tick % BAR) / PPQ + 1.0;
    return Json(JsonObject{{"schema", Json("mg.theory.finding/1")},
                           {"rule_id", Json(f.rule)},
                           {"subtype", optStr(f.subtype)},
                           {"definitions_sha256", Json(f.defs)},
                           {"tracks", intArray(f.tracks)},
                           {"voices", strArray(f.voices)},
                           {"bar", Json(bar)},
                           {"beat", Json(beat)},
                           {"tick", Json(f.tick)},
                           {"severity", Json(f.severityOverride ? *f.severityOverride : severityOf(f.rule, f.subtype))},
                           {"evidence", f.evidence.isObject() ? f.evidence : Json::object()},
                           {"label_source", Json(f.source)}});
}

Finding mk(const std::string& rule, std::vector<std::string> voices, std::vector<int> tracks, int tick,
           std::optional<std::string> sub = std::nullopt, Json ev = Json::object()) {
    Finding f;
    f.rule = rule;
    f.voices = std::move(voices);
    f.tracks = std::move(tracks);
    f.tick = tick;
    f.subtype = std::move(sub);
    f.evidence = std::move(ev);
    return f;
}

Json cadEvidence(const std::vector<std::string>& reasons, const std::optional<std::string>& none) {
    return Json(JsonObject{{"iac_reason", strArray(reasons)}, {"none_reason", optStr(none)}});
}

// match_key: rule, subtype, voices, tick (and, for cad.type, the IAC and none reasons)
std::string matchKey(const Finding& f) {
    std::string k = f.rule + "|" + (f.subtype ? "s:" + *f.subtype : std::string("None")) + "|";
    for (const auto& v : f.voices) k += v + ",";
    k += "|" + std::to_string(f.tick) + "|";
    if (f.rule == "cad.type") {
        for (const auto& r : f.evidence["iac_reason"].asArray()) k += r.asString() + ",";
        const Json& n = f.evidence["none_reason"];
        k += "|" + (n.isString() ? "s:" + n.asString() : std::string("None"));
    }
    return k;
}

bool sameFindings(const std::vector<Finding>& a, const std::vector<Finding>& b) {
    std::vector<std::string> ka, kb;
    for (const auto& f : a) ka.push_back(matchKey(f));
    for (const auto& f : b) kb.push_back(matchKey(f));
    std::sort(ka.begin(), ka.end());
    std::sort(kb.begin(), kb.end());
    return ka == kb;
}

// ---------------------------------------------------------------- exhaustive detector (theory-definitions.md 2-11)

const NoteEv* sounding(const std::vector<NoteEv>& notes, int t) {
    for (const auto& n : notes)
        if (n.tick <= t && t < n.tick + n.dur) return &n;
    return nullptr;
}

bool covered(const std::vector<NoteEv>& notes, int t1, int t2) {
    int t = t1;
    while (t < t2) {
        const NoteEv* n = sounding(notes, t);
        if (!n) return false;
        t = n->tick + n->dur;
    }
    return true;
}

std::vector<int> pairOnsets(const std::vector<NoteEv>& a, const std::vector<NoteEv>& b) {
    std::set<int> ts;
    for (const auto& n : a) ts.insert(n.tick);
    for (const auto& n : b) ts.insert(n.tick);
    std::vector<int> out;
    for (int t : ts)
        if (sounding(a, t) && sounding(b, t)) out.push_back(t);
    return out;
}

std::vector<Chord> mergedSpans(const std::vector<Chord>& chords) {
    std::vector<Chord> out;
    for (const auto& c : chords) {
        if (!out.empty() && out.back().roman == c.roman && out.back().pcs == c.pcs && out.back().tick + out.back().dur == c.tick)
            out.back().dur += c.dur;
        else
            out.push_back(c);
    }
    return out;
}

bool known(const Chord& c, const std::string& mode) {
    static const std::set<std::string> major = {"I", "ii", "iii", "IV", "V", "vi", "viio", "V7", "ii7", "viio7", "viih7"};
    static const std::set<std::string> minor = {"i", "iio", "III", "iv", "V", "VI", "viio", "V7", "iih7", "viio7"};
    return (mode == "major" ? major : minor).count(c.roman) > 0;
}

constexpr int RES_REST = -1000000;
constexpr int RES_NONE = -2000000;

int resolution(const std::vector<NoteEv>& notes, const NoteEv& last, int tc) {
    int t = tc;
    while (t <= tc + PPQ) {
        const NoteEv* x = sounding(notes, t);
        if (!x) return RES_REST;
        if (x->pitch != last.pitch) return x->pitch;
        t = x->tick + x->dur;
    }
    return RES_NONE;
}

std::vector<Finding> detect(const Doc& doc) {
    const auto& voices = doc.voices;
    const int n = static_cast<int>(voices.size());
    std::vector<Finding> out;
    auto add = [&](const std::string& rule, std::vector<int> idx, int tick, std::optional<std::string> sub = std::nullopt,
                   Json ev = Json::object()) {
        std::vector<std::string> names;
        for (int i : idx) names.push_back(voices[static_cast<std::size_t>(i)].name);
        Finding f = mk(rule, names, idx, tick, std::move(sub), std::move(ev));
        f.source = "checker";
        out.push_back(std::move(f));
    };
    auto notesOf = [&](int i) -> const std::vector<NoteEv>& { return voices[static_cast<std::size_t>(i)].notes; };
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            const auto& ni = notesOf(i);
            const auto& nj = notesOf(j);
            std::vector<int> e = pairOnsets(ni, nj);
            std::map<int, int> h;
            for (int t : e) h[t] = sounding(ni, t)->pitch - sounding(nj, t)->pitch;
            for (std::size_t k = 0; k + 1 < e.size(); ++k) {
                const int t1 = e[k], t2 = e[k + 1];
                if (!(covered(ni, t1, t2) && covered(nj, t1, t2))) continue;
                const int du = sounding(ni, t2)->pitch - sounding(ni, t1)->pitch;
                const int dl = sounding(nj, t2)->pitch - sounding(nj, t1)->pitch;
                const int c1 = std::abs(h[t1]) % 12, c2 = std::abs(h[t2]) % 12;
                const bool shift = pmod(du, 12) == 0 && pmod(dl, 12) == 0;
                if (du * dl > 0 && c1 == 7 && c2 == 7 && !shift) add("vl.parallel_fifths", {i, j}, t2);
                if (du * dl > 0 && c1 == 0 && c2 == 0 && !shift) add("vl.parallel_octaves_unisons", {i, j}, t2);
                if (i == 0 && j == n - 1 && du * dl > 0 && (c2 == 0 || c2 == 7) && c1 != c2 && std::abs(du) >= 3 &&
                    std::abs(dl) >= 3)
                    add("vl.hidden_outer", {i, j}, t2, std::string(c2 == 0 ? "octave" : "fifth"));
            }
            if (j == i + 1) {
                for (int which = 0; which < 2; ++which) {
                    const std::string rule = which == 0 ? "vl.voice_crossing" : "vl.spacing_upper";
                    const std::size_t minimum = which == 0 ? 2 : 1;
                    if (which == 1 && j == n - 1) continue;
                    std::vector<int> run;
                    for (std::size_t k = 0; k <= e.size(); ++k) {
                        if (k < e.size()) {
                            const int t = e[k];
                            const bool hit = which == 0 ? h[t] < 0 : std::abs(h[t]) > 12;
                            if (hit) {
                                run.push_back(t);
                                continue;
                            }
                        }
                        if (run.size() >= minimum)
                            add(rule, {i, j}, run.front(), std::nullopt, Json(JsonObject{{"run", intArray({run.front(), run.back()})}}));
                        run.clear();
                    }
                }
            }
        }
    }
    for (int i = 0; i < n; ++i) {
        const Range r = voices[static_cast<std::size_t>(i)].range;
        for (const auto& note : notesOf(i))
            if (note.pitch < r.lo || note.pitch > r.hi)
                add("vl.range", {i}, note.tick, std::string(note.pitch < r.lo ? "below" : "above"));
    }
    const std::vector<Chord> chords = mergedSpans(doc.chords);
    if (doc.key && !chords.empty()) {
        const int tonic = doc.key->tonic;
        const std::string mode = doc.key->mode;
        const int lt = (tonic + 11) % 12;
        const int third = (tonic + (mode == "major" ? 4 : 3)) % 12;
        auto bass = [&](const Chord& c) -> int {
            const NoteEv* x = sounding(notesOf(n - 1), c.tick);
            return x ? x->pitch % 12 : -1;
        };
        for (std::size_t k = 0; k + 1 < chords.size(); ++k) {
            const Chord& a = chords[k];
            const Chord& b = chords[k + 1];
            const int tc = b.tick;
            if (a.tick + a.dur != tc || !(known(a, mode) && known(b, mode))) continue;
            for (int i = 0; i < n; ++i) {
                const NoteEv* lastp = nullptr;
                for (const auto& x : notesOf(i))
                    if (a.tick <= x.tick && x.tick < tc) lastp = &x;
                if (!lastp) continue;
                const NoteEv& last = *lastp;
                const int p = last.pitch;
                if (isDominant(a.roman) && !isDominant(b.roman) && p % 12 == lt) {
                    const int r = resolution(notesOf(i), last, tc);
                    if (r != RES_REST && r != p + 1 && !(0 < i && i < n - 1 && (b.roman == "I" || b.roman == "i") && r == p - 4))
                        add("vl.unresolved_leading_tone", {i}, last.tick);
                }
                const int sv = a.seventh_pc;
                if (sv >= 0 && !hasPc(b.pcs, sv) && p % 12 == sv) {
                    const int r = resolution(notesOf(i), last, tc);
                    const bool rising = a.roman == "V7" && bass(a) == (tonic + 2) % 12 && (b.roman == "I" || b.roman == "i") &&
                                        bass(b) == third && (r == p + 1 || r == p + 2) && r % 12 == (tonic + 7) % 12;
                    if (r != RES_REST && r != p - 1 && r != p - 2 && !rising) add("vl.unresolved_seventh", {i}, last.tick);
                }
            }
        }
        for (int tf : doc.phrase_ends) {
            const Chord* fin = nullptr;
            const Chord* pen = nullptr;
            for (const auto& c : chords)
                if (c.tick == tf) {
                    fin = &c;
                    break;
                }
            for (const auto& c : chords)
                if (c.tick + c.dur == tf) {
                    pen = &c;
                    break;
                }
            if (!fin || !pen || !(known(*fin, mode) && known(*pen, mode))) continue;
            const bool rp0 = bass(*pen) == pen->root_pc, rp1 = bass(*fin) == fin->root_pc;
            const NoteEv* top = nullptr;
            bool own = false;
            for (const auto& x : notesOf(0))
                if (tf <= x.tick && x.tick < tf + fin->dur) {
                    top = &x;
                    own = true;
                }
            if (!own) top = sounding(notesOf(0), tf - 1);
            if (top && !own && top->tick < pen->tick) top = nullptr;
            const std::string pr = pen->roman, fr = fin->roman;
            const bool authentic = hasPc(pen->pcs, bass(*pen)) && (fr == "I" || fr == "i");
            std::string sub;
            std::vector<std::string> reasons;
            std::optional<std::string> none;
            if (authentic && (pr == "V" || pr == "V7") && rp0 && rp1 && top && top->pitch % 12 == tonic) {
                sub = "PAC";
            } else if (authentic && (pr == "V" || pr == "V7" || pr == "viio" || pr == "viio7")) {
                sub = "IAC";
                if (!(rp0 && rp1)) reasons.push_back("inversion");
                if (!top) reasons.push_back("no_top");
                else if (top->pitch % 12 != tonic) reasons.push_back("soprano_not_tonic");
                if (pr == "viio" || pr == "viio7") reasons.push_back("leading_tone_chord");
                std::sort(reasons.begin(), reasons.end());
            } else if ((pr == "V" || pr == "V7") && (fr == "vi" || fr == "VI")) {
                sub = "DC";
            } else if ((pr == "IV" || pr == "iv") && (fr == "I" || fr == "i")) {
                sub = "PC";
            } else if (fr == "V" && rp1) {
                sub = "HC";
            } else {
                sub = "none";
                none = fr == "V7" ? "v7_final" : fr == "V" ? "inverted_v_final"
                       : ((pr == "V" || pr == "V7") && (fr == "IV" || fr == "iv")) ? "v_to_iv" : "other";
            }
            add("cad.type", {0, n - 1}, tf, sub, cadEvidence(reasons, none));
        }
    }
    std::stable_sort(out.begin(), out.end(), [](const Finding& a, const Finding& b) {
        return std::tie(a.tick, a.rule, a.voices) < std::tie(b.tick, b.rule, b.voices);
    });
    return out;
}

// ---------------------------------------------------------------- grid search generator

using State = std::vector<int>;  // one pitch (or NP) per voice; empty = not set
using States = std::vector<State>;
using Events = std::set<std::string>;
using Pred = std::function<bool(const States&)>;

std::string ev3(const char* name, int i, int j) { return std::string(name) + "," + std::to_string(i) + "," + std::to_string(j); }
std::string ev2(const char* name, int v) { return std::string(name) + "," + std::to_string(v); }
std::string evHo(const std::string& sub) { return "ho," + sub; }

struct Slot {
    int start, len;
    Chord chord;
};

struct Passage {
    std::string texture;
    Key key;
    int bars = 4;
    std::vector<std::string> voices, profiles;
    int Q = 16;
    std::vector<Slot> slots;
    std::vector<std::string> pattern;  // per voice, one of o/h/r per quarter
    std::vector<int> phrase_ends;
    States states;
    std::optional<std::string> progression, rhythm;

    Passage(std::string tex, Key k, int b) : texture(std::move(tex)), key(std::move(k)), bars(b) {
        for (const auto& [v, p] : textureVoices(texture)) {
            voices.push_back(v);
            profiles.push_back(p);
        }
        Q = bars * 4;
    }
    const Slot* slotAt(int q) const {
        for (const auto& s : slots)
            if (s.start <= q && q < s.start + s.len) return &s;
        return nullptr;
    }
    std::vector<std::vector<NoteEv>> notes() const {
        std::vector<std::vector<NoteEv>> out;
        for (std::size_t v = 0; v < voices.size(); ++v) {
            std::vector<NoteEv> ns;
            for (int q = 0; q < Q; ++q) {
                const int p = states[static_cast<std::size_t>(q)][v];
                const char mark = pattern[v][static_cast<std::size_t>(q)];
                if (p == NP) continue;
                if (mark == 'o' || ns.empty() || ns.back().tick + ns.back().dur != q * PPQ)
                    ns.push_back({q * PPQ, PPQ, p});
                else
                    ns.back().dur += PPQ;
            }
            out.push_back(std::move(ns));
        }
        return out;
    }
};

using VQ = std::pair<int, int>;  // (voice, q) or (i, j)

struct Plant {
    std::string kase, rule;
    bool positive = false;
    std::optional<std::string> hn, reading;
    int q2 = 0;
    std::optional<VQ> pair;
    std::optional<int> voice;
    std::map<int, Events> events;
    std::map<int, Pred> pred;
    std::map<VQ, char> pattern;
    std::map<int, std::pair<std::string, std::string>> chords;
    std::map<int, std::map<VQ, Range>> spans;
    std::map<VQ, Range> extend;
    std::map<int, int> leap;
    std::function<std::vector<Finding>(const Passage&)> expect;
    JsonObject params;
};

std::vector<int> scalePitches(const Key& key, int lo, int hi, const std::string& mode = "") {
    const auto& sc = scaleOf(mode.empty() ? key.mode : mode);
    std::set<int> pcs;
    for (int d : sc) pcs.insert((key.tonic + d) % 12);
    std::vector<int> out;
    for (int p = lo; p <= hi; ++p)
        if (pcs.count(pmod(p, 12))) out.push_back(p);
    return out;
}

Events stepEvents(const Passage& ps, int q, const States& states, const State& cur) {
    const int n = static_cast<int>(ps.voices.size());
    const State* prev = q ? &states[static_cast<std::size_t>(q - 1)] : nullptr;
    std::vector<bool> onset(static_cast<std::size_t>(n));
    for (int v = 0; v < n; ++v) onset[v] = ps.pattern[v][q] == 'o' && cur[v] != NP;
    Events ev;
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            if (cur[i] == NP || cur[j] == NP || !(onset[i] || onset[j])) continue;
            const int h2 = cur[i] - cur[j];
            if (j == i + 1) {
                if (h2 < 0) ev.insert(ev3("inv", i, j));
                if (h2 == 0) ev.insert(ev3("uni", i, j));
                if (j != n - 1 && std::abs(h2) > 12) ev.insert(ev3("wide", i, j));
            }
            if (!prev || (*prev)[i] == NP || (*prev)[j] == NP) continue;
            const int du = cur[i] - (*prev)[i], dl = cur[j] - (*prev)[j];
            const int c1 = std::abs((*prev)[i] - (*prev)[j]) % 12, c2 = std::abs(h2) % 12;
            const bool shift = pmod(du, 12) == 0 && pmod(dl, 12) == 0;
            if (du * dl > 0 && c1 == 7 && c2 == 7 && !shift) ev.insert(ev3("pf", i, j));
            if (du * dl > 0 && c1 == 0 && c2 == 0 && !shift) ev.insert(ev3("po", i, j));
            if (i == 0 && j == n - 1 && du * dl > 0 && (c2 == 0 || c2 == 7) && c1 != c2 && std::abs(du) >= 3 && std::abs(dl) >= 3)
                ev.insert(evHo(c2 == 0 ? "octave" : "fifth"));
        }
    }
    for (int v = 0; v < n; ++v) {
        const Range r = profileRange(ps.profiles[v]);
        if (onset[v] && !(r.lo <= cur[v] && cur[v] <= r.hi)) ev.insert(ev2("range", v));
    }
    for (int qb : {q, q - 1}) {
        const Slot* s = qb > 0 ? ps.slotAt(qb) : nullptr;
        if (!s || s->start != qb || qb - 1 < 0) continue;
        const Slot* pa = ps.slotAt(qb - 1);
        const Chord& a = pa->chord;
        const Chord& b = s->chord;
        const State& pRow = states[static_cast<std::size_t>(qb - 1)];
        const State& rowB = qb == q ? cur : states[static_cast<std::size_t>(qb)];
        const int tonic = ps.key.tonic;
        const int lt = (tonic + 11) % 12;
        const int third = (tonic + (ps.key.mode == "major" ? 4 : 3)) % 12;
        const int bassA = pa->start < q ? states[static_cast<std::size_t>(pa->start)][n - 1] : cur[n - 1];
        const bool risingChords = a.roman == "V7" && bassA != NP && bassA % 12 == (tonic + 2) % 12 &&
                                  (b.roman == "I" || b.roman == "i") && rowB[n - 1] != NP && rowB[n - 1] % 12 == third;
        for (int v = 0; v < n; ++v) {
            const int p = pRow.empty() ? NP : pRow[v];
            if (p == NP) continue;
            int r;  // NP stands for None
            if (qb == q) {
                const int c = cur[v];
                if (c == NP) continue;
                if (c == p) {
                    const char nxt = q + 1 < ps.Q ? ps.pattern[v][q + 1] : 'r';
                    if (nxt == 'r' || nxt == 'o') continue;
                    r = NP;
                } else {
                    r = c;
                }
            } else {
                if ((*prev)[v] != p || ps.pattern[v][q] != 'o') continue;
                r = cur[v] == p ? NP : cur[v];
                if (cur[v] == NP) continue;
            }
            if (isDominant(a.roman) && !isDominant(b.roman) && p % 12 == lt) {
                if (!(r == p + 1 || (0 < v && v < n - 1 && (b.roman == "I" || b.roman == "i") && r == p - 4)))
                    ev.insert(ev2("lt", v));
            }
            const int sp = a.seventh_pc;
            const bool rising = risingChords && r != NP && (r == p + 1 || r == p + 2) && r % 12 == (tonic + 7) % 12;
            if (sp >= 0 && !hasPc(b.pcs, sp) && p % 12 == sp && r != p - 1 && r != p - 2 && !rising) ev.insert(ev2("s7", v));
        }
    }
    return ev;
}

using Part = std::vector<std::pair<int, int>>;  // (voice, pitch|NP) in voice order

std::vector<Part> voicings(const Passage& ps, const Chord& chd, int q, const Plant& plant) {
    thread_local std::unordered_map<std::string, std::vector<Part>> cache;
    const int n = static_cast<int>(ps.voices.size());
    std::vector<int> idx;
    for (int v = ps.texture == "chorale" ? 0 : 1; v < n; ++v) idx.push_back(v);
    const int m = static_cast<int>(idx.size());
    std::vector<Range> ranges;
    for (int v : idx) {
        auto it = plant.extend.find({v, q});
        ranges.push_back(it != plant.extend.end() ? it->second : profileRange(ps.profiles[v]));
    }
    std::vector<Range> spans;
    auto sq = plant.spans.find(q);
    for (int k = 0; k + 1 < m; ++k) {
        const int i = idx[k], j = idx[k + 1];
        Range def = j != n - 1 ? Range{1, 12} : Range{1, 36};
        if (sq != plant.spans.end()) {
            auto it = sq->second.find({i, j});
            if (it != sq->second.end()) def = it->second;
        }
        spans.push_back(def);
    }
    std::set<int> req;
    if (chd.pcs.size() == 3) req.insert(chd.pcs.begin(), chd.pcs.end());
    else req = {chd.pcs[0], chd.pcs[1], chd.pcs[3]};
    std::vector<bool> resting;
    for (int v : idx) resting.push_back(ps.pattern[v][q] == 'r');
    std::string ck = ps.texture + "|";
    for (int pc : chd.pcs) ck += std::to_string(pc) + ",";
    ck += "|" + std::to_string(chd.bass_pc) + "|";
    for (auto r : ranges) ck += std::to_string(r.lo) + ":" + std::to_string(r.hi) + ",";
    ck += "|";
    for (auto r : spans) ck += std::to_string(r.lo) + ":" + std::to_string(r.hi) + ",";
    ck += "|";
    for (bool b : resting) ck += b ? '1' : '0';
    auto hit = cache.find(ck);
    if (hit != cache.end()) return hit->second;
    std::vector<Part> out;
    std::vector<int> acc;  // pitches of idx[k+1:], acc[0] the voice just below
    std::function<void(int)> rec = [&](int k) {
        if (k < 0) {
            std::set<int> have;
            for (int p : acc)
                if (p != NP) have.insert(pmod(p, 12));
            if (std::includes(have.begin(), have.end(), req.begin(), req.end())) {
                Part part;
                for (int x = 0; x < m; ++x) part.push_back({idx[x], acc[x]});
                out.push_back(std::move(part));
            }
            return;
        }
        if (resting[k]) {
            acc.insert(acc.begin(), NP);
            rec(k - 1);
            acc.erase(acc.begin());
            return;
        }
        const Range r = ranges[k];
        const int below = acc.empty() ? NP : acc.front();
        for (int p = r.lo; p <= r.hi; ++p) {
            if (k == m - 1 && pmod(p, 12) != chd.bass_pc) continue;
            if (k < m - 1 && !hasPc(chd.pcs, pmod(p, 12))) continue;
            if (below != NP && !(spans[k].lo <= p - below && p - below <= spans[k].hi)) continue;
            acc.insert(acc.begin(), p);
            rec(k - 1);
            acc.erase(acc.begin());
        }
    };
    rec(m - 1);
    cache.emplace(ck, out);
    return out;
}

int partGet(const Part& part, int v) {  // dict.get(v) -> None when absent
    for (const auto& [x, p] : part)
        if (x == v) return p;
    return NP;
}
bool partHas(const Part& part, int v) {
    for (const auto& kv : part)
        if (kv.first == v) return true;
    return false;
}

template <class T>
std::vector<T> shuffled(RandomStream& rng, std::vector<T> items) {
    for (std::size_t i = items.size(); i-- > 1;) {
        const std::size_t j = static_cast<std::size_t>(rng.below(i + 1));
        std::swap(items[i], items[j]);
    }
    return items;
}

template <class T>
T pick(RandomStream& rng, const std::vector<T>& items) {
    if (items.empty()) throw std::logic_error("pick from an empty list");
    return items[static_cast<std::size_t>(rng.below(items.size()))];
}

std::vector<State> candidates(const Passage& ps, int q, const States& states, const Plant& plant, RandomStream& rng) {
    const int n = static_cast<int>(ps.voices.size());
    const State* prev = q ? &states[static_cast<std::size_t>(q - 1)] : nullptr;
    const Slot* s = ps.slotAt(q);
    std::vector<Part> parts{Part{}};
    if (s && s->start == q) parts = voicings(ps, s->chord, q, plant);
    std::vector<int> freeV;
    for (int v = 0; v < n; ++v)
        if (ps.pattern[v][q] == 'o' && !(!parts.empty() && partHas(parts[0], v))) freeV.push_back(v);
    std::vector<std::vector<int>> options;
    for (int v : freeV) {
        auto it = plant.extend.find({v, q});
        const Range r = it != plant.extend.end() ? it->second : profileRange(ps.profiles[v]);
        if (!s) {
            options.push_back(scalePitches(ps.key, r.lo, r.hi));
        } else {
            std::vector<int> o;
            for (int p = r.lo; p <= r.hi; ++p)
                if (hasPc(s->chord.pcs, pmod(p, 12))) o.push_back(p);
            options.push_back(std::move(o));
        }
    }
    std::vector<std::vector<int>> combos{{}};
    for (const auto& opts : options) {
        std::vector<std::vector<int>> next;
        next.reserve(combos.size() * opts.size());
        for (const auto& c : combos)
            for (int p : opts) {
                auto x = c;
                x.push_back(p);
                next.push_back(std::move(x));
            }
        combos = std::move(next);
    }
    std::vector<State> out;
    for (const auto& part : parts) {
        bool skip = false;
        for (const auto& [v, p] : part)
            if (ps.pattern[v][q] == 'h' && (!prev || p != (*prev)[v])) {
                skip = true;
                break;
            }
        if (skip) continue;
        for (const auto& combo : combos) {
            State t;
            for (int v = 0; v < n; ++v) {
                const char mark = ps.pattern[v][q];
                if (partHas(part, v)) t.push_back(partGet(part, v));
                else if (mark == 'r') t.push_back(NP);
                else if (mark == 'h') t.push_back(prev ? (*prev)[v] : NP);
                else {
                    const auto pos = std::find(freeV.begin(), freeV.end(), v) - freeV.begin();
                    t.push_back(combo[static_cast<std::size_t>(pos)]);
                }
            }
            out.push_back(std::move(t));
        }
    }
    return shuffled(rng, std::move(out));
}

int lastPitch(const States& states, int q, int v) {
    for (int k = q - 1; k >= 0; --k)
        if (states[static_cast<std::size_t>(k)][v] != NP) return states[static_cast<std::size_t>(k)][v];
    return NP;
}

bool search(Passage& ps, const Plant& plant, RandomStream& rng, int budget = 4000) {
    const int n = static_cast<int>(ps.voices.size());
    States states(static_cast<std::size_t>(ps.Q));
    int count = 0;
    static const Events kEmpty;
    auto ok = [&](int q, const State& cand) {
        for (int v = 0; v < n; ++v) {
            if (ps.pattern[v][q] == 'o' && cand[v] != NP) {
                const int lp = lastPitch(states, q, v);
                auto it = plant.leap.find(q);
                const int limit = it != plant.leap.end() ? it->second : (v == n - 1 ? 12 : 7);
                if (lp != NP && std::abs(cand[v] - lp) > limit) return false;
            }
        }
        auto ev = plant.events.find(q);
        if (stepEvents(ps, q, states, cand) != (ev != plant.events.end() ? ev->second : kEmpty)) return false;
        states[static_cast<std::size_t>(q)] = cand;
        auto pr = plant.pred.find(q);
        const bool good = pr != plant.pred.end() ? pr->second(states) : true;
        states[static_cast<std::size_t>(q)].clear();
        return good;
    };
    std::function<bool(int)> rec = [&](int q) -> bool {
        if (q == ps.Q) return true;
        for (const auto& cand : candidates(ps, q, states, plant, rng)) {
            if (++count > budget) return false;
            if (!ok(q, cand)) continue;
            states[static_cast<std::size_t>(q)] = cand;
            if (rec(q + 1)) return true;
            states[static_cast<std::size_t>(q)].clear();
        }
        return false;
    };
    if (rec(0)) {
        ps.states = states;
        return true;
    }
    return false;
}

// ---------------------------------------------------------------- textures, rhythms and plants

std::vector<std::string> progressionRomans(const std::string& name) {
    static const std::map<std::string, std::vector<std::string>> p = {
        {"t1", {"I", "IV", "V", "I", "vi", "ii", "V", "I"}},
        {"t2", {"I", "vi", "ii", "V", "I", "IV", "V", "I"}},
        {"t3", {"I", "V", "vi", "IV", "I", "ii", "V", "I"}},
        {"t4", {"I", "IV", "ii", "V", "I", "vi", "IV", "V"}}};
    return p.at(name);
}

Passage basePassage(const std::string& texture, const Key& key, RandomStream& rng, bool cadence) {
    Passage ps(texture, key, 4);
    const int n = static_cast<int>(ps.voices.size());
    if (texture == "two_voice") {
        ps.rhythm = pick(rng, std::vector<std::string>{"r4q", "rq_h", "rh_q"});
        const std::string upper = (*ps.rhythm == "r4q" || *ps.rhythm == "rq_h") ? "o" : "oh";
        const std::string lower = (*ps.rhythm == "r4q" || *ps.rhythm == "rh_q") ? "o" : "oh";
        std::string u, l;
        for (int k = 0; k < 16; ++k) {
            u += upper;
            l += lower;
        }
        ps.pattern = {u.substr(0, 16), l.substr(0, 16)};
        return ps;
    }
    ps.progression = pick(rng, std::vector<std::string>{"t1", "t2", "t3", "t4"});
    const auto romans = progressionRomans(*ps.progression);
    if (cadence) {
        for (int k = 0; k < 6; ++k) ps.slots.push_back({2 * k, 2, chord(key, romans[static_cast<std::size_t>(k)])});
        ps.slots.push_back({12, 4, chord(key, "I")});
        ps.phrase_ends = {12 * PPQ};
    } else {
        for (int k = 0; k < 8; ++k) ps.slots.push_back({2 * k, 2, chord(key, romans[static_cast<std::size_t>(k)])});
    }
    std::set<int> starts;
    for (const auto& s : ps.slots) starts.insert(s.start);
    for (int v = 0; v < n; ++v) {
        const bool melody = texture == "pop" && v == 0;
        std::string row;
        for (int q = 0; q < 16; ++q) row += ((melody && !(cadence && q > 12)) || starts.count(q)) ? 'o' : 'h';
        ps.pattern.push_back(row);
    }
    return ps;
}

void setChords(Passage& ps, const Plant& plant) {
    for (const auto& [k, rb] : plant.chords) ps.slots[static_cast<std::size_t>(k)].chord = chord(ps.key, rb.first, rb.second);
}

int onsetQ(const Passage& ps, int v, int q) {
    while (ps.pattern[v][q] != 'o') --q;
    return q;
}

std::vector<VQ> pairsFor(const Passage& ps, const std::string& kind) {
    const int n = static_cast<int>(ps.voices.size());
    std::vector<VQ> out;
    if (ps.texture == "pop" && kind == "any") return {{0, n - 1}};
    if (kind == "any") {
        for (int i = 0; i < n; ++i)
            for (int j = i + 1; j < n; ++j) out.push_back({i, j});
    } else if (kind == "adjacent") {
        for (int i = 0; i + 1 < n; ++i) out.push_back({i, i + 1});
    } else if (kind == "upper_adjacent") {
        for (int i = 0; i < n - 2; ++i) out.push_back({i, i + 1});
    } else if (kind == "inner") {
        for (int i = 0; i < n; ++i)
            for (int j = i + 1; j < n; ++j)
                if (!(i == 0 && j == n - 1)) out.push_back({i, j});
    } else {
        throw std::logic_error(kind);
    }
    return out;
}

int cls(int h) { return std::abs(h) % 12; }

std::vector<int> boundsInKey(const std::string& profile, const Key& key) {
    std::set<int> pcs;
    for (int d : scaleOf(key.mode)) pcs.insert((key.tonic + d) % 12);
    const Range r = profileRange(profile);
    std::vector<int> out;
    for (int b : {r.lo, r.hi})
        if (pcs.count(b % 12)) out.push_back(b);
    return out;
}

struct CaseDef {
    std::string rule;
    bool positive;
    std::optional<std::string> hn, reading;
};

// CASES in validity.py insertion order
const std::vector<std::pair<std::string, CaseDef>>& casesList() {
    static const std::vector<std::pair<std::string, CaseDef>> c = [] {
        std::vector<std::pair<std::string, CaseDef>> v;
        auto pos = [&](const char* k, const char* r) { v.push_back({k, {r, true, std::nullopt, std::nullopt}}); };
        auto neg = [&](const char* k, const char* r, std::optional<std::string> reading = std::nullopt) {
            v.push_back({k, {r, false, std::string(k), std::move(reading)}});
        };
        pos("pf.step", "vl.parallel_fifths");
        pos("pf.leap", "vl.parallel_fifths");
        pos("pf.compound", "vl.parallel_fifths");
        pos("pf.crossed", "vl.parallel_fifths");
        neg("hn.octave_shift_fifth", "vl.parallel_fifths");
        neg("hn.contrary_fifths", "vl.parallel_fifths", std::string("consecutive"));
        neg("hn.fifth_to_twelfth_contrary", "vl.parallel_fifths", std::string("consecutive"));
        neg("hn.fifths_across_rest", "vl.parallel_fifths", std::string("rest_bridged"));
        neg("hn.oblique_fifth", "vl.parallel_fifths");
        neg("hn.unequal_fifths", "vl.parallel_fifths");
        pos("po.octave", "vl.parallel_octaves_unisons");
        pos("po.unison_octave", "vl.parallel_octaves_unisons");
        pos("po.double", "vl.parallel_octaves_unisons");
        neg("hn.static_doubled_octave", "vl.parallel_octaves_unisons");
        neg("hn.contrary_octaves", "vl.parallel_octaves_unisons", std::string("consecutive"));
        neg("hn.octaves_across_rest", "vl.parallel_octaves_unisons", std::string("rest_bridged"));
        pos("ho.octave", "vl.hidden_outer");
        pos("ho.fifth", "vl.hidden_outer");
        neg("hn.hidden_upper_step", "vl.hidden_outer");
        neg("hn.hidden_lower_step", "vl.hidden_outer", std::string("upper_step"));
        neg("hn.hidden_inner", "vl.hidden_outer");
        pos("vc.two", "vl.voice_crossing");
        pos("vc.long", "vl.voice_crossing");
        neg("hn.crossing_one_onset", "vl.voice_crossing", std::string("strict"));
        neg("hn.adjacent_unison", "vl.voice_crossing");
        neg("hn.voice_overlap", "vl.voice_crossing");
        pos("sp.one", "vl.spacing_upper");
        pos("sp.run", "vl.spacing_upper");
        neg("hn.spacing_exact_octave", "vl.spacing_upper");
        neg("hn.spacing_bass_pair", "vl.spacing_upper");
        pos("rg.above", "vl.range");
        pos("rg.below", "vl.range");
        neg("hn.range_on_bound", "vl.range");
        pos("lt.top", "vl.unresolved_leading_tone");
        pos("lt.inner", "vl.unresolved_leading_tone");
        pos("lt.inner_down_not_i", "vl.unresolved_leading_tone");
        neg("hn.lt_line_ends", "vl.unresolved_leading_tone");
        neg("hn.inner_lt_descends", "vl.unresolved_leading_tone");
        neg("hn.lt_held_dominant", "vl.unresolved_leading_tone");
        neg("hn.lt_non_dominant", "vl.unresolved_leading_tone");
        pos("s7.up", "vl.unresolved_seventh");
        pos("s7.leap", "vl.unresolved_seventh");
        neg("hn.seventh_held_chord_tone", "vl.unresolved_seventh");
        neg("hn.seventh_resolved", "vl.unresolved_seventh");
        neg("hn.seventh_rising_43", "vl.unresolved_seventh");
        pos("cd.pac", "cad.type");
        pos("cd.pac_appoggiatura", "cad.type");
        pos("cd.iac_top", "cad.type");
        pos("cd.iac_inv", "cad.type");
        pos("cd.iac_vii", "cad.type");
        pos("cd.hc", "cad.type");
        pos("cd.pc", "cad.type");
        pos("cd.dc", "cad.type");
        neg("hn.cadence_v7_end", "cad.type", std::string("hc_v7"));
        neg("hn.cadence_v_inverted_end", "cad.type");
        neg("hn.cadence_v_departure", "cad.type", std::string("dc_broad"));
        neg("hn.cadence_midphrase", "cad.type");
        return v;
    }();
    return c;
}

const CaseDef& caseDef(const std::string& k) {
    for (const auto& [name, d] : casesList())
        if (name == k) return d;
    throw std::logic_error("unknown case " + k);
}

std::vector<std::string> caseTextures(const std::string& c) {
    const std::string rule = caseDef(c).rule;
    std::vector<std::string> t = {"two_voice", "chorale", "pop"};
    for (const char* x : {"pf.compound", "po.unison_octave", "vc.two", "vc.long", "hn.crossing_one_onset",
                          "hn.adjacent_unison", "hn.voice_overlap"})
        if (c == x) t = {"two_voice", "chorale"};
    if (c == "vc.long") t = {"chorale"};
    if (rule == "vl.unresolved_leading_tone" || rule == "cad.type" || rule == "vl.spacing_upper" || c == "hn.hidden_inner")
        t = {"chorale", "pop"};
    if (c == "hn.lt_line_ends") t = {"pop"};
    if (c == "pf.crossed") t = {"chorale"};
    if (c == "hn.octave_shift_fifth") t = {"two_voice"};
    if (c == "hn.static_doubled_octave") t = {"two_voice", "chorale"};
    if (rule == "vl.unresolved_seventh") t = {"chorale"};
    return t;
}

bool endsWith(const std::string& s, const std::string& t) { return s.size() >= t.size() && s.compare(s.size() - t.size(), t.size(), t) == 0; }
bool startsWith(const std::string& s, const std::string& t) { return s.compare(0, t.size(), t) == 0; }

std::vector<int> plantPositions(const std::string& kase, const std::string& texture) {
    std::vector<int> out;
    if (texture == "two_voice") {
        const int lo = endsWith(kase, "across_rest") ? 2 : 1;
        int hi = 15;
        if (kase == "vc.two" || kase == "hn.adjacent_unison" || kase == "hn.voice_overlap") hi = 13;
        if (kase == "hn.crossing_one_onset" || kase == "vc.long") hi = 12;
        for (int q = lo; q <= hi; ++q) out.push_back(q);
        return out;
    }
    if (kase == "hn.oblique_fifth") {
        for (int q = 1; q < 16; q += 2) out.push_back(q);
        return out;
    }
    int lo = 2, hi = 14;
    const std::string rule = caseDef(kase).rule;
    if (rule == "vl.unresolved_leading_tone" || rule == "vl.unresolved_seventh") lo = 4;
    if (kase == "vc.two" || kase == "hn.adjacent_unison" || kase == "sp.run") hi = 12;
    if (kase == "vc.long" || kase == "hn.lt_line_ends") hi = kase == "vc.long" ? 10 : 12;
    for (int q = lo; q <= hi; q += 2) out.push_back(q);
    return out;
}

struct Motion {
    int h1, h2, du, dl;
};
std::optional<Motion> motion(int ai, int aj, int bi, int bj) {
    if (ai == NP || aj == NP || bi == NP || bj == NP) return std::nullopt;
    return Motion{ai - aj, bi - bj, bi - ai, bj - aj};
}

using MotionTest = std::function<bool(const Motion&)>;

std::function<bool(int, int, int, int)> fifthLike(MotionTest test) {
    return [test](int ai, int aj, int bi, int bj) {
        auto m = motion(ai, aj, bi, bj);
        return m.has_value() && test(*m);
    };
}

Plant makePlant(const std::string& kase, Passage& ps, RandomStream& rng) {
    const int n = static_cast<int>(ps.voices.size());
    const int step = ps.texture == "two_voice" ? 1 : 2;
    const int q2 = pick(rng, plantPositions(kase, ps.texture));
    const CaseDef& def = caseDef(kase);
    const std::string rule = def.rule;
    Plant pl;
    pl.kase = kase;
    pl.rule = rule;
    pl.positive = def.positive;
    pl.hn = def.hn;
    pl.reading = def.reading;
    pl.q2 = q2;
    auto pairExpect = [&pl, rule, q2](int i, int j) {
        pl.expect = [rule, q2, i, j](const Passage& p) {
            return std::vector<Finding>{mk(rule, {p.voices[i], p.voices[j]}, {i, j}, q2 * PPQ)};
        };
    };
    auto pairCase = [&](const std::string& kind, std::function<bool(int, int, int, int)> check, const char* evName = nullptr) {
        const VQ ij = pick(rng, pairsFor(ps, kind));
        const int i = ij.first, j = ij.second;
        pl.pair = ij;
        pl.pattern[{i, q2}] = 'o';
        pl.pattern[{j, q2}] = 'o';
        pl.pred[q2] = [check, q2, i, j](const States& st) {
            return check(st[q2 - 1][i], st[q2 - 1][j], st[q2][i], st[q2][j]);
        };
        if (evName) {
            pl.events[q2] = Events{ev3(evName, i, j)};
            pairExpect(i, j);
        }
    };

    if (kase == "pf.step") {
        pairCase("any", fifthLike([](const Motion& m) { return cls(m.h1) == 7 && cls(m.h2) == 7 && m.du == m.dl && std::abs(m.du) <= 2; }), "pf");
    } else if (kase == "pf.leap") {
        pairCase("any", fifthLike([](const Motion& m) {
                     return cls(m.h1) == 7 && cls(m.h2) == 7 && m.du == m.dl && 3 <= std::abs(m.du) && std::abs(m.du) <= 5;
                 }), "pf");
    } else if (kase == "pf.compound") {
        pl.leap[q2] = 14;
        pairCase("any", fifthLike([](const Motion& m) {
                     return cls(m.h1) == 7 && cls(m.h2) == 7 && std::abs(m.h1) != std::abs(m.h2) && m.du * m.dl > 0;
                 }), "pf");
    } else if (kase == "hn.contrary_fifths") {
        pl.leap[q2] = 12;
        pairCase("any", fifthLike([](const Motion& m) {
            return cls(m.h1) == 7 && cls(m.h2) == 7 && std::abs(m.h1) > std::abs(m.h2) && m.du * m.dl < 0;
        }));
    } else if (kase == "hn.fifth_to_twelfth_contrary") {
        pl.leap[q2] = 12;
        pairCase("any", fifthLike([](const Motion& m) {
            return cls(m.h1) == 7 && cls(m.h2) == 7 && std::abs(m.h1) < std::abs(m.h2) && m.du * m.dl < 0;
        }));
    } else if (kase == "pf.crossed") {
        auto crossed = fifthLike([](const Motion& m) { return m.h1 > 0 && m.h2 < 0 && cls(m.h1) == 7 && cls(m.h2) == 7 && m.du * m.dl > 0; });
        const int k = q2 / 2;
        struct Opt {
            VQ pair;
            std::string r1, r2;
        };
        std::vector<Opt> options;
        const std::vector<std::string> six = {"I", "ii", "iii", "IV", "V", "vi"};
        for (const auto& pair : pairsFor(ps, "upper_adjacent"))
            for (const auto& r1 : six)
                for (const auto& r2 : six)
                    if (r1 != r2) options.push_back({pair, r1, r2});
        int i = 0, j = 0;
        std::string r1, r2;
        for (const auto& o : shuffled(rng, options)) {  // the chord pair is drawn among those the ranges allow
            i = o.pair.first;
            j = o.pair.second;
            r1 = o.r1;
            r2 = o.r2;
            pl.spans[q2] = {{{i, j}, Range{-19, -1}}};
            const Chord c1 = chord(ps.key, r1), c2 = chord(ps.key, r2);
            bool found = false;
            const auto va = voicings(ps, c1, q2 - 2, pl);
            const auto vb = voicings(ps, c2, q2, pl);
            for (const auto& a : va) {
                for (const auto& b : vb)
                    if (crossed(partGet(a, i), partGet(a, j), partGet(b, i), partGet(b, j))) {
                        found = true;
                        break;
                    }
                if (found) break;
            }
            if (found) break;
        }
        pl.pair = VQ{i, j};
        pl.chords[k - 1] = {r1, "root"};
        pl.chords[k] = {r2, "root"};
        pl.params["chords"] = strArray({r1, r2});
        pl.pattern[{i, q2}] = 'o';
        pl.pattern[{j, q2}] = 'o';
        pl.leap[q2] = 19;
        pl.events[q2] = Events{ev3("pf", i, j), ev3("inv", i, j)};
        pl.pred[q2] = [crossed, q2, i, j](const States& st) { return crossed(st[q2 - 1][i], st[q2 - 1][j], st[q2][i], st[q2][j]); };
        pairExpect(i, j);
    } else if (kase == "hn.octave_shift_fifth") {
        pl.leap[q2] = 12;
        pairCase("any", fifthLike([](const Motion& m) { return cls(m.h1) == 7 && cls(m.h2) == 7 && m.du == m.dl && std::abs(m.du) == 12; }));
    } else if (kase == "hn.oblique_fifth") {
        pl.leap[q2] = 12;
        int i, j, mover, holder;
        if (ps.texture == "two_voice") {
            i = 0;
            j = 1;
            const VQ mh = pick(rng, std::vector<VQ>{{0, 1}, {1, 0}});
            mover = mh.first;
            holder = mh.second;
        } else {
            i = static_cast<int>(rng.below(static_cast<std::uint64_t>(n - 1)));
            j = n - 1;
            mover = j;
            holder = i;
        }
        pl.pair = VQ{i, j};
        pl.pattern[{mover, q2}] = 'o';
        pl.pattern[{holder, q2}] = 'h';
        pl.pred[q2] = [q2, i, j](const States& st) {
            auto m = motion(st[q2 - 1][i], st[q2 - 1][j], st[q2][i], st[q2][j]);
            return m && cls(m->h1) == 7 && cls(m->h2) == 7 && m->du * m->dl == 0 && std::abs(m->du + m->dl) == 12;
        };
    } else if (kase == "hn.unequal_fifths") {
        if (ps.texture != "two_voice") pl.chords[q2 / 2] = {"V7", ps.texture == "pop" ? "third" : "root"};
        pairCase("any", fifthLike([](const Motion& m) { return cls(m.h1) == 7 && cls(m.h2) == 6 && m.du * m.dl > 0; }));
    } else if (kase == "hn.fifths_across_rest" || kase == "hn.octaves_across_rest") {
        const int want = kase == "hn.fifths_across_rest" ? 7 : 0;
        const VQ ij = pick(rng, pairsFor(ps, "any"));
        const int i = ij.first, j = ij.second;
        pl.pair = ij;
        pl.pattern[{j, q2 - 2}] = 'o';
        pl.pattern[{j, q2 - 1}] = 'r';
        pl.pattern[{j, q2}] = 'o';
        pl.pattern[{i, q2 - 2}] = 'o';
        pl.pattern[{i, q2 - 1}] = 'h';
        pl.pattern[{i, q2}] = 'o';
        pl.pred[q2] = [q2, i, j, want](const States& st) {
            const State& a = st[q2 - 2];
            const State& b = st[q2];
            if (a[i] == NP || a[j] == NP || b[i] == NP || b[j] == NP) return false;
            const int du = b[i] - a[i], dl = b[j] - a[j];
            return cls(a[i] - a[j]) == want && cls(b[i] - b[j]) == want && a[i] != a[j] && du * dl > 0;
        };
    } else if (kase == "po.octave") {
        pairCase("any", fifthLike([](const Motion& m) {
                     return cls(m.h1) == 0 && cls(m.h2) == 0 && m.h1 == m.h2 && m.h2 != 0 && m.du == m.dl && m.du != 0;
                 }), "po");
    } else if (kase == "po.unison_octave") {
        const VQ ij = pick(rng, pairsFor(ps, "adjacent"));
        const int i = ij.first, j = ij.second;
        pl.pair = ij;
        const int qa = q2 - step;
        pl.spans[qa] = {{{i, j}, Range{0, 0}}};
        pl.events[qa] = Events{ev3("uni", i, j)};
        pl.pattern[{i, qa}] = 'o';
        pl.pattern[{j, qa}] = 'o';
        pl.pattern[{i, q2}] = 'o';
        pl.pattern[{j, q2}] = 'o';
        pl.pred[q2] = [q2, i, j](const States& st) {
            auto m = motion(st[q2 - 1][i], st[q2 - 1][j], st[q2][i], st[q2][j]);
            return m && m->h1 == 0 && std::abs(m->h2) == 12 && m->du * m->dl > 0;
        };
        pl.events[q2] = Events{ev3("po", i, j)};
        pl.leap[q2] = 14;
        pairExpect(i, j);
    } else if (kase == "po.double") {
        pl.leap[q2] = 14;
        pairCase("any", fifthLike([](const Motion& m) {
                     return cls(m.h1) == 0 && cls(m.h2) == 0 && std::abs(m.h1) != std::abs(m.h2) && m.h1 != 0 && m.du * m.dl > 0;
                 }), "po");
    } else if (kase == "hn.static_doubled_octave") {
        pairCase("any", fifthLike([](const Motion& m) { return cls(m.h1) == 0 && m.h1 != 0 && m.du == 0 && m.dl == 0; }));
    } else if (kase == "hn.contrary_octaves") {
        pl.leap[q2] = 12;
        pairCase("any", fifthLike([](const Motion& m) {
            return cls(m.h1) == 0 && cls(m.h2) == 0 && m.h1 != 0 && m.h2 != 0 && m.du * m.dl < 0;
        }));
    } else if (kase == "ho.octave" || kase == "ho.fifth" || kase == "hn.hidden_upper_step" || kase == "hn.hidden_lower_step" ||
               kase == "hn.hidden_inner") {
        const bool inner = kase == "hn.hidden_inner";
        int i, j;
        if (!inner) {
            i = 0;
            j = n - 1;
        } else {
            const VQ ij = pick(rng, pairsFor(ps, "inner"));
            i = ij.first;
            j = ij.second;
        }
        pl.pair = VQ{i, j};
        pl.pattern[{i, q2}] = 'o';
        pl.pattern[{j, q2}] = 'o';
        const int wanted = kase == "ho.fifth" ? 7 : kase == "ho.octave" ? 0 : pick(rng, std::vector<int>{0, 7});
        int su = 3, sl = 3;
        if (kase == "hn.hidden_upper_step") su = 1;
        if (kase == "hn.hidden_lower_step") sl = 1;
        pl.pred[q2] = [q2, i, j, wanted, su, sl](const States& st) {
            auto m = motion(st[q2 - 1][i], st[q2 - 1][j], st[q2][i], st[q2][j]);
            if (!m) return false;
            const bool okU = su == 3 ? std::abs(m->du) >= 3 : (1 <= std::abs(m->du) && std::abs(m->du) <= 2);
            const bool okL = sl == 3 ? std::abs(m->dl) >= 3 : (1 <= std::abs(m->dl) && std::abs(m->dl) <= 2);
            return m->du * m->dl > 0 && cls(m->h2) == wanted && cls(m->h1) != wanted && okU && okL;
        };
        pl.params["interval_class"] = Json(wanted);
        if (startsWith(kase, "ho.")) {
            const std::string sub = wanted == 0 ? "octave" : "fifth";
            pl.events[q2] = Events{evHo(sub)};
            pl.expect = [rule, q2, n, sub](const Passage& p) {
                return std::vector<Finding>{mk(rule, {p.voices[0], p.voices[n - 1]}, {0, n - 1}, q2 * PPQ, sub)};
            };
        }
    } else if (kase == "vc.two" || kase == "vc.long" || kase == "hn.crossing_one_onset" || kase == "hn.adjacent_unison") {
        const VQ ij = pick(rng, pairsFor(ps, "adjacent"));
        const int i = ij.first, j = ij.second;
        pl.pair = ij;
        const int length = kase == "vc.two" ? 2 : kase == "vc.long" ? 3 : kase == "hn.crossing_one_onset" ? 1 : 2;
        const char* ev = kase == "hn.adjacent_unison" ? "uni" : "inv";
        for (int k = 0; k < length; ++k) {
            const int q = q2 + k * step;
            pl.pattern[{i, q}] = 'o';
            pl.pattern[{j, q}] = 'o';
            pl.events[q] = Events{ev3(ev, i, j)};
            pl.spans[q] = {{{i, j}, std::string(ev) == "inv" ? Range{-7, -1} : Range{0, 0}}};
        }
        if (ps.texture == "two_voice")
            for (int q = q2 - 1; q < q2 + length + 1; ++q) {
                pl.pattern[{0, q}] = 'o';
                pl.pattern[{1, q}] = 'o';
            }
        if (startsWith(kase, "vc.")) {
            pl.expect = [rule, q2, i, j, length, step](const Passage& p) {
                return std::vector<Finding>{mk(rule, {p.voices[i], p.voices[j]}, {i, j}, q2 * PPQ, std::nullopt,
                                               Json(JsonObject{{"run", intArray({q2 * PPQ, (q2 + (length - 1) * step) * PPQ})}}))};
            };
        }
    } else if (kase == "hn.voice_overlap") {
        const VQ ij = pick(rng, pairsFor(ps, "adjacent"));
        const int i = ij.first, j = ij.second;
        pl.pair = ij;
        pl.pattern[{i, q2}] = 'o';
        pl.pattern[{j, q2}] = 'o';
        pl.pred[q2] = [q2, i, j](const States& st) {
            return st[q2 - 1][i] != NP && st[q2][j] != NP && st[q2][i] != NP && st[q2][j] > st[q2 - 1][i] && st[q2][i] > st[q2][j];
        };
    } else if (kase == "sp.one" || kase == "sp.run" || kase == "hn.spacing_exact_octave" || kase == "hn.spacing_bass_pair") {
        int i, j;
        if (kase == "hn.spacing_bass_pair") {
            i = n - 2;
            j = n - 1;
        } else {
            const VQ ij = pick(rng, pairsFor(ps, "upper_adjacent"));
            i = ij.first;
            j = ij.second;
        }
        pl.pair = VQ{i, j};
        const int length = kase == "sp.run" ? 2 : 1;
        for (int k = 0; k < length; ++k) {
            const int q = q2 + k * step;
            pl.pattern[{i, q}] = 'o';
            pl.pattern[{j, q}] = 'o';
            if (startsWith(kase, "sp.")) {
                pl.events[q] = Events{ev3("wide", i, j)};
                pl.spans[q] = {{{i, j}, Range{13, 16}}};
            } else if (kase == "hn.spacing_exact_octave") {
                pl.spans[q] = {{{i, j}, Range{12, 12}}};
                pl.pred[q] = [q, i, j](const States& st) { return st[q][i] != NP && st[q][j] != NP && st[q][i] - st[q][j] == 12; };
            } else {
                pl.spans[q] = {{{i, j}, Range{13, 24}}};
                pl.pred[q] = [q, i, j](const States& st) { return st[q][i] != NP && st[q][j] != NP && st[q][i] - st[q][j] > 12; };
            }
        }
        if (ps.texture == "pop" && i == 0 && startsWith(kase, "sp."))
            for (int k = 0; k < length; ++k) pl.pattern[{0, q2 + k * step + 1}] = 'h';
        if (startsWith(kase, "sp.")) {
            pl.expect = [rule, q2, i, j, length, step](const Passage& p) {
                return std::vector<Finding>{mk(rule, {p.voices[i], p.voices[j]}, {i, j}, q2 * PPQ, std::nullopt,
                                               Json(JsonObject{{"run", intArray({q2 * PPQ, (q2 + (length - 1) * step) * PPQ})}}))};
            };
        }
    } else if (kase == "rg.above" || kase == "rg.below" || kase == "hn.range_on_bound") {
        int v;
        if (kase == "hn.range_on_bound") {
            std::vector<int> us;
            for (int u = 0; u < n; ++u)
                if (!boundsInKey(ps.profiles[u], ps.key).empty()) us.push_back(u);
            v = pick(rng, us);
        } else {
            v = static_cast<int>(rng.below(static_cast<std::uint64_t>(n)));
        }
        pl.voice = v;
        const Range r = profileRange(ps.profiles[v]);
        pl.pattern[{v, q2}] = 'o';
        if (kase == "rg.above") {
            pl.extend[{v, q2}] = {r.hi + 1, r.hi + 3};
            pl.events[q2] = Events{ev2("range", v)};
        } else if (kase == "rg.below") {
            pl.extend[{v, q2}] = {r.lo - 3, r.lo - 1};
            pl.events[q2] = Events{ev2("range", v)};
        } else {
            const int bound = pick(rng, boundsInKey(ps.profiles[v], ps.key));
            if (!ps.slots.empty()) {
                std::vector<std::pair<std::string, std::string>> fits;
                for (const char* rr : {"I", "ii", "iii", "IV", "V", "vi"})
                    for (const char* b : {"root", "third", "fifth"}) {
                        bool ok;
                        if (v == n - 1) ok = chord(ps.key, rr, b).bass_pc == bound % 12;
                        else ok = std::string(b) == "root" && hasPc(chord(ps.key, rr).pcs, bound % 12);
                        if (ok) fits.push_back({rr, b});
                    }
                pl.chords[q2 / 2] = pick(rng, fits);
            }
            pl.extend[{v, q2}] = {bound, bound};
            pl.params["bound"] = Json(bound);
        }
        if (kase != "hn.range_on_bound") {
            const std::string sub = kase == "rg.above" ? "above" : "below";
            pl.expect = [rule, q2, v, sub](const Passage& p) {
                return std::vector<Finding>{mk(rule, {p.voices[v]}, {v}, q2 * PPQ, sub)};
            };
        }
        pl.leap[q2] = 12;
        pl.leap[q2 + step] = 12;
    } else if (kase == "lt.top" || kase == "lt.inner" || kase == "lt.inner_down_not_i" || kase == "hn.lt_line_ends" ||
               kase == "hn.inner_lt_descends" || kase == "hn.lt_held_dominant" || kase == "hn.lt_non_dominant") {
        const int k = q2 / 2;
        const int lt = (ps.key.tonic + 11) % 12;
        if (kase == "hn.lt_non_dominant") {
            pl.chords[k - 1] = {"iii", "root"};
            pl.chords[k] = {pick(rng, std::vector<std::string>{"vi", "IV"}), "root"};
        } else if (kase == "hn.lt_held_dominant") {
            pl.chords[k - 2] = {"V", "root"};
            pl.chords[k - 1] = {"V7", "root"};
            pl.chords[k] = {"I", "root"};
        } else if (kase == "lt.inner_down_not_i") {
            pl.chords[k - 1] = {"V", "root"};
            pl.chords[k] = {"iii", "root"};
        } else if (kase == "hn.inner_lt_descends") {
            pl.chords[k - 1] = {"V", "root"};
            pl.chords[k] = {"I", "root"};
        } else {
            pl.chords[k - 1] = {"V", "root"};
            pl.chords[k] = {pick(rng, std::vector<std::string>{"I", "vi"}), "root"};
        }
        const int v = (kase == "lt.top" || kase == "hn.lt_line_ends") ? 0 : 1 + static_cast<int>(rng.below(static_cast<std::uint64_t>(n - 2)));
        pl.voice = v;
        if (kase == "hn.lt_line_ends") {
            pl.pattern[{v, q2}] = 'r';
            pl.pattern[{v, q2 + 1}] = 'r';
            if (ps.texture == "pop") pl.pattern[{v, q2 + 2}] = 'o';
        }
        const Passage* psp = &ps;
        pl.pred[q2] = [kase, q2, v, lt, psp](const States& st) {
            const int p = st[q2 - 1][v], c = st[q2][v];
            if (p == NP || p % 12 != lt) return false;
            if (kase == "hn.inner_lt_descends" || kase == "lt.inner_down_not_i") return c == p - 4;
            if (kase == "hn.lt_held_dominant") return st[q2 - 3][v] == p && c == p + 1 && psp->pattern[v][q2 - 2] == 'o';
            if (kase == "hn.lt_non_dominant") return c != NP && c != p + 1;
            if (kase == "hn.lt_line_ends") return c == NP;
            return c != NP && c != p + 1 && c != p - 4;
        };
        if (startsWith(kase, "lt.")) {
            pl.events[q2] = Events{ev2("lt", v)};
            pl.expect = [rule, q2, v](const Passage& p) {
                return std::vector<Finding>{mk(rule, {p.voices[v]}, {v}, onsetQ(p, v, q2 - 1) * PPQ)};
            };
        }
    } else if (kase == "s7.up" || kase == "s7.leap" || kase == "hn.seventh_held_chord_tone" || kase == "hn.seventh_resolved" ||
               kase == "hn.seventh_rising_43") {
        const int k = q2 / 2;
        if (kase == "hn.seventh_rising_43") {
            pl.chords[k - 1] = {"V7", "fifth"};
            pl.chords[k] = {"I", "third"};
        } else if (kase == "s7.leap") {
            pl.chords[k - 1] = {"ii7", "root"};
            pl.chords[k] = {"V", "root"};
        } else if (kase == "hn.seventh_held_chord_tone") {
            pl.chords[k - 2] = {"V7", "root"};
            pl.chords[k - 1] = {"V7", "fifth"};
            pl.chords[k] = {"I", "root"};
        } else {
            pl.chords[k - 1] = {"V7", "root"};
            pl.chords[k] = {"I", "root"};
        }
        const int v = static_cast<int>(rng.below(static_cast<std::uint64_t>(kase == "hn.seventh_rising_43" ? n - 1 : n)));
        pl.voice = v;
        const int tonic = ps.key.tonic;
        const Passage* psp = &ps;
        pl.pred[q2] = [kase, q2, v, k, tonic, psp](const States& st) {
            const int s = psp->slots[static_cast<std::size_t>(k - 1)].chord.seventh_pc;
            const int p = st[q2 - 1][v], c = st[q2][v];
            if (p == NP || c == NP || p % 12 != s) return false;
            if (kase == "s7.up") return c == p + 1 || c == p + 2;
            if (kase == "s7.leap") return std::abs(c - p) >= 3;
            if (kase == "hn.seventh_held_chord_tone") return st[q2 - 3][v] == p && (c == p - 1 || c == p - 2);
            if (kase == "hn.seventh_rising_43") return (c == p + 1 || c == p + 2) && c % 12 == (tonic + 7) % 12;
            return c == p - 1 || c == p - 2;
        };
        pl.leap[q2] = 12;
        if (startsWith(kase, "s7.")) {
            pl.events[q2] = Events{ev2("s7", v)};
            pl.expect = [rule, q2, v](const Passage& p) {
                return std::vector<Finding>{mk(rule, {p.voices[v]}, {v}, onsetQ(p, v, q2 - 1) * PPQ)};
            };
        }
    } else if (startsWith(kase, "cd.") || startsWith(kase, "hn.cadence")) {
        const int tonic = ps.key.tonic;
        std::optional<bool> topTonic;
        std::string sub;
        std::vector<std::string> reasons;
        std::optional<std::string> none;
        std::pair<std::string, std::string> pen, fin;
        const std::vector<std::string> iIVii = {"I", "IV", "ii"};
        if (kase == "cd.pac") {
            pen = {"V", "root"}; fin = {"I", "root"}; sub = "PAC"; topTonic = true;
        } else if (kase == "cd.pac_appoggiatura") {
            pen = {"V", "root"}; fin = {"I", "root"}; sub = "PAC";
            pl.pattern[{0, 13}] = 'o';
            pl.pred[13] = [tonic](const States& st) {
                return st[12][0] != NP && st[13][0] != NP && st[12][0] % 12 != tonic && st[13][0] % 12 == tonic;
            };
        } else if (kase == "cd.iac_top") {
            pen = {"V", "root"}; fin = {"I", "root"}; sub = "IAC"; topTonic = false; reasons = {"soprano_not_tonic"};
        } else if (kase == "cd.iac_inv") {
            pen = {"V", "third"}; fin = {"I", "root"}; sub = "IAC"; topTonic = true; reasons = {"inversion"};
        } else if (kase == "cd.iac_vii") {
            pen = {"viio", "root"}; fin = {"I", "root"}; sub = "IAC"; topTonic = true; reasons = {"leading_tone_chord"};
        } else if (kase == "cd.hc") {
            pen = {pick(rng, iIVii), "root"}; fin = {"V", "root"}; sub = "HC";
        } else if (kase == "cd.pc") {
            pen = {"IV", "root"}; fin = {"I", "root"}; sub = "PC";
        } else if (kase == "cd.dc") {
            pen = {"V", "root"}; fin = {"vi", "root"}; sub = "DC";
        } else if (kase == "hn.cadence_v7_end") {
            pen = {pick(rng, iIVii), "root"}; fin = {"V7", "root"}; sub = "none"; none = "v7_final";
        } else if (kase == "hn.cadence_v_inverted_end") {
            pen = {pick(rng, std::vector<std::string>{"I", "IV"}), "root"}; fin = {"V", "third"}; sub = "none"; none = "inverted_v_final";
        } else if (kase == "hn.cadence_v_departure") {
            pen = {"V", "root"}; fin = {"IV", "root"}; sub = "none"; none = "v_to_iv";
        } else {  // hn.cadence_midphrase
            pen = {"I", "root"}; fin = {"IV", "root"}; sub = "none"; none = "other";
            pl.chords[2] = {"V", "root"};
            pl.chords[3] = {"I", "root"};
        }
        pl.chords[5] = pen;
        pl.chords[6] = fin;
        pl.q2 = 12;
        if (topTonic) {
            const bool want = *topTonic;
            pl.pred[12] = [tonic, want](const States& st) { return st[12][0] != NP && ((st[12][0] % 12 == tonic) == want); };
        }
        pl.params["iac_reason"] = strArray(reasons);
        pl.params["none_reason"] = optStr(none);
        pl.expect = [rule, n, sub, reasons, none](const Passage& p) {
            return std::vector<Finding>{mk(rule, {p.voices[0], p.voices.back()}, {0, n - 1}, 12 * PPQ, sub, cadEvidence(reasons, none))};
        };
    } else {
        throw std::logic_error("unknown case " + kase);
    }
    if (!pl.expect) pl.expect = [](const Passage&) { return std::vector<Finding>{}; };
    return pl;
}

std::pair<std::vector<std::string>, std::map<std::string, std::string>> applicable(const Passage& ps) {
    std::map<std::string, std::string> na;
    if (ps.texture == "two_voice") {
        na = {{"vl.spacing_upper", "no_upper_pair"},
              {"vl.unresolved_leading_tone", "no_chord_map"},
              {"vl.unresolved_seventh", "no_chord_map"},
              {"cad.type", "no_chord_map"}};
    } else if (ps.phrase_ends.empty()) {
        na["cad.type"] = "no_phrase_end";
    }
    std::vector<std::string> app;
    for (const auto& r : RULES)
        if (!na.count(r)) app.push_back(r);
    return {app, na};
}

Doc noteList(const Passage& ps, const std::string& pid, const std::optional<Key>& key) {
    Doc d;
    d.passage_id = pid;
    d.bars = ps.bars;
    const auto notes = ps.notes();
    for (std::size_t v = 0; v < ps.voices.size(); ++v)
        d.voices.push_back({ps.voices[v], static_cast<int>(v), ps.profiles[v], profileRange(ps.profiles[v]), notes[v]});
    for (const auto& s : ps.slots) {
        Chord c = s.chord;
        c.tick = s.start * PPQ;
        c.dur = s.len * PPQ;
        d.chords.push_back(c);
    }
    d.phrase_ends = ps.phrase_ends;
    d.key = key;
    return d;
}

struct RuleResult {
    Passage ps;
    Plant plant;
    std::vector<Finding> expected;
    int rejected, restarts;
};

RuleResult buildRulePassage(const std::string& kase, const std::string& texture, const Key& key, std::uint64_t seed) {
    RandomStream rng(seed);
    int rejected = 0, restarts = 0;
    while (true) {
        const bool cadence = caseDef(kase).rule == "cad.type";
        Passage ps = basePassage(texture, key, rng, cadence);
        Plant plant = makePlant(kase, ps, rng);
        setChords(ps, plant);
        for (const auto& [vq, mark] : plant.pattern) ps.pattern[vq.first][vq.second] = mark;
        if (!search(ps, plant, rng)) {
            ++restarts;
            if (restarts > 400) throw std::runtime_error("no passage for " + kase + " " + texture + " " + keyId(key));
            continue;
        }
        const Doc doc = noteList(ps, "", key);
        std::vector<Finding> expected = plant.expect(ps);
        if (!sameFindings(detect(doc), expected)) {
            ++rejected;
            continue;
        }
        // The plant's closures point at this frame's passage; the caller only reads plain fields from here on.
        return RuleResult{ps, std::move(plant), std::move(expected), rejected, restarts};
    }
}

// ---------------------------------------------------------------- key passages and contradictions

std::vector<int> walk(RandomStream& rng, const Key& key, int lengthQ, const std::string& mode, int lo = 60, int hi = 79) {
    const auto pitches = scalePitches(key, lo, hi, mode);
    const auto& scale = scaleOf(mode.empty() ? key.mode : mode);
    const int startPc = (key.tonic + scale[0]) % 12;
    std::vector<int> starts;
    for (std::size_t i = 0; i < pitches.size(); ++i)
        if (pmod(pitches[i], 12) == startPc) starts.push_back(static_cast<int>(i));
    int idx = pick(rng, starts);
    std::vector<int> out{pitches[static_cast<std::size_t>(idx)]};
    for (int s = 0; s < lengthQ - 2; ++s) {
        const int r = static_cast<int>(rng.below(100));
        int move = r < 20 ? -2 : r < 50 ? -1 : r < 80 ? 1 : 2;
        if (rng.below(100) < 15) move = pick(rng, std::vector<int>{-3, 3});
        idx = std::min(std::max(idx + move, 0), static_cast<int>(pitches.size()) - 1);
        out.push_back(pitches[static_cast<std::size_t>(idx)]);
    }
    const int endPc = (key.tonic + scale[0]) % 12;
    int best = 0;
    bool have = false;
    for (int p : pitches)
        if (pmod(p, 12) == endPc && (!have || std::abs(p - out.back()) < std::abs(best - out.back()))) {
            best = p;
            have = true;
        }
    out.push_back(best);
    return out;
}

std::pair<std::vector<Chord>, std::vector<std::vector<NoteEv>>> block(const Key& key, const std::vector<std::string>& romans,
                                                                     int slotQ, const std::string& mode = "") {
    std::vector<Chord> chords;
    std::vector<std::vector<NoteEv>> voices(4);
    for (std::size_t k = 0; k < romans.size(); ++k) {
        const std::string& roman = romans[k];
        Chord c;
        if (mode == "dorian" || mode == "mixolydian") {
            const int off = roman == "i" ? 0 : roman == "IV" ? 5 : roman == "I" ? 0 : 10;
            const std::vector<int> ivs = roman == "i" ? std::vector<int>{0, 3, 7} : std::vector<int>{0, 4, 7};
            const int root = (key.tonic + off) % 12;
            c.roman = roman;
            c.root_pc = root;
            for (int i : ivs) c.pcs.push_back((root + i) % 12);
            c.bass_pc = root;
            c.seventh_pc = -1;
            c.symbol = std::string(NAMES[static_cast<std::size_t>(root)]) + suffixOf(ivs);
        } else {
            c = chord(key, roman);
        }
        const int tick = static_cast<int>(k) * slotQ * PPQ, dur = slotQ * PPQ;
        c.tick = tick;
        c.dur = dur;
        chords.push_back(c);
        const int r0 = 55 + pmod(c.root_pc - 55, 12);
        std::vector<int> tones;
        for (std::size_t x = 0; x < 3; ++x) tones.push_back(r0 + pmod(c.pcs[x] - c.root_pc, 12));
        for (int m = 0; m < 3; ++m) voices[static_cast<std::size_t>(2 - m)].push_back({tick, dur, tones[static_cast<std::size_t>(m)]});
        voices[3].push_back({tick, dur, 36 + pmod(c.root_pc - 36, 12)});
    }
    return {chords, voices};
}

std::vector<NoteEv> melodyNotes(const std::vector<int>& pitches, int totalQ) {
    std::vector<NoteEv> notes;
    int t = 0;
    for (std::size_t k = 0; k < pitches.size(); ++k) {
        const int dur = k == pitches.size() - 1 ? totalQ - static_cast<int>(pitches.size()) + 1 : 1;
        notes.push_back({t * PPQ, dur * PPQ, pitches[k]});
        t += dur;
    }
    return notes;
}

std::vector<std::string> keyProgression(const std::string& keyClass, const std::string& mode, int slots, RandomStream& rng) {
    std::vector<std::string> tpl;
    if (keyClass == "K3" && rng.below(2)) tpl = mode == "major" ? std::vector<std::string>{"I", "vi", "ii", "V"} : std::vector<std::string>{"i", "VI", "iio", "V"};
    else tpl = mode == "major" ? std::vector<std::string>{"I", "IV", "V", "I"} : std::vector<std::string>{"i", "iv", "V", "i"};
    std::vector<std::string> seq;
    for (int k = 0; k < slots - 1; ++k) seq.push_back(tpl[static_cast<std::size_t>(k) % tpl.size()]);
    seq.push_back(mode == "major" ? "I" : "i");
    return seq;
}

struct KeyVoice {
    std::string name, profile;
    std::vector<NoteEv> notes;
};

struct KeyPassage {
    std::vector<KeyVoice> voices;
    std::vector<Chord> chords;
    JsonObject construction;
    Json ev;
};

Json keyObj(int tonic, const std::string& mode) { return Json(JsonObject{{"tonic_pc", Json(tonic)}, {"mode", Json(mode)}}); }

KeyPassage buildKeyPassage(const std::string& keyClass, const Key& cell, int bars, std::uint64_t seed) {
    RandomStream rng(seed);
    const int totalQ = bars * 4;
    const int tonic = cell.tonic;
    JsonObject construction{{"key_class", Json(keyClass)}, {"bars", Json(bars)}};
    while (true) {
        if (keyClass == "K1" || keyClass == "K2" || keyClass == "K3") {
            const Key key{tonic, cell.mode};
            const std::string mode = key.mode;
            Json ev(JsonObject{{"construction_key", keyObj(tonic, mode)},
                               {"acceptable", Json(JsonArray{keyObj(tonic, mode)})},
                               {"construction_reason", Json()}});
            std::vector<KeyVoice> voices;
            std::vector<Chord> chords;
            if (keyClass == "K1" || keyClass == "K2") {
                const int nMel = keyClass == "K1" ? totalQ - pick(rng, std::vector<int>{1, 2}) : totalQ - 1;
                const auto mel = walk(rng, key, nMel, mode);
                if (keyClass == "K2") {
                    const auto& sc = scaleOf(mode);
                    std::set<int> degrees;
                    for (int p : mel) {
                        const int pc = pmod(p - tonic, 12);
                        degrees.insert(static_cast<int>(std::find(sc.begin(), sc.end(), pc) - sc.begin()));
                    }
                    const std::set<int> need = bars >= 4 ? std::set<int>{0, 1, 2, 3, 4, 5, 6} : std::set<int>{0, 2, 4};
                    if (!std::includes(degrees.begin(), degrees.end(), need.begin(), need.end()) || degrees.size() < 5) continue;
                    std::vector<int> present;
                    for (int d : degrees) present.push_back(d + 1);
                    construction["degrees_present"] = intArray(present);
                }
                voices.push_back({"M", "fixture.upper", melodyNotes(mel, totalQ)});
            }
            if (keyClass == "K1" || keyClass == "K3") {
                const auto romans = keyProgression(keyClass, mode, bars * 2, rng);
                auto [cs, vs] = block(key, romans, 2);
                chords = cs;
                construction["progression"] = strArray(romans);
                voices.push_back({"C1", "fixture.compass", vs[0]});
                voices.push_back({"C2", "fixture.compass", vs[1]});
                voices.push_back({"C3", "fixture.compass", vs[2]});
                voices.push_back({"Bs", "fixture.lower", vs[3]});
            }
            return {voices, chords, construction, ev};
        }
        if (keyClass == "K4") {
            const std::string mode = cell.mode;
            const Key key{tonic, mode};
            const auto mel = walk(rng, key, totalQ - 2, mode);
            std::vector<std::string> romans;
            for (int b = 0; b < bars; ++b) {
                if (mode == "dorian") {
                    romans.push_back("i");
                    romans.push_back("IV");
                } else {
                    romans.push_back("I");
                    romans.push_back("bVII");
                }
            }
            romans.back() = romans.front();
            auto [chords, vs] = block(key, romans, 2, mode);
            auto m = melodyNotes(mel, totalQ);
            JsonArray acceptable = mode == "dorian" ? JsonArray{keyObj(tonic, "minor"), keyObj(pmod(tonic - 2, 12), "major")}
                                                    : JsonArray{keyObj(tonic, "major"), keyObj((tonic + 5) % 12, "major")};
            construction["progression"] = strArray(romans);
            Json ev(JsonObject{{"construction_key", keyObj(tonic, mode)},
                               {"acceptable", Json(std::move(acceptable))},
                               {"construction_reason", Json()}});
            return {{{"M", "fixture.upper", m},
                     {"C1", "fixture.compass", vs[0]},
                     {"C2", "fixture.compass", vs[1]},
                     {"C3", "fixture.compass", vs[2]},
                     {"Bs", "fixture.lower", vs[3]}},
                    chords,
                    construction,
                    ev};
        }
        if (keyClass == "K5") {
            const int major = tonic, minor = (tonic + 9) % 12;
            const int first = cell.mode == "major_first" ? major : minor;
            std::vector<int> others;
            for (int d : scaleOf("major")) {
                const int pc = (major + d) % 12;
                if (pc != major && pc != minor) others.push_back(pc);
            }
            const int k = totalQ / 4;
            std::vector<int> pcs;
            for (int x = 0; x < k; ++x) pcs.push_back(major);
            for (int x = 0; x < k; ++x) pcs.push_back(minor);
            for (int x = 0; x < totalQ - 2 * k; ++x) pcs.push_back(pick(rng, others));
            pcs.erase(std::find(pcs.begin(), pcs.end(), first));
            auto rest = shuffled(rng, pcs);
            pcs = {first};
            pcs.insert(pcs.end(), rest.begin(), rest.end());
            std::vector<NoteEv> notes;
            for (std::size_t q = 0; q < pcs.size(); ++q) {
                int pitch = 60 + pmod(pcs[q] - 60, 12) + pick(rng, std::vector<int>{0, 12});
                notes.push_back({static_cast<int>(q) * PPQ, PPQ, pitch});
            }
            for (auto& nt : notes)
                if (nt.pitch > 79) nt.pitch -= 12;
            construction["opens_with"] = Json(cell.mode);
            Json ev(JsonObject{{"construction_key", Json()},
                               {"construction_reason", Json("relative_pair")},
                               {"acceptable", Json(JsonArray{keyObj(major, "major"), keyObj(minor, "minor")})}});
            return {{{"M", "fixture.upper", notes}}, {}, construction, ev};
        }
        // K6
        const int total = bars * BAR;
        std::vector<std::pair<int, int>> parts;
        Json ev;
        if (cell.mode == "pentatonic") {
            std::vector<int> pcs;
            for (int d : {0, 2, 4, 7, 9}) pcs.push_back((tonic + d) % 12);
            const int share = total / 5;
            for (int pc : pcs) {
                const int pieces = pick(rng, std::vector<int>{1, 2});
                for (int x = 0; x < pieces; ++x) parts.push_back({pc, share / pieces});
            }
            parts = shuffled(rng, parts);
            if (parts.front().first == tonic || parts.back().first == tonic) continue;
            JsonArray acceptable;
            for (const auto& kk : allKeys()) {
                std::set<int> coll;
                for (int d : scaleOf(kk.mode == "major" ? "major" : "natural_minor")) coll.insert((kk.tonic + d) % 12);
                bool all = true;
                for (int pc : pcs) all = all && coll.count(pc);
                if (all) acceptable.push_back(keyObj(kk.tonic, kk.mode));
            }
            ev = Json(JsonObject{{"construction_key", Json()}, {"construction_reason", Json("pentatonic")}, {"acceptable", Json(std::move(acceptable))}});
        } else {
            std::vector<int> others;
            for (int p = 0; p < 12; ++p)
                if (p != tonic) others.push_back(p);
            std::vector<int> pcs{tonic};
            for (int p : shuffled(rng, others)) pcs.push_back(p);
            for (int pc : pcs) parts.push_back({pc, total / 12});
            ev = Json(JsonObject{{"construction_key", Json()}, {"construction_reason", Json("flat_distribution")}, {"acceptable", Json::array()}});
        }
        std::vector<NoteEv> notes;
        int t = 0;
        for (const auto& [pc, dur] : parts) {
            notes.push_back({t, dur, 60 + pmod(pc - 60, 12)});
            t += dur;
        }
        construction["control"] = Json(cell.mode);
        return {{{"M", "fixture.upper", notes}}, {}, construction, ev};
    }
}

Key otherKey(const std::string& kase, const Key& key) {
    const int t = key.tonic;
    const std::string& m = key.mode;
    if (kase == "step") return {(t + 2) % 12, m};
    if (kase == "relative") return m == "major" ? Key{(t + 9) % 12, "minor"} : Key{(t + 3) % 12, "major"};
    if (kase == "parallel") return {t, m == "major" ? "minor" : "major"};
    return {(t + 7) % 12, m};
}

// ---------------------------------------------------------------- writers

std::string vlq(int nIn) {
    unsigned n = static_cast<unsigned>(nIn);
    std::string out(1, static_cast<char>(n & 0x7F));
    n >>= 7;
    while (n) {
        out.push_back(static_cast<char>(0x80 | (n & 0x7F)));
        n >>= 7;
    }
    std::reverse(out.begin(), out.end());
    return out;
}

std::string be(unsigned v, int bytes) {
    std::string s;
    for (int i = bytes - 1; i >= 0; --i) s.push_back(static_cast<char>((v >> (8 * i)) & 0xFF));
    return s;
}

std::string smfBytes(const Doc& doc) {
    auto chunk = [](const char* tag, const std::string& body) { return std::string(tag, 4) + be(static_cast<unsigned>(body.size()), 4) + body; };
    std::vector<std::string> tracks;
    tracks.push_back(vlq(0) + std::string("\xff\x51\x03\x07\xa1\x20", 6) + vlq(0) + std::string("\xff\x58\x04\x04\x02\x18\x08", 7) +
                     vlq(0) + std::string("\xff\x2f\x00", 3));
    for (std::size_t ch = 0; ch < doc.voices.size(); ++ch) {
        const auto& v = doc.voices[ch];
        struct E {
            int t, kind;
            std::string data;
        };
        std::vector<E> events;
        for (const auto& nt : v.notes) {
            events.push_back({nt.tick + nt.dur, 0, std::string{static_cast<char>(0x80 | ch), static_cast<char>(nt.pitch), 0}});
            events.push_back({nt.tick, 1, std::string{static_cast<char>(0x90 | ch), static_cast<char>(nt.pitch), static_cast<char>(80)}});
        }
        std::stable_sort(events.begin(), events.end(), [](const E& a, const E& b) { return std::tie(a.t, a.kind) < std::tie(b.t, b.kind); });
        std::string body = vlq(0) + std::string("\xff\x03", 2) + vlq(static_cast<int>(v.name.size())) + v.name;
        int last = 0;
        for (const auto& e : events) {
            body += vlq(e.t - last) + e.data;
            last = e.t;
        }
        tracks.push_back(body + vlq(0) + std::string("\xff\x2f\x00", 3));
    }
    std::string out = chunk("MThd", be(1, 2) + be(static_cast<unsigned>(tracks.size()), 2) + be(PPQ, 2));
    for (const auto& t : tracks) out += chunk("MTrk", t);
    return out;
}

const char* durationName(int d) {
    switch (d) {
        case 1920: return "1/1";
        case 1440: return "1/2.";
        case 960: return "1/2";
        case 720: return "1/4.";
        case 480: return "1/4";
        case 240: return "1/8";
        case 320: return "1/4t";
        default: return nullptr;
    }
}

std::string roleOf(const std::string& name) {
    if (name == "U" || name == "S" || name == "M") return "LEAD";
    if (name == "L" || name == "B" || name == "Bs") return "BASS";
    return "PIANO";
}

std::string upper(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}

std::string pitchName(int p) { return std::string(NAMES[static_cast<std::size_t>(pmod(p, 12))]) + std::to_string(pdiv(p, 12) - 1); }

// The MGL plan of a note list, or (empty, reason).
std::pair<std::string, std::string> mglText(const Doc& doc, const std::optional<Key>& key) {
    const int bars = doc.bars;
    std::map<int, std::vector<const Chord*>> byBar;
    for (const auto& c : doc.chords) byBar[pdiv(c.tick, BAR)].push_back(&c);
    std::vector<std::string> harmony;
    for (int b = 0; b < bars; ++b) {
        std::vector<const Chord*> cs;
        if (byBar.count(b)) cs = byBar[b];
        if (!doc.chords.empty()) {
            bool bad = cs.empty();
            for (const auto* c : cs)
                if (c->dur * static_cast<int>(cs.size()) != BAR) bad = true;
            if (bad) return {"", "harmonic_rhythm_not_expressible"};
        }
        std::string h;
        for (std::size_t i = 0; i < cs.size(); ++i) h += (i ? " " : "") + cs[i]->symbol;
        harmony.push_back(h);
    }
    std::vector<std::string> lines = {"MGL 1", "COMPOSITION \"" + doc.passage_id + "\""};
    if (key) lines.push_back("KEY " + std::string(NAMES[static_cast<std::size_t>(key->tonic)]) + "_" + upper(key->mode));
    lines.push_back("TEMPO 120");
    lines.push_back("METER 4/4");
    lines.push_back("SECTION A " + std::to_string(bars) + " BARS");
    if (!doc.chords.empty()) {
        std::string h;
        for (std::size_t i = 0; i < harmony.size(); ++i) h += (i ? " | " : "") + harmony[i];
        lines.push_back("HARMONY main { " + h + " }");
    }
    std::vector<std::string> tracks;
    for (const auto& v : doc.voices) {
        std::vector<std::string> items, rhythm;
        int t = 0;
        std::vector<NoteEv> ns = v.notes;
        ns.push_back({bars * BAR, 0, NP});
        for (const auto& nt : ns) {
            if (nt.tick > t) {
                const char* d = durationName(nt.tick - t);
                if (!d) return {"", "duration_not_expressible"};
                items.push_back("R");
                rhythm.push_back(d);
            }
            if (nt.pitch == NP) break;
            const char* d = durationName(nt.dur);
            if (!d) return {"", "duration_not_expressible"};
            items.push_back(pitchName(nt.pitch));
            rhythm.push_back(d);
            t = nt.tick + nt.dur;
        }
        std::string is, rs;
        for (std::size_t i = 0; i < items.size(); ++i) is += (i ? " " : "") + items[i];
        for (std::size_t i = 0; i < rhythm.size(); ++i) rs += (i ? " " : "") + rhythm[i];
        lines.push_back("THEME " + upper(v.name) + "_LINE { MOTIF " + is + "; RHYTHM " + rs + " }");
        tracks.push_back("TRACK " + v.name + " { ROLE " + roleOf(v.name) + "; THEME " + upper(v.name) + "_LINE }");
    }
    std::string out;
    for (const auto& l : lines) out += l + "\n";
    for (std::size_t i = 0; i < tracks.size(); ++i) out += tracks[i] + "\n";
    return {out, ""};
}

FileMap emit(const std::string& pid, const std::string& split, Doc doc, Json label, const std::optional<Key>& mglKey) {
    doc.passage_id = pid;
    auto [text, reason] = mglText(doc, mglKey);
    label["passage_id"] = Json(pid);
    label["split"] = Json(split);
    label["files"] = Json(JsonObject{{"smf", Json(pid + ".mid")}, {"notes", Json(pid + ".notes.json")},
                                     {"mgl", text.empty() ? Json() : Json(pid + ".mgl")}});
    label["mgl_reason"] = reason.empty() ? Json() : Json(reason);
    FileMap out;
    out[pid + ".mid"] = smfBytes(doc);
    out[pid + ".notes.json"] = dumpsCompact(docJson(doc));
    out[pid + ".label.json"] = dumpsCompact(label);
    if (!text.empty()) out[pid + ".mgl"] = text;
    return out;
}

// ---------------------------------------------------------------- splits

struct Item {
    std::string kind;  // rule | key | contradiction
    std::string kase, texture, keyClass;
    Key key;  // rule/contradiction key, or the key cell
    int bars = 4, variant = 0;
};

std::vector<Item> planSplit(const std::string& split) {
    std::vector<Item> items;
    const int per = split == "test" ? 240 : 12;
    const auto keys = allKeys();
    for (const auto& rule : RULES) {
        for (bool positive : {true, false}) {
            std::vector<std::string> cases;
            for (const auto& [name, d] : casesList())
                if (d.rule == rule && d.positive == positive) cases.push_back(name);
            for (int k = 0; k < per; ++k) {
                const std::string& c = cases[static_cast<std::size_t>(k) % cases.size()];
                const auto texs = caseTextures(c);
                const std::string tex = texs[static_cast<std::size_t>(k / static_cast<int>(cases.size())) % texs.size()];
                std::vector<Key> ks;
                for (const auto& kk : keys)
                    if (c != "hn.lt_non_dominant" || kk.mode == "major") ks.push_back(kk);
                if (c == "hn.range_on_bound") {
                    std::vector<Key> f;
                    for (const auto& kk : ks) {
                        bool any = false;
                        for (const auto& [nm, prof] : textureVoices(tex)) any = any || !boundsInKey(prof, kk).empty();
                        if (any) f.push_back(kk);
                    }
                    ks = f;
                }
                Item it;
                it.kind = "rule";
                it.kase = c;
                it.texture = tex;
                it.key = ks[static_cast<std::size_t>(k) % ks.size()];
                items.push_back(it);
            }
        }
    }
    std::map<std::string, std::vector<Key>> cells;
    cells["K1"] = keys;
    cells["K2"] = keys;
    cells["K3"] = keys;
    for (int t = 0; t < 12; ++t) {
        for (const char* m : {"dorian", "mixolydian"}) cells["K4"].push_back({t, m});
        for (const char* m : {"major_first", "minor_first"}) cells["K5"].push_back({t, m});
        for (const char* m : {"pentatonic", "chromatic"}) cells["K6"].push_back({t, m});
    }
    const std::vector<int> barsList = split == "test" ? std::vector<int>{2, 4, 8} : std::vector<int>{4};
    for (const auto& [cls_, cl] : cells)
        for (int bars : barsList)
            for (const auto& cell : cl)
                for (int variant = 0; variant < (split == "test" ? 10 : 1); ++variant) {
                    Item it;
                    it.kind = "key";
                    it.keyClass = cls_;
                    it.key = cell;
                    it.bars = bars;
                    it.variant = variant;
                    items.push_back(it);
                }
    const std::vector<std::string> contra = {"step", "relative", "parallel", "fifth"};
    if (split == "test") {
        for (const auto& c : contra)
            for (int bars : {2, 4, 8})
                for (const auto& key : keys)
                    for (int variant = 0; variant < 2; ++variant) {
                        Item it;
                        it.kind = "contradiction";
                        it.kase = c;
                        it.key = key;
                        it.bars = bars;
                        it.variant = variant;
                        items.push_back(it);
                    }
    } else {
        for (std::size_t k = 0; k < keys.size(); ++k) {
            Item it;
            it.kind = "contradiction";
            it.kase = contra[k % 4];
            it.key = keys[k];
            it.bars = 4;
            items.push_back(it);
        }
    }
    return items;
}

Json keyFinding(const Doc& doc, const Json& ev, const std::string& defs) {
    std::vector<std::string> names;
    std::vector<int> tracks;
    for (std::size_t i = 0; i < doc.voices.size(); ++i) {
        names.push_back(doc.voices[i].name);
        tracks.push_back(static_cast<int>(i));
    }
    Finding f = mk("key.estimate", names, tracks, 0, std::nullopt, ev);
    f.defs = defs;
    return findingJson(f);
}

Doc keyDoc(const std::string& pid, int bars, const std::vector<KeyVoice>& voices, std::vector<Chord> chords) {
    Doc d;
    d.passage_id = pid;
    d.bars = bars;
    for (std::size_t r = 0; r < voices.size(); ++r)
        d.voices.push_back({voices[r].name, static_cast<int>(r), voices[r].profile, profileRange(voices[r].profile), voices[r].notes});
    d.chords = std::move(chords);
    return d;
}

struct ItemOut {
    FileMap files;
    std::string group;
};

ItemOut makeItem(const std::string& split, int index, const Item& it, const std::string& defs) {
    const std::uint64_t seed = static_cast<std::uint64_t>(SEED_FAMILY * 1000000 + (split == "test" ? 500000 : 0) + index);
    JsonObject base{{"schema", Json("mg.theory.fixture_label/1")},
                    {"seed", Json(static_cast<std::int64_t>(seed))},
                    {"kind", Json(it.kind)},
                    {"definitions_sha256", Json(defs)},
                    {"derived_from_existing_piece", Json(false)},
                    {"rejected_draws", Json(0)},
                    {"search_restarts", Json(0)},
                    {"hard_negative", Json()},
                    {"reading_dependent", Json()},
                    {"expected_absent", Json::array()},
                    {"rules_not_applicable", Json::object()}};
    char buf[256];
    if (it.kind == "rule") {
        RuleResult rr = buildRulePassage(it.kase, it.texture, it.key, seed);
        const Passage& ps = rr.ps;
        const Plant& plant = rr.plant;
        auto [app, na] = applicable(ps);
        const std::string rule = caseDef(it.kase).rule;
        JsonArray expected;
        for (auto& f : rr.expected) {
            f.defs = defs;
            expected.push_back(findingJson(f));
        }
        std::snprintf(buf, sizeof buf, "%s-%s-%s-%04d", it.kase.c_str(), it.texture.c_str(), keyId(it.key).c_str(), index);
        const std::string pid = buf;
        JsonArray romans;
        for (const auto& s : ps.slots) romans.push_back(Json(s.chord.roman));
        std::vector<std::string> pv;
        if (plant.pair) {
            pv = {ps.voices[plant.pair->first], ps.voices[plant.pair->second]};
        } else if (plant.voice) {
            pv = {ps.voices[*plant.voice]};
        }
        const int ptick = plant.q2 * PPQ;
        JsonObject label = base;
        label["texture"] = Json(it.texture);
        label["construction_key"] = keyObj(it.key.tonic, it.key.mode);
        label["length_bars"] = Json(4);
        label["construction"] = Json(JsonObject{
            {"background", Json(JsonObject{{"progression", optStr(ps.progression)}, {"rhythm", optStr(ps.rhythm)}, {"chords", Json(romans)}})},
            {"plant", Json(JsonObject{{"case", Json(it.kase)},
                                      {"rule", Json(rule)},
                                      {"polarity", Json(plant.positive ? "positive" : "hard_negative")},
                                      {"q", Json(plant.q2)},
                                      {"tick", Json(ptick)},
                                      {"bar", Json(ptick / BAR + 1)},
                                      {"beat", Json(static_cast<double>(ptick % BAR) / PPQ + 1.0)},
                                      {"voices", strArray(pv)},
                                      {"params", Json(plant.params)}})}});
        label["expected"] = Json(std::move(expected));
        label["hard_negative"] = optStr(plant.hn);
        label["reading_dependent"] = optStr(plant.reading);
        std::vector<std::string> absent;
        for (const auto& r : app)
            if (!(plant.positive && r == rule)) absent.push_back(r);
        label["expected_absent"] = strArray(absent);
        JsonObject naj;
        for (const auto& [k, v] : na) naj[k] = Json(v);
        label["rules_not_applicable"] = Json(std::move(naj));
        label["rejected_draws"] = Json(rr.rejected);
        label["search_restarts"] = Json(rr.restarts);
        const Doc doc = noteList(ps, pid, it.key);
        return {emit(pid, split, doc, Json(std::move(label)), it.key), "rule/" + rule + "/" + (plant.positive ? "pos" : "neg")};
    }
    if (it.kind == "key") {
        KeyPassage kp = buildKeyPassage(it.keyClass, it.key, it.bars, seed);
        std::string lower = it.keyClass;
        for (auto& c : lower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        std::snprintf(buf, sizeof buf, "key-%s-b%d-k%02d%s-v%d", lower.c_str(), it.bars, it.key.tonic, it.key.mode.substr(0, 3).c_str(), it.variant);
        const std::string pid = buf;
        const Doc doc = keyDoc(pid, it.bars, kp.voices, kp.chords);
        const std::string texture = it.keyClass == "K2" ? "melody" : (it.keyClass == "K5" || it.keyClass == "K6") ? "line"
                                    : it.keyClass == "K3" ? "chords_bass" : "pop";
        JsonObject label = base;
        label["texture"] = Json(texture);
        label["construction_key"] = kp.ev["construction_key"];
        label["length_bars"] = Json(it.bars);
        JsonObject construction = kp.construction;
        construction["cell"] = Json(JsonArray{Json(it.key.tonic), Json(it.key.mode)});
        construction["variant"] = Json(it.variant);
        label["construction"] = Json(std::move(construction));
        label["expected"] = Json(JsonArray{keyFinding(doc, kp.ev, defs)});
        return {emit(pid, split, doc, Json(std::move(label)), std::nullopt), "key/" + it.keyClass + "/" + std::to_string(it.bars)};
    }
    const Key y = otherKey(it.kase, it.key);
    KeyPassage kp = buildKeyPassage("K1", it.key, it.bars, seed);
    std::vector<std::string> romans;
    for (const auto& r : kp.construction.at("progression").asArray()) romans.push_back(r.asString());
    std::vector<Chord> mapped;
    for (std::size_t i = 0; i < kp.chords.size() && i < romans.size(); ++i) {
        Chord c = chord(y, toMajor(romans[i]));
        c.tick = kp.chords[i].tick;
        c.dur = kp.chords[i].dur;
        mapped.push_back(c);
    }
    std::snprintf(buf, sizeof buf, "contra-%s-b%d-%s-v%d", it.kase.c_str(), it.bars, keyId(it.key).c_str(), it.variant);
    const std::string pid = buf;
    const Doc doc = keyDoc(pid, it.bars, kp.voices, mapped);
    JsonObject label = base;
    label["texture"] = Json("pop");
    label["construction_key"] = kp.ev["construction_key"];
    label["length_bars"] = Json(it.bars);
    label["construction"] = Json(JsonObject{{"case", Json("contradiction." + it.kase)},
                                            {"notes_key", keyObj(it.key.tonic, it.key.mode)},
                                            {"chord_map_key", keyObj(y.tonic, y.mode)},
                                            {"progression", strArray(romans)},
                                            {"variant", Json(it.variant)}});
    label["expected"] = Json(JsonArray{keyFinding(doc, kp.ev, defs)});
    return {emit(pid, split, doc, Json(std::move(label)), y), "contradiction/" + it.kase};
}

// ---------------------------------------------------------------- worked examples of the definitions (dev split)

struct Line {
    std::vector<std::tuple<int, int, int>> notes;  // tick, dur, pitch
};
using Lines = std::vector<Line>;

std::vector<std::pair<std::string, std::pair<Doc, Json>>> workedExamples(const std::string& defs) {
    const Key C{0, "major"};
    auto mkdoc = [&](const std::string& pid, const std::vector<std::string>& names, const Lines& lines,
                     const std::string& profile = "example.open", const std::vector<std::tuple<int, int, std::string>>& chords = {},
                     const std::vector<int>& ends = {}) {
        Doc d;
        d.passage_id = pid;
        d.bars = 4;
        for (std::size_t r = 0; r < names.size() && r < lines.size(); ++r) {
            Voice v{names[r], static_cast<int>(r), profile, profileRange(profile), {}};
            for (const auto& [t, du, p] : lines[r].notes) v.notes.push_back({t, du, p});
            d.voices.push_back(v);
        }
        for (const auto& [t, du, roman] : chords) {
            Chord c = chord(C, roman);
            c.tick = t;
            c.dur = du;
            d.chords.push_back(c);
        }
        d.phrase_ends = ends;
        d.key = C;
        return d;
    };
    auto two = [](const std::vector<int>& a, const std::vector<int>& b, int d = 960) {
        Lines l(2);
        for (std::size_t k = 0; k < a.size(); ++k) l[0].notes.push_back({static_cast<int>(k) * d, d, a[k]});
        for (std::size_t k = 0; k < b.size(); ++k) l[1].notes.push_back({static_cast<int>(k) * d, d, b[k]});
        return l;
    };
    auto satb = [](const std::vector<std::array<int, 4>>& rows, int start = 0, int d = 960, int last = 0) {
        Lines lines(4);
        for (std::size_t k = 0; k < rows.size(); ++k) {
            const int dur = (last && k == rows.size() - 1) ? last : d;
            for (int v = 0; v < 4; ++v) lines[static_cast<std::size_t>(v)].notes.push_back({start + static_cast<int>(k) * d, dur, rows[k][static_cast<std::size_t>(3 - v)]});
        }
        return lines;
    };
    const std::vector<std::string> SATB = {"S", "A", "T", "B"}, UL = {"U", "L"};
    auto f = [&](const std::string& rule, const std::vector<std::string>& voices, int tick, std::optional<std::string> sub = std::nullopt,
                 Json ev = Json::object()) {
        static const std::map<std::string, int> idx = {{"S", 0}, {"A", 1}, {"T", 2}, {"B", 3}, {"U", 0}, {"L", 1}};
        std::vector<int> tr;
        for (const auto& v : voices) tr.push_back(idx.at(v));
        Finding x = mk(rule, voices, tr, tick, std::move(sub), std::move(ev));
        x.defs = defs;
        return x;
    };
    auto run = [](int a, int b) { return Json(JsonObject{{"run", intArray({a, b})}}); };
    std::vector<std::pair<std::string, std::pair<Doc, std::vector<Finding>>>> ex;
    auto add = [&](const std::string& pid, Doc d, std::vector<Finding> e) { ex.push_back({pid, {std::move(d), std::move(e)}}); };

    add("we-3a", mkdoc("we-3a", UL, two({74, 76}, {67, 69})), {f("vl.parallel_fifths", {"U", "L"}, 960)});
    add("we-3b", mkdoc("we-3b", UL, two({69, 83}, {62, 64})), {f("vl.parallel_fifths", {"U", "L"}, 960)});
    add("we-3b-alt", mkdoc("we-3b-alt", UL, two({69, 76}, {62, 57})), {});
    add("we-3c", mkdoc("we-3c", UL, two({67, 69}, {60, 76})), {f("vl.parallel_fifths", {"U", "L"}, 960)});
    add("we-3d", mkdoc("we-3d", UL, two({74, 86}, {67, 79})), {});
    add("we-4a", mkdoc("we-4a", UL, two({72, 74}, {60, 62})), {f("vl.parallel_octaves_unisons", {"U", "L"}, 960)});
    add("we-4b", mkdoc("we-4b", UL, two({64, 79}, {64, 67})), {f("vl.parallel_octaves_unisons", {"U", "L"}, 960)});
    add("we-5a", mkdoc("we-5a", SATB, satb({{48, 55, 60, 64}, {55, 59, 62, 67}})), {f("vl.hidden_outer", {"S", "B"}, 960, std::string("octave"))});
    {
        Lines l = satb({{47, 55, 62, 67}, {48, 55, 64, 72}});
        l[2].notes = {{0, 1920, 55}};
        add("we-5b", mkdoc("we-5b", SATB, l), {});
    }
    add("we-6a", mkdoc("we-6a", UL, two({64, 62, 60, 67}, {60, 65, 67, 64}, 480)), {f("vl.voice_crossing", {"U", "L"}, 480, std::nullopt, run(480, 960))});
    add("we-6b", mkdoc("we-6b", UL, two({64, 62, 64, 67}, {60, 65, 60, 64}, 480)), {});
    add("we-7a", mkdoc("we-7a", SATB, satb({{48, 55, 60, 76}})), {f("vl.spacing_upper", {"S", "A"}, 0, std::nullopt, run(0, 0))});
    add("we-7b", mkdoc("we-7b", SATB, satb({{48, 55, 60, 72}})), {});
    add("we-7c", mkdoc("we-7c", SATB, satb({{36, 55, 60, 64}})), {});
    {
        Lines l(1);
        l[0].notes = {{1920, 960, 83}, {2880, 960, 81}, {3840, 960, 59}};
        add("we-8a", mkdoc("we-8a", {"U"}, l, "fixture.upper"),
            {f("vl.range", {"U"}, 1920, std::string("above")), f("vl.range", {"U"}, 3840, std::string("below"))});
    }
    const std::vector<std::tuple<int, int, std::string>> vi = {{0, 960, "V"}, {960, 960, "I"}};
    add("we-9a", mkdoc("we-9a", SATB, satb({{43, 59, 62, 67}, {48, 60, 64, 67}}), "example.open", vi), {});
    Lines l9b = satb({{43, 55, 62, 71}, {48, 55, 64, 67}});
    l9b[2].notes = {{0, 1920, 55}};
    add("we-9b", mkdoc("we-9b", SATB, l9b, "example.open", vi), {f("vl.unresolved_leading_tone", {"S"}, 0)});
    add("we-9c", mkdoc("we-9c", SATB, satb({{43, 50, 59, 67}, {48, 52, 55, 64}}), "example.open", vi), {});
    {
        Lines l = satb({{43, 59, 62, 67}, {48, 60, 64, 67}});
        l[2].notes = {{0, 1440, 59}, {1440, 480, 60}};
        add("we-9d", mkdoc("we-9d", SATB, l, "example.open", vi), {});
    }
    {
        Lines l = l9b;
        l[0].notes = {{0, 960, 71}};
        add("we-9e", mkdoc("we-9e", SATB, l, "example.open", vi), {});
    }
    add("we-9f", mkdoc("we-9f", SATB, satb({{43, 50, 59, 67}, {45, 48, 55, 64}}), "example.open", {{0, 960, "V"}, {960, 960, "vi"}}),
        {f("vl.unresolved_leading_tone", {"A"}, 0)});
    const std::vector<std::tuple<int, int, std::string>> v7 = {{0, 960, "V7"}, {960, 960, "I"}};
    add("we-10a", mkdoc("we-10a", SATB, satb({{43, 53, 59, 62}, {48, 52, 60, 64}}), "example.open", v7), {});
    add("we-10b", mkdoc("we-10b", SATB, satb({{43, 53, 59, 62}, {48, 55, 60, 64}}), "example.open", v7), {f("vl.unresolved_seventh", {"T"}, 0)});
    add("we-10c", mkdoc("we-10c", SATB, satb({{50, 55, 59, 65}, {52, 55, 60, 67}}), "example.open", v7), {});
    auto cad = [&](const std::string& pid, const std::vector<std::array<int, 4>>& rows, const std::array<std::string, 2>& romans,
                   const std::string& sub, std::vector<std::string> reasons = {}, std::optional<std::string> none = std::nullopt,
                   std::vector<std::tuple<int, int, int>> soprano = {}) {
        Lines lines = satb(rows, 960, 960, 1920);
        if (!soprano.empty()) {
            auto first = lines[0].notes.front();
            lines[0].notes = {first};
            lines[0].notes.insert(lines[0].notes.end(), soprano.begin(), soprano.end());
        }
        add(pid, mkdoc(pid, SATB, lines, "example.open", {{960, 960, romans[0]}, {1920, 1920, romans[1]}}, {1920}),
            {f("cad.type", {"S", "B"}, 1920, sub, cadEvidence(reasons, none))});
    };
    cad("we-11a", {{43, 59, 62, 74}, {48, 60, 64, 72}}, {"V", "I"}, "PAC");
    add("we-11b", mkdoc("we-11b", SATB, satb({{43, 59, 62, 67}, {48, 60, 64, 67}}), "example.open", vi, {960}),
        {f("cad.type", {"S", "B"}, 960, std::string("IAC"), cadEvidence({"soprano_not_tonic"}, std::nullopt))});
    cad("we-11c", {{48, 55, 64, 72}, {43, 55, 62, 71}}, {"I", "V"}, "HC");
    cad("we-11d", {{41, 57, 60, 65}, {48, 55, 60, 64}}, {"IV", "I"}, "PC");
    cad("we-11e", {{43, 50, 59, 67}, {45, 48, 60, 64}}, {"V", "vi"}, "DC");
    cad("we-11f", {{43, 59, 62, 74}, {48, 60, 64, 72}}, {"V", "I"}, "PAC", {}, std::nullopt, {{1920, 480, 74}, {2400, 1440, 72}});
    cad("we-11g", {{48, 55, 64, 72}, {43, 53, 62, 71}}, {"I", "V7"}, "none", {}, std::string("v7_final"));

    std::vector<std::pair<std::string, std::pair<Doc, Json>>> out;
    for (auto& [pid, de] : ex) {
        const Doc& d = de.first;
        if (!sameFindings(detect(d), de.second)) throw std::runtime_error("worked example " + pid + ": the detector differs from the text");
        JsonArray expected;
        for (const auto& x : de.second) expected.push_back(findingJson(x));
        const std::size_t nv = d.voices.size();
        Json label(JsonObject{{"schema", Json("mg.theory.fixture_label/1")},
                              {"seed", Json()},
                              {"kind", Json("worked_example")},
                              {"texture", Json(nv == 4 ? "chorale" : nv == 2 ? "two_voice" : "line")},
                              {"construction_key", keyObj(0, "major")},
                              {"length_bars", Json(4)},
                              {"construction", Json(JsonObject{{"source", Json(std::string(DEFINITIONS) + " worked example " + pid.substr(3))}})},
                              {"expected", Json(std::move(expected))},
                              {"expected_absent", Json::array()},
                              {"rules_not_applicable", Json::object()},
                              {"hard_negative", Json()},
                              {"reading_dependent", Json()},
                              {"rejected_draws", Json(0)},
                              {"search_restarts", Json(0)},
                              {"definitions_sha256", Json(defs)},
                              {"derived_from_existing_piece", Json(false)}});
        out.push_back({pid, {d, label}});
    }
    return out;
}

}  // namespace

Result<Generated> generateV1(const std::string& split, const std::string& definitionsSha256, int threads) {
    if (split != "dev" && split != "test") return Result<Generated>::fail("theory.fixtures.split", "split must be dev or test, got '" + split + "'");
    threads = std::max(1, std::min(4, threads));
    try {
        const std::vector<Item> items = planSplit(split);
        std::vector<ItemOut> results(items.size());
        std::vector<std::string> errors(items.size());
        // Chunks of 64 items handed out in order; each item has its own seeded stream, so the bytes never depend on
        // the worker count (validity.py assembles its 4 processes' chunks in plan order the same way).
        const std::size_t chunk = 64;
        const std::size_t nChunks = (items.size() + chunk - 1) / chunk;
        std::size_t next = 0;
        std::mutex m;
        auto worker = [&] {
            while (true) {
                std::size_t c;
                {
                    std::lock_guard<std::mutex> g(m);
                    if (next >= nChunks) return;
                    c = next++;
                }
                for (std::size_t i = c * chunk; i < std::min(items.size(), (c + 1) * chunk); ++i) {
                    try {
                        results[i] = makeItem(split, static_cast<int>(i), items[i], definitionsSha256);
                    } catch (const std::exception& e) {
                        errors[i] = e.what();
                    }
                }
            }
        };
        if (threads == 1 || nChunks <= 1) {
            worker();
        } else {
            std::vector<std::thread> pool;
            for (int t = 0; t < threads; ++t) pool.emplace_back(worker);
            for (auto& t : pool) t.join();
        }
        for (const auto& e : errors)
            if (!e.empty()) return Result<Generated>::fail("theory.fixtures.internal", e);
        Generated g;
        for (auto& r : results) {
            auto& paths = g.groups[r.group];
            for (auto& [p, b] : r.files) {  // FileMap is sorted: the item's paths in sorted order
                paths.push_back(p);
                g.files[p] = std::move(b);
            }
        }
        if (split == "dev") {
            for (auto& [pid, dl] : workedExamples(definitionsSha256)) {
                FileMap out = emit(pid, "dev", dl.first, dl.second, dl.first.key);
                auto& paths = g.groups["worked_example"];
                for (auto& [p, b] : out) {
                    paths.push_back(p);
                    g.files[p] = std::move(b);
                }
            }
        }
        return g;
    } catch (const std::exception& e) {
        return Result<Generated>::fail("theory.fixtures.internal", e.what());
    }
}

// ================================================================ MG-925: version 2 (validity.py build_v2 / write-v2)
// MG-874 relabel (C1-C4) of the committed version 1 dev labels, the we-10c C3 bass correction, amendments A1 (MG-882)
// and A2 (MG-887), the 17 new passages (V4-V12) and the version 2 manifest. Reads committed bytes only.

namespace {

const char* const V1_DEFINITIONS_SHA = "c89e75d8ad9bfc4b3fac3832c6d2a9055f0bce514c21495b20d8357051a6a9a8";
const char* const V1_MANIFEST_SHA = "970ddce905b75e92d78b0433014241fe49676b4934d6c3542c6f7d80776df1b5";
const char* const GENERATOR = "scripts/experiments/validity.py";
const char* const CROSS = "vl.voice_crossing";
const char* const LT = "vl.unresolved_leading_tone";
const char* const S7 = "vl.unresolved_seventh";

struct V2Error : std::runtime_error {
    using std::runtime_error::runtime_error;
};

bool truthy(const Json& j) {
    switch (j.type()) {
        case Json::Type::Null: return false;
        case Json::Type::Bool: return j.asBool();
        case Json::Type::Int: return j.asInt() != 0;
        case Json::Type::Double: return j.asDouble() != 0.0;
        case Json::Type::String: return !j.asString().empty();
        case Json::Type::Array:
        case Json::Type::Object: return j.size() != 0;
    }
    return false;
}

Json parseOrThrow(const std::string& bytes, const std::string& what) {
    auto j = Json::parse(bytes);
    if (!j.ok()) throw V2Error(what + " does not parse as JSON");
    return j.value();
}

bool inList(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }

std::vector<std::string> ruleIds(const Json& expected) {
    std::vector<std::string> out;
    for (const auto& f : expected.asArray()) out.push_back(f["rule_id"].asString());
    return out;
}

// V1: rule-level not-applicable reasons, the first of NA_ORDER that applies.
Json notApplicable(const Json& doc, const std::vector<std::string>& rules) {
    Json out = Json::object();
    for (const auto& r : rules) {
        // reasons in NA_ORDER: no_upper_pair, no_chord_map, no_key, no_phrase_end; the first that applies wins
        std::optional<std::string> reason;
        if (r == "vl.spacing_upper" && doc["voices"].size() < 3) reason = "no_upper_pair";
        if (!reason && (r == LT || r == S7 || r == "cad.type")) {
            if (!truthy(doc["chords"])) reason = "no_chord_map";
            else if (!truthy(doc["key"])) reason = "no_key";
        }
        if (!reason && r == "cad.type" && !truthy(doc["phrase_ends"])) reason = "no_phrase_end";
        if (reason) out[r] = *reason;
    }
    return out;
}

std::vector<std::string> family(const std::string& pid) {
    const auto dash = pid.find('-');
    const auto rest = pid.substr(dash + 1);
    const auto seg = rest.substr(0, rest.find('-'));
    std::string digits;
    for (char ch : seg)
        if (std::isdigit(static_cast<unsigned char>(ch))) digits += ch;
    const int section = std::atoi(digits.c_str());
    if (section >= 3 && section <= 10) {
        std::vector<std::string> vl;
        for (const auto& r : RULES)
            if (startsWith(r, "vl.")) vl.push_back(r);
        return vl;
    }
    return section == 11 ? std::vector<std::string>{"cad.type"} : std::vector<std::string>{"key.estimate"};
}

Json v2Label(const std::string& base, const std::string& defs2, const std::vector<std::string>& changes) {
    Json out = parseOrThrow(base, "a version 1 label");  // a fresh copy (Json shares nested values on copy)
    const Json lab = parseOrThrow(base, "a version 1 label");
    out["schema"] = "mg.theory.fixture_label/2";
    out["definitions_version"] = Json(2);
    out["definitions_sha256"] = defs2;
    out["base_label_sha256"] = sha256Hex(base);
    out["changes"] = strArray(changes);
    out["files"] = Json(JsonObject{{"notes", lab["files"]["notes"]}, {"mgl", Json()}, {"smf", Json()}});
    Json bf = Json::object();
    for (const auto& [k, v] : lab["files"].asObject())
        bf[k] = truthy(v) ? Json(std::string(kV1FixturesDir) + "/dev/" + v.asString()) : Json();
    out["base_files"] = bf;
    JsonArray exp;
    for (const auto& f : lab["expected"].asArray()) {
        Json g = parseOrThrow(f.dump(), "a finding");
        g["definitions_sha256"] = defs2;
        exp.push_back(g);
    }
    out["expected"] = Json(std::move(exp));
    return out;
}

struct A1Row {
    const char* voices;
    int tick;
    const char* severity;
    int pitch;
};
struct A1Fix {
    const char* rule;
    std::vector<A1Row> rows;
};

const std::map<std::string, A1Fix>& labelFixesA1() {
    static const std::map<std::string, A1Fix> m = {
        {"we-3c", {CROSS, {{"U L", 960, "warning", 960}}}},
        {"we-6b", {CROSS, {{"U L", 480, "warning", 480}}}},
        {"hn.crossing_one_onset-chorale-k01min-0087", {CROSS, {{"A T", 960, "warning", 960}}}},
        {"hn.crossing_one_onset-chorale-k04min-0093", {CROSS, {{"S A", 6720, "warning", 960}}}},
        {"hn.crossing_one_onset-two_voice-k00maj-0084", {CROSS, {{"U L", 2400, "warning", 480}}}},
        {"hn.crossing_one_onset-two_voice-k03maj-0090", {CROSS, {{"U L", 960, "warning", 480}}}},
        {"cd.pac_appoggiatura-pop-k04min-0201", {LT, {{"M", 960, "info", 75}, {"M", 4800, "info", 75}}}},
        {"hn.cadence_v_departure-pop-k03maj-0210", {LT, {{"M", 4800, "info", 62}}}},
        {"hn.contrary_octaves-pop-k03min-0043", {LT, {{"M", 2880, "info", 74}}}},
        {"hn.hidden_inner-pop-k05min-0071", {LT, {{"M", 2880, "info", 64}}}},
        {"hn.hidden_upper_step-pop-k03maj-0066", {LT, {{"M", 2880, "info", 74}, {"M", 5760, "info", 74}}}},
        {"hn.lt_line_ends-pop-k02maj-0160", {LT, {{"M", 5760, "info", 73}}}},
        {"hn.lt_non_dominant-pop-k07maj-0163", {LT, {{"M", 5760, "info", 78}}}},
        {"hn.range_on_bound-chorale-k03min-0139", {LT, {{"A", 4800, "warning", 74}}}},
        {"hn.seventh_held_chord_tone-chorale-k00maj-0180", {LT, {{"T", 3840, "warning", 59}}}},
        {"hn.seventh_held_chord_tone-chorale-k01min-0183", {LT, {{"A", 960, "warning", 60}}}},
        {"hn.seventh_held_chord_tone-chorale-k03maj-0186", {LT, {{"S", 3840, "warning", 74}}}},
        {"hn.spacing_bass_pair-pop-k05min-0119", {LT, {{"M", 5760, "info", 76}}}},
        {"hn.spacing_exact_octave-pop-k03maj-0114", {LT, {{"M", 960, "info", 74}, {"M", 5760, "info", 74}}}},
        {"hn.spacing_exact_octave-pop-k05maj-0118", {LT, {{"M", 2880, "info", 76}}}},
        {"hn.seventh_held_chord_tone-chorale-k04min-0189", {S7, {{"A", 2880, "warning", 69}}}},
    };
    return m;
}
const std::set<std::string> LABEL_FIXES_A2 = {"hn.seventh_held_chord_tone-chorale-k00maj-0180",
                                              "hn.seventh_held_chord_tone-chorale-k01min-0183"};

std::vector<std::string> splitWords(const std::string& s) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == ' ') {
            if (!cur.empty()) out.push_back(cur);
            cur.clear();
        } else {
            cur += c;
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

void appendChange(Json& out, const std::string& c) {
    Json ch = parseOrThrow(out["changes"].dump(), "changes");
    ch.push(Json(c));
    out["changes"] = ch;
}

// Amendment A1: add the version 2 findings of LABEL_FIXES_A1 to a relabelled label.
void applyA1(Json& out, const Json& doc, const std::string& defs2) {
    const A1Fix& fix = labelFixesA1().at(out["passage_id"].asString());
    std::vector<std::string> names;
    for (const auto& v : doc["voices"].asArray()) names.push_back(v["name"].asString());
    Json exp = parseOrThrow(out["expected"].dump(), "expected");
    for (const auto& row : fix.rows) {
        const auto vs = splitWords(row.voices);
        std::vector<int> idx;
        for (const auto& v : vs) {
            auto it = std::find(names.begin(), names.end(), v);
            if (it == names.end()) throw V2Error("an amendment A1 voice is not in its passage");
            idx.push_back(static_cast<int>(it - names.begin()));
        }
        Json ev = Json::object();
        if (std::string(fix.rule) == CROSS) {
            ev["persistence_ticks"] = Json(row.pitch);
        } else {
            ev[std::string(fix.rule) == S7 ? "seventh" : "leading_tone"] = Json(row.pitch);
            ev["resolution"] = Json();
            ev["key"] = doc["key"];
        }
        Finding f = mk(fix.rule, vs, idx, row.tick, std::nullopt, ev);
        f.defs = defs2;
        f.severityOverride = std::string(row.severity);
        exp.push(findingJson(f));
    }
    out["expected"] = exp;
    JsonArray absent;
    for (const auto& r : out["expected_absent"].asArray())
        if (r.asString() != fix.rule) absent.push_back(r);
    out["expected_absent"] = Json(std::move(absent));
    appendChange(out, "A1");
}

// C2-C4: the 31 worked examples, the 108 hard negatives and the two cd.pac_appoggiatura passages.
FileMap relabelled(const FileMap& v1Dev, const std::string& defs2) {
    FileMap files;
    for (const auto& [name, base] : v1Dev) {
        if (!endsWith(name, ".label.json")) continue;
        const Json lab = parseOrThrow(base, name);
        const std::string pid = lab["passage_id"].asString();
        const bool isCase = lab["kind"].asString() == "rule" &&
                            lab["construction"]["plant"]["case"].asString() == "cd.pac_appoggiatura";
        const bool we = lab["kind"].asString() == "worked_example";
        const bool hn = truthy(lab["hard_negative"]);
        if (!(we || hn || isCase)) continue;
        const std::string notesName = lab["files"]["notes"].asString();
        auto nit = v1Dev.find(notesName);
        if (nit == v1Dev.end()) throw V2Error("the note list of a relabelled label is missing: " + notesName);
        std::string notes = nit->second;
        Json out;
        if (we) {
            Json doc = parseOrThrow(notes, notesName);
            std::vector<std::string> changes = {"C1", "C2"};
            if (pid == "we-10c") {  // C3: the bass the lowest voice sounds at each span onset
                const JsonArray& low = doc["voices"].asArray().back()["notes"].asArray();
                JsonArray chords;
                for (const auto& chIn : doc["chords"].asArray()) {
                    Json ch = parseOrThrow(chIn.dump(), "a chord span");
                    const std::int64_t t = ch["tick"].asInt();
                    std::optional<std::int64_t> bass;
                    for (const auto& n : low) {
                        if (n["tick"].asInt() <= t && t < n["tick"].asInt() + n["dur"].asInt()) {
                            bass = ((n["pitch"].asInt() % 12) + 12) % 12;
                            break;
                        }
                    }
                    if (!bass) throw V2Error("we-10c: no bass note at a chord onset");
                    ch["bass_pc"] = Json(*bass);
                    const std::string sym = ch["symbol"].asString();
                    ch["symbol"] = sym.substr(0, sym.find('/')) + "/" + NAMES[static_cast<std::size_t>(*bass)];
                    chords.push_back(ch);
                }
                doc["chords"] = Json(std::move(chords));
                notes = dumpsCompact(doc);
                changes.push_back("C3");
            }
            out = v2Label(base, defs2, changes);
            const auto found = ruleIds(lab["expected"]);
            std::vector<std::string> absent;
            for (const auto& r : family(pid))
                if (!inList(found, r)) absent.push_back(r);
            out["expected_absent"] = strArray(absent);
            out["rules_not_applicable"] = notApplicable(doc, RULES);
        } else if (hn) {
            out = v2Label(base, defs2, {"C2"});
            const auto found = ruleIds(lab["expected"]);
            JsonArray absent;
            for (const auto& r : lab["expected_absent"].asArray())
                if (!inList(found, r.asString())) absent.push_back(r);
            out["expected_absent"] = Json(std::move(absent));
        } else {
            out = v2Label(base, defs2, {"C4"});
            out["case_v2"] = "cd.pac_chord_tone_top";
        }
        if (LABEL_FIXES_A2.count(pid)) appendChange(out, "A2");
        else if (labelFixesA1().count(pid)) applyA1(out, parseOrThrow(notes, notesName), defs2);
        files["dev/" + notesName] = notes;
        files["dev/" + pid + ".label.json"] = dumpsCompact(out);
    }
    return files;
}

using NoteLine = std::vector<NoteEv>;

// rows: one (S, A, T, B) tuple per chord onset in `starts` (the last row lasts to the end of bar 2); NP continues the
// previous note; returns the four note lines.
std::vector<NoteLine> blockLines(const std::vector<std::vector<int>>& rows, const std::vector<int>& starts) {
    std::vector<int> ends(starts.begin() + 1, starts.end());
    ends.push_back(2 * BAR);
    std::vector<NoteLine> lines(rows[0].size());
    for (std::size_t k = 0; k < rows.size(); ++k) {
        for (std::size_t v = 0; v < rows[k].size(); ++v) {
            if (rows[k][v] == NP) {
                NoteEv& n = lines[v].back();
                n.dur = ends[k] - n.tick;
            } else {
                lines[v].push_back({starts[k], ends[k] - starts[k], rows[k][v]});
            }
        }
    }
    return lines;
}

struct ChordSpan {
    int tick, dur;
    std::string roman;
};
struct NewExpected {
    std::string rule;
    std::vector<std::string> voices;
    int tick;
    std::optional<std::string> subtype;
    Json evidence;
};
struct NewPassage {
    std::string pid;
    std::vector<std::string> names;
    std::vector<NoteLine> lines;
    std::vector<ChordSpan> chords;
    std::vector<int> ends;
    std::vector<std::string> scored;
    std::vector<NewExpected> expected;
    std::optional<std::string> hn;
    std::vector<std::string> changes;
    std::string texture;
};

Json obj(std::initializer_list<std::pair<const std::string, Json>> kv) { return Json(JsonObject(kv)); }
NoteLine notesOf(std::initializer_list<NoteEv> l) { return NoteLine(l); }

// New passages (V4-V12), in validity.py NEW_PASSAGES order.
std::vector<NewPassage> newPassages() {
    const std::vector<std::string> SATB = {"S", "A", "T", "B"};
    const std::vector<std::string> UL = {"U", "L"};
    const Json NUL;
    std::vector<NewPassage> v;
    v.push_back({"cd.pac_appoggiatura_nct", SATB,
                 {notesOf({{0, 960, 72}, {960, 960, 71}, {1920, 240, 74}, {2160, 1680, 72}}),
                  notesOf({{0, 960, 64}, {960, 960, 62}, {1920, 1920, 64}}),
                  notesOf({{0, 960, 55}, {960, 960, 55}, {1920, 1920, 55}}),
                  notesOf({{0, 960, 48}, {960, 960, 43}, {1920, 1920, 48}})},
                 {{0, 960, "I"}, {960, 960, "V"}, {1920, 1920, "I"}}, {1920},
                 {"cad.type", LT},
                 {{"cad.type", {"S", "B"}, 1920, "PAC",
                   obj({{"iac_reason", Json::array()}, {"none_reason", NUL}, {"top", Json(72)}})}},
                 std::nullopt, {"C4", "C8"}, "chorale"});
    v.push_back({"lt.tied_into_i", SATB,
                 blockLines({{71, 64, 55, 52}, {NP, 62, 55, 43}, {67, 64, 55, 48}}, {0, 960, 1920}),
                 {{0, 960, "iii"}, {960, 960, "V"}, {1920, 1920, "I"}}, {},
                 {LT},
                 {{LT, {"S"}, 0, std::nullopt, obj({{"leading_tone", Json(71)}, {"resolution", Json(67)}})}},
                 std::nullopt, {"C5"}, "chorale"});
    v.push_back({"sv.prepared_unresolved", SATB,
                 blockLines({{74, 65, 57, 50}, {NP, NP, 55, 43}, {72, 67, 55, 48}}, {0, 960, 1920}),
                 {{0, 960, "ii"}, {960, 960, "V7"}, {1920, 1920, "I"}}, {},
                 {S7},
                 {{S7, {"A"}, 0, std::nullopt, obj({{"seventh", Json(65)}, {"resolution", Json(67)}})}},
                 std::nullopt, {"C5"}, "chorale"});
    v.push_back({"sv.prepared_resolved", SATB,
                 blockLines({{74, 65, 57, 50}, {NP, NP, 55, 43}, {72, 64, 55, 48}}, {0, 960, 1920}),
                 {{0, 960, "ii"}, {960, 960, "V7"}, {1920, 1920, "I"}}, {},
                 {S7}, {}, std::nullopt, {"C5"}, "chorale"});
    v.push_back({"vc.crossed_whole", UL,
                 {notesOf({{0, 960, 72}, {960, 960, 71}, {1920, 1920, 64}}),
                  notesOf({{0, 960, 60}, {960, 960, 62}, {1920, 1920, 67}})},
                 {}, {}, {CROSS},
                 {{CROSS, {"U", "L"}, 1920, std::nullopt, obj({{"persistence_ticks", Json(1920)}})}},
                 std::nullopt, {"C6"}, "two_voice"});
    {
        NoteLine u = notesOf({{0, 960, 72}, {960, 960, 71}});
        NoteLine l = notesOf({{0, 960, 60}, {960, 960, 62}});
        for (int k = 0; k < 4; ++k) {
            u.push_back({1920 + 480 * k, 480, 64});
            l.push_back({1920 + 480 * k, 480, 67});
        }
        v.push_back({"vc.crossed_restruck", UL, {u, l}, {}, {}, {CROSS},
                     {{CROSS, {"U", "L"}, 1920, std::nullopt, obj({{"persistence_ticks", Json(1920)}})}},
                     std::nullopt, {"C6"}, "two_voice"});
    }
    v.push_back({"hn.lt_retardation", SATB,
                 {notesOf({{0, 960, 74}, {960, 1200, 71}, {2160, 1680, 72}}),
                  notesOf({{0, 1920, 67}, {1920, 1920, 67}}), notesOf({{0, 1920, 62}, {1920, 1920, 64}}),
                  notesOf({{0, 1920, 43}, {1920, 1920, 48}})},
                 {{0, 1920, "V"}, {1920, 1920, "I"}}, {}, {LT}, {}, std::string("hn.lt_retardation"), {"C8"},
                 "chorale"});
    v.push_back({"hn.seventh_suspended", SATB,
                 {notesOf({{0, 1920, 71}, {1920, 1920, 72}}), notesOf({{0, 2160, 65}, {2160, 1680, 64}}),
                  notesOf({{0, 1920, 62}, {1920, 1920, 60}}), notesOf({{0, 1920, 43}, {1920, 1920, 48}})},
                 {{0, 1920, "V7"}, {1920, 1920, "I"}}, {}, {S7, LT}, {}, std::string("hn.seventh_suspended"),
                 {"C8"}, "chorale"});
    v.push_back({"lt.passing_away", SATB,
                 {notesOf({{0, 960, 71}, {960, 960, 69}, {1920, 1920, 67}}),
                  notesOf({{0, 1920, 62}, {1920, 1920, 64}}), notesOf({{0, 1920, 55}, {1920, 1920, 52}}),
                  notesOf({{0, 1920, 43}, {1920, 1920, 48}})},
                 {{0, 1920, "V"}, {1920, 1920, "I"}}, {}, {LT},
                 {{LT, {"S"}, 0, std::nullopt, obj({{"leading_tone", Json(71)}, {"resolution", NUL}})}},
                 std::nullopt, {"C8"}, "chorale"});
    v.push_back({"cd.top_rest", SATB,
                 {notesOf({{0, 960, 72}, {960, 480, 71}}), notesOf({{0, 960, 64}, {960, 960, 62}, {1920, 1920, 64}}),
                  notesOf({{0, 960, 55}, {960, 960, 55}, {1920, 1920, 55}}),
                  notesOf({{0, 960, 48}, {960, 960, 43}, {1920, 1920, 48}})},
                 {{0, 960, "I"}, {960, 960, "V"}, {1920, 1920, "I"}}, {1920},
                 {"cad.type", LT},
                 {{"cad.type", {"S", "B"}, 1920, "IAC",
                   obj({{"iac_reason", strArray({"no_top"})}, {"none_reason", NUL}, {"top", NUL}})}},
                 std::nullopt, {"C9"}, "chorale"});
    v.push_back({"pf.crossed_pop", {"M", "C1", "C2", "C3", "Bs"},
                 {notesOf({{0, 960, 69}, {960, 960, 79}, {1920, 1920, 76}}),
                  notesOf({{0, 960, 60}, {960, 960, 67}, {1920, 1920, 67}}),
                  notesOf({{0, 960, 53}, {960, 240, 74}, {1200, 720, 62}, {1920, 1920, 64}}),
                  notesOf({{0, 960, 45}, {960, 960, 62}, {1920, 1920, 60}}),
                  notesOf({{0, 960, 41}, {960, 960, 43}, {1920, 1920, 36}})},
                 {{0, 960, "IV"}, {960, 960, "V"}, {1920, 1920, "I"}}, {},
                 {"vl.parallel_fifths", CROSS},
                 {{"vl.parallel_fifths", {"C1", "C2"}, 960, std::nullopt, obj({{"intervals_semitones", intArray({7, -7})}})}},
                 std::nullopt, {"C7", "C10"}, "pop"});
    v.push_back({"pf.beat_2_5", UL,
                 {notesOf({{0, 480, 72}, {480, 240, 74}, {720, 240, 76}, {960, 960, 77}, {1920, 1920, 76}}),
                  notesOf({{0, 480, 60}, {480, 240, 67}, {720, 240, 69}, {960, 960, 62}, {1920, 1920, 60}})},
                 {{0, 3840, "I"}}, {}, {"vl.parallel_fifths"},
                 {{"vl.parallel_fifths", {"U", "L"}, 720, std::nullopt, obj({{"intervals_semitones", intArray({7, 7})}})}},
                 std::nullopt, {"C10"}, "two_voice"});
    v.push_back({"hn.fifths_ornamented", UL,
                 {notesOf({{0, 480, 74}, {480, 480, 76}, {960, 960, 77}, {1920, 1920, 76}}),
                  notesOf({{0, 240, 67}, {240, 240, 65}, {480, 480, 69}, {960, 960, 62}, {1920, 1920, 60}})},
                 {}, {}, {"vl.parallel_fifths"}, {}, std::string("hn.fifths_ornamented"), {"C10"}, "two_voice"});
    v.push_back({"multi.octaves_and_fifths", SATB,
                 blockLines({{72, 67, 60, 48}, {74, 72, 65, 50}, {71, 67, 62, 43}, {72, 64, 60, 48}},
                            {0, 960, 1920, 2880}),
                 {{0, 960, "I"}, {960, 960, "ii"}, {1920, 960, "V"}, {2880, 960, "I"}}, {},
                 {"vl.parallel_fifths", "vl.parallel_octaves_unisons"},
                 {{"vl.parallel_octaves_unisons", {"S", "B"}, 960, std::nullopt,
                   obj({{"intervals_semitones", intArray({24, 24})}})},
                  {"vl.parallel_fifths", {"A", "T"}, 960, std::nullopt, obj({{"intervals_semitones", intArray({7, 7})}})}},
                 std::nullopt, {"C10"}, "chorale"});
    v.push_back({"dp.similar", UL,
                 {notesOf({{0, 960, 77}, {960, 960, 79}, {1920, 1920, 76}}),
                  notesOf({{0, 960, 71}, {960, 960, 72}, {1920, 1920, 72}})},
                 {}, {}, {"vl.dim_to_perfect_fifth"},
                 {{"vl.dim_to_perfect_fifth", {"U", "L"}, 960, std::nullopt, obj({{"intervals_semitones", intArray({6, 7})}})}},
                 std::nullopt, {"C11"}, "two_voice"});
    v.push_back({"hn.dp_contrary", UL,
                 {notesOf({{0, 960, 77}, {960, 960, 79}, {1920, 1920, 76}}),
                  notesOf({{0, 960, 71}, {960, 960, 60}, {1920, 1920, 60}})},
                 {}, {}, {"vl.dim_to_perfect_fifth"}, {}, std::string("hn.dp_contrary"), {"C11"}, "two_voice"});
    v.push_back({"sp.rest_in_run", SATB,
                 {notesOf({{0, 3840, 79}}), notesOf({{0, 960, 64}, {1920, 1920, 64}}), notesOf({{0, 3840, 55}}),
                  notesOf({{0, 3840, 48}})},
                 {{0, 3840, "I"}}, {}, {"vl.spacing_upper"},
                 {{"vl.spacing_upper", {"S", "A"}, 0, std::nullopt, obj({{"run", intArray({0, 1920})}})}},
                 std::nullopt, {"C12"}, "chorale"});
    return v;
}

FileMap newPassageFiles(const NewPassage& sp, const std::string& defs2) {
    const Key cmaj{0, "major"};
    Doc doc;
    doc.passage_id = sp.pid;
    doc.bars = 2;
    for (std::size_t r = 0; r < sp.names.size(); ++r) {
        Voice vo;
        vo.name = sp.names[r];
        vo.rank = static_cast<int>(r);
        vo.profile = "example.open";
        vo.range = profileRange("example.open");
        vo.notes = sp.lines[r];
        doc.voices.push_back(vo);
    }
    for (const auto& c : sp.chords) {
        Chord ch = chord(cmaj, c.roman);
        ch.tick = c.tick;
        ch.dur = c.dur;
        doc.chords.push_back(ch);
    }
    doc.phrase_ends = sp.ends;
    doc.key = cmaj;
    const Json docJ = docJson(doc);
    JsonArray expected;
    std::vector<std::string> found;
    for (const auto& e : sp.expected) {
        std::vector<int> idx;
        for (const auto& v : e.voices)
            idx.push_back(static_cast<int>(std::find(sp.names.begin(), sp.names.end(), v) - sp.names.begin()));
        Json ev = parseOrThrow(e.evidence.dump(), "evidence");
        ev["key"] = obj({{"tonic_pc", Json(0)}, {"mode", Json("major")}});
        Finding f = mk(e.rule, e.voices, idx, e.tick, e.subtype, ev);
        f.defs = defs2;
        f.severityOverride = e.rule == "cad.type" ? std::string("info") : std::string("warning");
        expected.push_back(findingJson(f));
        found.push_back(e.rule);
    }
    std::vector<std::string> absent;
    for (const auto& r : sp.scored)
        if (!inList(found, r)) absent.push_back(r);
    std::vector<std::string> v2rules = RULES;
    v2rules.push_back("vl.dim_to_perfect_fifth");
    JsonObject label{{"schema", Json("mg.theory.fixture_label/2")},
                     {"definitions_version", Json(2)},
                     {"definitions_sha256", Json(defs2)},
                     {"passage_id", Json(sp.pid)},
                     {"kind", Json("rule")},
                     {"split", Json("dev")},
                     {"texture", Json(sp.texture)},
                     {"length_bars", Json(2)},
                     {"construction_key", obj({{"tonic_pc", Json(0)}, {"mode", Json("major")}})},
                     {"seed", Json()},
                     {"derived_from_existing_piece", Json(false)},
                     {"construction", obj({{"source", Json(kV2DefinitionsPath)}, {"changes", strArray(sp.changes)}})},
                     {"changes", strArray(sp.changes)},
                     {"hard_negative", optStr(sp.hn)},
                     {"scored_rules", strArray(sp.scored)},
                     {"expected", Json(std::move(expected))},
                     {"expected_absent", strArray(absent)},
                     {"rules_not_applicable", notApplicable(docJ, v2rules)},
                     {"files", obj({{"notes", Json(sp.pid + ".notes.json")}, {"mgl", Json()}, {"smf", Json()}})}};
    return {{"dev/" + sp.pid + ".notes.json", dumpsCompact(docJ)}, {"dev/" + sp.pid + ".label.json", dumpsCompact(Json(std::move(label)))}};
}

}  // namespace

Result<FileMap> generateV2(const V2Inputs& in) {
    try {
        FileMap files = relabelled(in.v1Dev, in.definitionsV2Sha256);
        const auto passages = newPassages();
        for (const auto& sp : passages)
            for (auto& [p, b] : newPassageFiles(sp, in.definitionsV2Sha256)) files[p] = b;
        std::map<std::string, std::string> hashes;
        Json fileHashes = Json::object();
        std::int64_t labels = 0, notes = 0, relabelledCount = 0;
        for (const auto& [p, b] : files) {
            hashes[p] = sha256Hex(b);
            fileHashes[p] = hashes[p];
            if (endsWith(p, ".notes.json")) ++notes;
            if (endsWith(p, ".label.json")) {
                ++labels;
                if (parseOrThrow(b, p).contains("base_label_sha256")) ++relabelledCount;
            }
        }
        Json manifest = obj(
            {{"schema", Json("mg.theory.fixture_manifest/2")},
             {"definitions", obj({{"v1", obj({{"path", Json(DEFINITIONS)}, {"sha256", Json(V1_DEFINITIONS_SHA)}})},
                                  {"v2", obj({{"path", Json(kV2DefinitionsPath)}, {"sha256", Json(in.definitionsV2Sha256)}})}})},
             {"amendments", obj({{"A1", obj({{"path", Json(kV2Amendment1Path)}, {"sha256", Json(in.amendment1Sha256)}})},
                                 {"A2", obj({{"path", Json(kV2Amendment2Path)}, {"sha256", Json(in.amendment2Sha256)}})}})},
             {"base_manifest_sha256", Json(V1_MANIFEST_SHA)},
             {"generator", obj({{"path", Json(GENERATOR)}, {"action", Json("theory write-v2")}})},
             {"files", fileHashes},
             {"set_sha256", Json(setHash(hashes))},
             {"counts", obj({{"labels", Json(labels)},
                             {"notes", Json(notes)},
                             {"relabelled", Json(relabelledCount)},
                             {"notes_corrected", Json(1)},
                             {"new_passages", Json(static_cast<std::int64_t>(passages.size()))}})}});
        files["manifest.json"] = dumpsIndent1(manifest);
        return files;
    } catch (const std::exception& e) {
        return Result<FileMap>::fail("theory.fixtures.input", e.what());
    }
}

// ================================================================ MG-926: check, write-manifest, check-definitions
// validity.py label_problems, key_label_problems, count_problems, summary, check, self_test_check, write_manifest,
// pearson_scores and definitions_problems / check_definitions, with the same problem strings in the same order.

namespace {

const std::vector<std::string> NAMED_NEAR_MISSES = {"hn.contrary_fifths",           "hn.fifths_across_rest",
                                                    "hn.fifth_to_twelfth_contrary", "hn.static_doubled_octave",
                                                    "hn.inner_lt_descends",         "hn.crossing_one_onset",
                                                    "hn.spacing_exact_octave"};

int i32(const Json& j) { return static_cast<int>(j.asInt()); }

Doc docFromJson(const Json& j) {
    Doc d;
    d.passage_id = j["passage_id"].asString();
    d.bars = i32(j["bars"]);
    for (const auto& v : j["voices"].asArray()) {
        Voice vo;
        vo.name = v["name"].asString();
        vo.rank = i32(v["rank"]);
        vo.profile = v["profile"].asString();
        vo.range = {i32(v["range"].asArray().at(0)), i32(v["range"].asArray().at(1))};
        for (const auto& n : v["notes"].asArray()) vo.notes.push_back({i32(n["tick"]), i32(n["dur"]), i32(n["pitch"])});
        d.voices.push_back(vo);
    }
    for (const auto& c : j["chords"].asArray()) {
        Chord ch;
        ch.roman = c["roman"].asString();
        ch.root_pc = i32(c["root_pc"]);
        for (const auto& p : c["pcs"].asArray()) ch.pcs.push_back(i32(p));
        ch.bass_pc = i32(c["bass_pc"]);
        ch.seventh_pc = c["seventh_pc"].isNull() ? -1 : i32(c["seventh_pc"]);
        ch.symbol = c["symbol"].asString();
        ch.tick = i32(c["tick"]);
        ch.dur = i32(c["dur"]);
        d.chords.push_back(ch);
    }
    for (const auto& p : j["phrase_ends"].asArray()) d.phrase_ends.push_back(i32(p));
    if (j["key"].isObject()) d.key = Key{i32(j["key"]["tonic_pc"]), j["key"]["mode"].asString()};
    return d;
}

// match_key of a finding in JSON form (the same string as matchKey of a detector finding)
std::string jsonMatchKey(const Json& f) {
    Finding g;
    g.rule = f["rule_id"].asString();
    if (f["subtype"].isString()) g.subtype = f["subtype"].asString();
    for (const auto& v : f["voices"].asArray()) g.voices.push_back(v.asString());
    g.tick = i32(f["tick"]);
    g.evidence = f["evidence"];
    return matchKey(g);
}

std::string notesPathOf(const std::string& labelPath) {
    return labelPath.substr(0, labelPath.size() - std::string(".label.json").size()) + ".notes.json";
}

std::set<int> collectionOf(int tonic, const std::string& mode) {
    std::set<int> s;
    for (int dd : scaleOf(mode)) s.insert(pmod(tonic + dd, 12));
    return s;
}

std::vector<std::string> keyLabelProblems(const Json& lab, const Json& doc) {
    const std::string pid = lab["passage_id"].asString();
    const Json& c = lab["construction"];
    const Json& ev = lab["expected"].asArray().at(0)["evidence"];
    std::array<std::int64_t, 12> durs{};
    std::set<int> pcs;
    for (const auto& v : doc["voices"].asArray())
        for (const auto& nt : v["notes"].asArray()) {
            const int pc = pmod(i32(nt["pitch"]), 12);
            durs[static_cast<std::size_t>(pc)] += nt["dur"].asInt();
            pcs.insert(pc);
        }
    const auto subset = [&](const std::set<int>& coll) {
        for (int p : pcs)
            if (!coll.count(p)) return false;
        return true;
    };
    std::vector<std::string> bad;
    const Json& k = ev["construction_key"];
    const std::string cls_ = truthy(c["key_class"]) ? c["key_class"].asString() : std::string("K1");
    if (lab["kind"].asString() == "contradiction") {
        const Json& nk = c["notes_key"];
        const Json& ck = c["chord_map_key"];
        if (!(k == nk) || nk == ck) bad.push_back("contradiction keys");
        const Key ckey{i32(ck["tonic_pc"]), ck["mode"].asString()};
        std::vector<std::vector<int>> want, got;
        for (const auto& r : c["progression"].asArray()) want.push_back(chord(ckey, toMajor(r.asString())).pcs);
        for (const auto& ch : doc["chords"].asArray()) {
            std::vector<int> p;
            for (const auto& x : ch["pcs"].asArray()) p.push_back(i32(x));
            got.push_back(p);
        }
        if (got != want) bad.push_back("chord map not in the chord-map key");
    }
    const int kt = i32(k["tonic_pc"]);
    const std::string km = k["mode"].asString();
    if (cls_ == "K1" || cls_ == "K2" || cls_ == "K3") {
        std::set<int> coll = collectionOf(kt, km);
        if (km == "minor") coll.insert(pmod(kt + 10, 12));
        if (!subset(coll)) bad.push_back("pitch outside the key collection");
        bool acc = false;
        for (const auto& a : ev["acceptable"].asArray()) acc = acc || a == k;
        if (!acc) bad.push_back("key not acceptable");
    }
    if (lab["kind"].asString() == "key" && (cls_ == "K1" || cls_ == "K3" || cls_ == "K4") &&
        doc["chords"].asArray().back()["root_pc"].asInt() != kt)
        bad.push_back("final chord not on the tonic");
    if (cls_ == "K4" && !subset(collectionOf(kt, km))) bad.push_back("pitch outside the mode");
    if (cls_ == "K5") {
        const int a = i32(ev["acceptable"].asArray().at(0)["tonic_pc"]);
        const int b = i32(ev["acceptable"].asArray().at(1)["tonic_pc"]);
        if (durs[static_cast<std::size_t>(a)] != durs[static_cast<std::size_t>(b)] || !subset(collectionOf(a, "major")))
            bad.push_back("relative pair durations or collection");
    }
    if (cls_ == "K6") {
        std::vector<std::int64_t> used;
        for (auto dd : durs)
            if (dd) used.push_back(dd);
        const std::set<std::int64_t> distinct(used.begin(), used.end());
        const std::string control = c["control"].asString();
        if (distinct.size() != 1 || (control == "chromatic" && used.size() != 12) ||
            (control == "pentatonic" && used.size() != 5))
            bad.push_back("control durations");
    }
    std::vector<std::string> out;
    for (const auto& b : bad) out.push_back("key label disagrees with its notes (" + b + "): " + pid);
    return out;
}

std::vector<std::string> labelProblemsSeq(const FileMap& files, const std::vector<std::string>& paths) {
    std::vector<std::string> probs;
    for (const auto& path : paths) {
        auto lj = Json::parse(files.at(path));
        if (!lj.ok()) {
            probs.push_back("label does not parse: " + path);
            continue;
        }
        const Json& lab = lj.value();
        const std::string pid = lab["passage_id"].asString();
        auto nit = files.find(notesPathOf(path));
        if (nit == files.end()) {
            probs.push_back("label without its note list: " + pid);
            continue;
        }
        auto dj = Json::parse(nit->second);
        if (!dj.ok()) {
            probs.push_back("note list does not parse: " + pid);
            continue;
        }
        const Json& doc = dj.value();
        const Json& derived = lab["derived_from_existing_piece"];
        if (!(derived.isBool() && !derived.asBool())) probs.push_back("label claims an existing piece: " + pid);
        const std::string kind = lab["kind"].asString();
        if (kind == "rule") {
            const Json& plant = lab["construction"]["plant"];
            const std::string prule = plant["rule"].asString();
            for (const auto& f : lab["expected"].asArray()) {
                const std::int64_t tick = f["tick"].asInt();
                const bool barBeat = f["bar"].asInt() == tick / BAR + 1 &&
                                     f["beat"].asDouble() == static_cast<double>(tick % BAR) / PPQ + 1.0;
                if (f["rule_id"].asString() != prule || f["label_source"].asString() != "construction" || !barBeat)
                    probs.push_back("label disagrees with its construction: " + pid);
            }
            const bool tendency = prule == LT || prule == S7;
            if (plant["polarity"].asString() == "positive") {
                const JsonArray& exp = lab["expected"].asArray();
                bool ok = exp.size() == 1 &&
                          (exp[0]["voices"] == plant["voices"] || prule == "vl.hidden_outer" || prule == "cad.type") &&
                          (exp[0]["tick"].asInt() == plant["tick"].asInt() || tendency);
                if (tendency && ok)
                    ok = plant["tick"].asInt() - 2 * PPQ <= exp[0]["tick"].asInt() &&
                         exp[0]["tick"].asInt() < plant["tick"].asInt();
                if (!ok) probs.push_back("label disagrees with its construction: " + pid);
            } else {
                bool bad = !truthy(lab["hard_negative"]);
                if (!bad)
                    for (const auto& f : lab["expected"].asArray())
                        if (f["rule_id"].asString() != "cad.type" || !(f["subtype"] == Json("none")) ||
                            !(f["evidence"]["none_reason"] == plant["params"]["none_reason"]))
                            bad = true;
                if (bad) probs.push_back("label disagrees with its construction: " + pid);
            }
        }
        if (kind == "rule" || kind == "worked_example") {
            std::vector<std::string> a, b;
            for (const auto& f : detect(docFromJson(doc))) a.push_back(matchKey(f));
            for (const auto& f : lab["expected"].asArray()) b.push_back(jsonMatchKey(f));
            std::sort(a.begin(), a.end());
            std::sort(b.begin(), b.end());
            if (a != b) probs.push_back("unplanted or missing instance (detector differs from the label): " + pid);
        } else if (kind == "key" || kind == "contradiction") {
            for (auto& p : keyLabelProblems(lab, doc)) probs.push_back(std::move(p));
        }
    }
    return probs;
}

std::vector<Json> labelsOf(const FileMap& files) {
    std::vector<Json> out;
    for (const auto& [p, b] : files)
        if (endsWith(p, ".label.json")) {
            auto j = Json::parse(b);
            if (j.ok()) out.push_back(j.value());
        }
    return out;
}

// Python repr of a str and of a list of str (the self-test messages quote validity.py's `got` lists)
std::string pyRepr(const std::string& s) {
    const char q = (s.find('\'') != std::string::npos && s.find('"') == std::string::npos) ? '"' : '\'';
    std::string out(1, q);
    for (char c : s) {
        if (c == '\\' || c == q) out += '\\';
        out += c;
    }
    return out + q;
}

std::string pyList(const std::vector<std::string>& v, std::size_t limit = SIZE_MAX) {
    std::string out = "[";
    for (std::size_t i = 0; i < v.size() && i < limit; ++i) out += (i ? ", " : "") + pyRepr(v[i]);
    return out + "]";
}

Json summaryOf(const std::vector<Json>& labels) {
    std::map<std::string, std::int64_t> out;
    for (const auto& lab : labels) {
        const std::string kind = lab["kind"].asString();
        std::string key;
        if (kind == "rule") {
            const Json& plant = lab["construction"]["plant"];
            key = "rule/" + plant["rule"].asString() + "/" + (plant["polarity"].asString() == "positive" ? "pos" : "neg") +
                  "/" + plant["case"].asString();
        } else if (kind == "key") {
            key = "key/" + lab["construction"]["key_class"].asString() + "/" + std::to_string(lab["length_bars"].asInt());
        } else {
            key = kind + (kind == "contradiction" ? "/" + lab["construction"]["case"].asString() : std::string());
        }
        ++out[key];
    }
    Json j = Json::object();
    for (const auto& [k, n] : out) j[k] = Json(n);
    return j;
}

using Profile = std::array<double, 12>;

const Profile& profileOf(bool temperley, int m) {
    static const Profile kk[2] = {{6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88},
                                  {6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17}};
    static const Profile tp[2] = {{5.0, 2.0, 3.5, 2.0, 4.5, 4.0, 2.0, 4.5, 2.0, 3.5, 1.5, 4.0},
                                  {5.0, 2.0, 3.5, 4.5, 2.0, 4.0, 2.0, 4.5, 3.5, 2.0, 1.5, 4.0}};
    return temperley ? tp[m] : kk[m];
}

struct Score {
    double r;
    int tonic;
    std::string mode;
};

double pearsonR(const Profile& a, const Profile& b) {
    double sa = 0, sb = 0;
    for (double p : a) sa += p;
    for (double q : b) sb += q;
    const double ma = sa / 12, mb = sb / 12;
    double va = 0, vb = 0, cov = 0;
    for (double p : a) va += (p - ma) * (p - ma);
    for (double q : b) vb += (q - mb) * (q - mb);
    const double den = std::sqrt(va * vb);
    for (std::size_t i = 0; i < 12; ++i) cov += (a[i] - ma) * (b[i] - mb);
    return cov / den;
}

// pearson_scores (definitions section 12): the 24 keys, best first; ties within 1e-9 of the best ordered lowest tonic,
// major first (decision D7). Used only to recompute the key worked example of the definitions text.
std::vector<Score> pearsonScores(const Profile& x, bool temperley) {
    std::vector<Score> out;
    for (int t = 0; t < 12; ++t)
        for (int m = 0; m < 2; ++m) {
            const Profile& prof = profileOf(temperley, m);
            Profile rot{};
            for (int i = 0; i < 12; ++i) rot[static_cast<std::size_t>(i)] = prof[static_cast<std::size_t>(pmod(i - t, 12))];
            out.push_back({pearsonR(x, rot), t, m == 0 ? "major" : "minor"});
        }
    double best = out[0].r;
    for (const auto& s : out) best = std::max(best, s.r);
    std::stable_sort(out.begin(), out.end(), [&](const Score& a, const Score& b) {
        const bool la = a.r < best - 1e-9, lb = b.r < best - 1e-9;
        if (la != lb) return !la;
        const double ka = la ? -a.r : 0, kb = lb ? -b.r : 0;
        if (ka != kb) return ka < kb;
        if (a.tonic != b.tonic) return a.tonic < b.tonic;
        return (a.mode != "major") < (b.mode != "major");
    });
    return out;
}

std::string f4(double v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.4f", v);
    return buf;
}

std::vector<std::string> splitOn(const std::string& s, const std::string& sep) {
    std::vector<std::string> out;
    std::size_t start = 0;
    for (;;) {
        const auto at = s.find(sep, start);
        if (at == std::string::npos) {
            out.push_back(s.substr(start));
            return out;
        }
        out.push_back(s.substr(start, at - start));
        start = at + sep.size();
    }
}

std::string firstLine(const std::string& s) { return s.substr(0, s.find('\n')); }

Json copyJson(const Json& j) { return Json::parse(j.dump()).value(); }

void append(std::vector<std::string>& to, std::vector<std::string> from) {
    for (auto& p : from) to.push_back(std::move(p));
}

}  // namespace

std::vector<std::string> labelProblems(const FileMap& files, int threads) {
    std::vector<std::string> paths;
    for (const auto& [p, b] : files)
        if (endsWith(p, ".label.json")) paths.push_back(p);
    threads = std::max(1, std::min(threads, 4));
    std::vector<std::vector<std::string>> chunks;
    for (std::size_t k = 0; k < paths.size(); k += 256)
        chunks.emplace_back(paths.begin() + static_cast<std::ptrdiff_t>(k),
                            paths.begin() + static_cast<std::ptrdiff_t>(std::min(paths.size(), k + 256)));
    std::vector<std::vector<std::string>> results(chunks.size());
    std::size_t next = 0;
    std::mutex mu;
    const auto worker = [&]() {
        for (;;) {
            std::size_t i = 0;
            {
                std::lock_guard<std::mutex> lock(mu);
                if (next >= chunks.size()) return;
                i = next++;
            }
            results[i] = labelProblemsSeq(files, chunks[i]);
        }
    };
    std::vector<std::thread> pool;
    for (int t = 1; t < threads; ++t) pool.emplace_back(worker);
    worker();
    for (auto& t : pool) t.join();
    std::vector<std::string> out;
    for (auto& r : results) append(out, std::move(r));
    return out;
}

std::vector<std::string> countProblems(const FileMap& files, const std::string& split) {
    std::vector<std::string> probs;
    std::map<std::string, int> pos, neg;
    for (const auto& r : RULES) pos[r] = neg[r] = 0;
    std::set<std::string> named;
    int keys = 0;
    for (const auto& lab : labelsOf(files)) {
        if (lab["kind"].asString() == "rule") {
            const std::string rule = lab["construction"]["plant"]["rule"].asString();
            if (truthy(lab["hard_negative"])) {
                ++neg[rule];
                named.insert(lab["hard_negative"].asString());
            } else {
                ++pos[rule];
            }
        } else if (lab["kind"].asString() == "key") {
            ++keys;
        }
    }
    const int minimum = split == "test" ? 200 : 1;
    const std::string tail = " (" + split + " split, minimum " + std::to_string(minimum) + ")";
    for (const auto& r : RULES) {
        if (neg[r] == 0)
            probs.push_back("rule without hard negatives: " + r + " (" + split + " split)");
        else if (neg[r] < minimum)
            probs.push_back("too few hard negatives: " + r + " has " + std::to_string(neg[r]) + tail);
        if (pos[r] < minimum) probs.push_back("too few positives: " + r + " has " + std::to_string(pos[r]) + tail);
    }
    for (const auto& hn : NAMED_NEAR_MISSES)
        if (!named.count(hn)) probs.push_back("named near miss missing: " + hn + " (" + split + " split)");
    if (split == "test" && keys != 4320) probs.push_back("key passages: " + std::to_string(keys) + ", expected 4320");
    return probs;
}

std::vector<std::string> checkV1(const FileMap& committed, const Json& manifest, const std::string& defs, bool regenerate,
                                 int threads) {
    std::vector<std::string> probs;
    if (manifest["definitions"]["sha256"].asString() != defs)
        probs.push_back("definitions sha256 differs from the manifest (the frozen spec changed)");
    std::map<std::string, std::string> listed, devFiles;
    for (const auto& [p, h] : manifest["dev"]["files"].asObject()) {
        listed[p.substr(4)] = h.asString();
        devFiles[p] = h.asString();
    }
    std::set<std::string> names;
    for (const auto& [n, b] : committed) names.insert(n);
    for (const auto& [n, h] : listed) names.insert(n);
    for (const auto& name : names) {
        auto c = committed.find(name);
        auto l = listed.find(name);
        if (l == listed.end()) probs.push_back("unlisted fixture file: dev/" + name);
        else if (c == committed.end()) probs.push_back("missing fixture file: dev/" + name);
        else if (sha256Hex(c->second) != l->second) probs.push_back("fixture file changed: dev/" + name);
    }
    if (setHash(devFiles) != manifest["dev"]["set_sha256"].asString()) probs.push_back("dev set hash differs from the manifest");
    append(probs, labelProblems(committed, threads));
    append(probs, countProblems(committed, "dev"));
    if (!regenerate) return probs;
    auto dev = generateV1("dev", defs, threads);
    if (!dev.ok()) {
        probs.push_back("dev split could not be regenerated: " + dev.error().message);
        return probs;
    }
    const FileMap& df = dev.value().files;
    std::set<std::string> all;  // set(dev) | set(committed)
    for (const auto& [n, b] : df) all.insert(n);
    for (const auto& [n, b] : committed) all.insert(n);
    for (const auto& name : all) {
        auto a = df.find(name);
        auto b = committed.find(name);
        if (a == df.end() || b == committed.end() || a->second != b->second)
            probs.push_back("dev file differs from its regeneration: dev/" + name);
    }
    auto test = generateV1("test", defs, threads);
    if (!test.ok()) {
        probs.push_back("test split could not be regenerated: " + test.error().message);
        return probs;
    }
    const Generated& g = test.value();
    std::map<std::string, std::string> hashes;
    for (const auto& [p, b] : g.files) hashes[p] = sha256Hex(b);
    const Json& want = manifest["test"]["groups"];
    for (const auto& [name, paths] : g.groups) {
        std::map<std::string, std::string> h;
        for (const auto& p : paths) h[p] = hashes.at(p);
        const Json& w = want[name];
        if (!w.isObject() || w["sha256"].asString() != setHash(h) || w["files"].asInt() != static_cast<std::int64_t>(paths.size()))
            probs.push_back("test group differs from the manifest: " + name);
    }
    for (const auto& [name, w] : want.asObject())
        if (!g.groups.count(name)) probs.push_back("test group missing: " + name);
    if (setHash(hashes) != manifest["test"]["set_sha256"].asString()) probs.push_back("test set hash differs from the manifest");
    append(probs, labelProblems(g.files, threads));
    append(probs, countProblems(g.files, "test"));
    return probs;
}

std::vector<std::string> selfTestCheck(const FileMap& src, const Json& manifest, const std::string& defs) {
    std::vector<std::string> failures;
    const auto first = [](const FileMap& d, const std::string& prefix, const std::string& suffix) {
        for (const auto& [n, b] : d)
            if (startsWith(n, prefix) && endsWith(n, suffix)) return n;
        throw V2Error("self-test: no file " + prefix + "*" + suffix);
    };
    const auto expect = [&](const std::string& name, const std::function<void(FileMap&, Json&)>& mutate,
                            const std::string& needle, const Json* man) {
        FileMap d = src;
        Json m = copyJson(man ? *man : manifest);
        try {
            mutate(d, m);
        } catch (const std::exception& e) {
            failures.push_back("self-test " + name + ": " + e.what());
            return;
        }
        const auto got = checkV1(d, m, defs, false, 4);
        for (const auto& gtxt : got)
            if (gtxt.find(needle) != std::string::npos) return;
        failures.push_back("self-test " + name + ": expected '" + needle + "', got " + pyList(got, 3));
    };
    // the first finding of a label, replaced through copies (Json values share nested storage)
    const auto editFirstFinding = [](Json& lab, const std::function<void(Json&)>& edit) {
        Json exp = copyJson(lab["expected"]);
        Json f0 = copyJson(exp.asArray().at(0));
        edit(f0);
        exp.mutArray()[0] = f0;
        lab["expected"] = exp;
    };
    expect("moved label", [&](FileMap& d, Json& m) {
        const std::string p = first(d, "pf.step-", ".label.json");
        Json lab = Json::parse(d[p]).value();
        editFirstFinding(lab, [](Json& f) {
            f["tick"] = Json(f["tick"].asInt() + 480);
            f["beat"] = Json(f["beat"].asDouble() + 1);
        });
        d[p] = dumpsCompact(lab);
        Json files = copyJson(m["dev"]["files"]);
        files["dev/" + p] = sha256Hex(d[p]);
        Json dev = copyJson(m["dev"]);
        dev["files"] = files;
        m["dev"] = dev;
    }, "label disagrees with its construction", nullptr);
    expect("rule without hard negatives", [&](FileMap& d, Json&) {
        for (auto it = d.begin(); it != d.end();) {
            bool drop = false;
            if (endsWith(it->first, ".label.json")) {
                const Json lab = Json::parse(it->second).value();
                drop = lab["kind"].asString() == "rule" && lab["construction"]["plant"]["rule"].asString() == "vl.range" &&
                       truthy(lab["hard_negative"]);
            }
            it = drop ? d.erase(it) : std::next(it);
        }
    }, "rule without hard negatives: vl.range", nullptr);
    expect("changed fixture byte", [&](FileMap& d, Json&) {
        std::string& b = d[first(d, "", ".mid")];
        b[b.size() - 5] = static_cast<char>(b[b.size() - 5] ^ 1);
    }, "fixture file changed: dev/", nullptr);
    expect("unlisted file", [&](FileMap& d, Json&) { d["extra.label.json"] = d[first(d, "pf.step-", ".label.json")]; },
           "unlisted fixture file: dev/extra.label.json", nullptr);
    expect("key label in a wrong key", [&](FileMap& d, Json&) {
        const std::string p = first(d, "key-k1-", ".label.json");
        Json lab = Json::parse(d[p]).value();
        editFirstFinding(lab, [](Json& f) {
            Json ev = copyJson(f["evidence"]);
            const Json ck = copyJson(ev["construction_key"]);
            ev["construction_key"] =
                Json(JsonObject{{"tonic_pc", Json(pmod(i32(ck["tonic_pc"]) + 1, 12))}, {"mode", ck["mode"]}});
            f["evidence"] = ev;
        });
        d[p] = dumpsCompact(lab);
    }, "key label disagrees with its notes", nullptr);
    expect("unplanted instance", [&](FileMap& d, Json&) {
        const std::string p = first(d, "hn.contrary_fifths-two_voice-", ".notes.json");
        Json doc = Json::parse(d[p]).value();
        Json voices = copyJson(doc["voices"]);
        JsonArray notes;
        for (const auto& nt : voices.asArray().at(0)["notes"].asArray()) {
            Json n = copyJson(nt);
            n["pitch"] = Json(n["pitch"].asInt() - 12);
            notes.push_back(n);
        }
        voices.mutArray()[1]["notes"] = Json(std::move(notes));
        doc["voices"] = voices;
        d[p] = dumpsCompact(doc);
    }, "unplanted or missing instance", nullptr);
    Json changed = copyJson(manifest);
    changed["definitions"] = Json(JsonObject{{"path", Json(DEFINITIONS)}, {"sha256", Json(std::string(64, '0'))}});
    expect("definitions changed", [](FileMap&, Json&) {}, "definitions sha256 differs", &changed);
    return failures;
}

Result<FileMap> writeManifestV1(const Json& old, const std::string& defs, int threads) {
    if (old["definitions"]["sha256"].asString() != defs)
        return Result<FileMap>::fail("theory.fixtures.refused",
                                     "the definitions changed after the freeze; refusing to write the manifest");
    auto dev = generateV1("dev", defs, threads);
    if (!dev.ok()) return Result<FileMap>(dev.error());
    auto test = generateV1("test", defs, threads);
    if (!test.ok()) return Result<FileMap>(test.error());
    const FileMap& df = dev.value().files;
    const FileMap& tf = test.value().files;
    std::vector<std::string> probs = labelProblems(df, threads);
    append(probs, countProblems(df, "dev"));
    append(probs, labelProblems(tf, threads));
    append(probs, countProblems(tf, "test"));
    if (!probs.empty()) {
        std::string msg = "refusing to write the manifest: ";
        for (std::size_t i = 0; i < probs.size() && i < 50; ++i) msg += (i ? "; " : "") + probs[i];
        return Result<FileMap>::fail("theory.fixtures.refused", msg);
    }
    FileMap out;
    Json devFiles = Json::object();
    std::map<std::string, std::string> devHashes, testHashes;
    for (const auto& [p, b] : df) {
        out["dev/" + p] = b;
        devHashes["dev/" + p] = sha256Hex(b);
        devFiles["dev/" + p] = devHashes["dev/" + p];
    }
    for (const auto& [p, b] : tf) testHashes[p] = sha256Hex(b);
    Json groups = Json::object();
    for (const auto& [g, ps] : test.value().groups) {
        std::map<std::string, std::string> h;
        for (const auto& p : ps) h[p] = testHashes.at(p);
        groups[g] = Json(JsonObject{{"files", Json(static_cast<std::int64_t>(ps.size()))}, {"sha256", Json(setHash(h))}});
    }
    const Json manifest(JsonObject{
        {"schema", Json("mg.theory.fixture_manifest/1")},
        {"definitions", old["definitions"]},
        {"generator", old["generator"]},
        {"seed_family", Json(static_cast<std::int64_t>(SEED_FAMILY))},
        {"seed_offsets", Json(JsonObject{{"dev", Json(0)}, {"test", Json(500000)}})},
        {"counts", Json(JsonObject{{"dev", summaryOf(labelsOf(df))}, {"test", summaryOf(labelsOf(tf))}})},
        {"dev", Json(JsonObject{{"committed", Json(true)}, {"files", devFiles}, {"set_sha256", Json(setHash(devHashes))}})},
        {"test", Json(JsonObject{{"committed", Json(false)},
                                 {"regenerate", old["test"]["regenerate"]},
                                 {"groups", groups},
                                 {"set_sha256", Json(setHash(testHashes))}})}});
    out["manifest.json"] = dumpsIndent1(manifest);
    return out;
}

std::vector<std::string> definitionsProblems(const std::string& text, const std::string& manifestSha,
                                             const std::string& actualSha) {
    std::vector<std::string> probs;
    if (actualSha != manifestSha)
        probs.push_back("definitions sha256 " + actualSha + " differs from the manifest " + manifestSha +
                        " (the frozen spec changed)");
    const auto parts = splitOn(text, "\n## ");
    std::vector<std::string> sections = RULES;
    sections.push_back("key.estimate");
    for (const auto& rid : sections) {
        const std::string tag = "`" + rid + "`";
        const std::string* sec = nullptr;
        for (const auto& p : parts)
            if (firstLine(p).find(tag) != std::string::npos) {
                sec = &p;
                break;
            }
        if (!sec) {
            probs.push_back("rule section missing: " + rid);
            continue;
        }
        std::string src;
        for (const auto& ln : splitOn(*sec, "\n\n"))
            if (startsWith(ln, "**Sources.**")) {
                src = ln;
                break;
            }
        if (src.find('[') == std::string::npos || src.find(']') == std::string::npos)
            probs.push_back("rule without a cited source: " + rid);
        if (sec->find("**Worked example") == std::string::npos) probs.push_back("rule without a worked example: " + rid);
    }
    const auto counts = [](std::initializer_list<int> pcsIn, int extraPc, int extra) {
        Profile a{};
        for (int pc : pcsIn) a[static_cast<std::size_t>(pc)] += 1;
        if (extraPc >= 0) a[static_cast<std::size_t>(extraPc)] += extra;
        return a;
    };
    const Profile x = {3, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1};
    const auto kk = pearsonScores(x, false), tp = pearsonScores(x, true);
    const auto tm = pearsonScores(counts({9, 11, 0, 2, 4, 5, 7}, 9, 2), true);
    const auto tc = pearsonScores(counts({0}, -1, 0), true);              // 12c: only C
    const auto tg = pearsonScores(counts({9, 11, 0, 2, 4, 6}, 7, 3), false);  // 12d: G major scale, final G for 2 beats
    const std::vector<std::string> want = {f4(kk[0].r), f4(kk[1].r), f4(kk[0].r - kk[1].r), f4(tp[0].r), f4(tp[1].r),
                                           f4(tm[0].r), f4(tm[1].r), f4(tc[0].r), f4(tg[0].r), f4(tg[1].r)};
    const auto is = [](const Score& s, int t, const char* m) { return s.tonic == t && s.mode == m; };
    if (!(is(kk[0], 0, "major") && is(kk[1], 9, "minor")) || std::abs(tm[1].r - tm[2].r) > 1e-9 ||
        !is(tc[0], 0, "major") || !is(tc[1], 0, "minor") || std::abs(tc[0].r - tc[1].r) > 1e-9 ||
        !(is(tg[0], 7, "major") && is(tg[1], 4, "minor")))
        probs.push_back("key worked example: recomputed keys differ from the text");
    std::string keySec;
    for (const auto& p : parts)
        if (firstLine(p).find("`key.estimate`") != std::string::npos) {
            keySec = p;
            break;
        }
    for (const auto& w : want)
        if (keySec.find(w) == std::string::npos) probs.push_back("key worked example: value " + w + " not in the text");
    return probs;
}

std::vector<std::string> selfTestDefinitions(const std::string& data, const std::string& manifestSha) {
    std::vector<std::string> probs;
    const auto replaced = [&](const std::string& from, const std::string& to) {
        std::string s = data;
        for (std::size_t at = 0; (at = s.find(from, at)) != std::string::npos; at += to.size()) s.replace(at, from.size(), to);
        return s;
    };
    std::string flipped = data;
    if (flipped.size() >= 2) flipped[flipped.size() - 2] = static_cast<char>(flipped[flipped.size() - 2] ^ 1);
    const std::vector<std::tuple<std::string, std::string, std::string>> cases = {
        {"one changed byte", flipped, "differs from the manifest"},
        {"removed source", replaced("**Sources.** [Huron2001] Part I \"Chord Spacing Rule\"", "**Notes.** Chord Spacing Rule"),
         "rule without a cited source: vl.spacing_upper"},
        {"removed worked example", replaced("**Worked example 8a.**", "**Example 8a.**"),
         "rule without a worked example: vl.range"}};
    for (const auto& [name, mutated, needle] : cases) {
        const auto got = definitionsProblems(mutated, manifestSha, sha256Hex(mutated));
        bool hit = false;
        for (const auto& gtxt : got) hit = hit || gtxt.find(needle) != std::string::npos;
        if (!hit) probs.push_back("self-test " + name + ": expected '" + needle + "', got " + pyList(got));
    }
    return probs;
}

// MG-940 (Round 7 M4, E51): validity.py detect(doc) on a notes document, as finding JSON in detection order.
std::vector<Json> detectV1(const Json& notesDoc) {
    std::vector<Json> out;
    for (const auto& f : detect(docFromJson(notesDoc))) out.push_back(findingJson(f));
    return out;
}

}  // namespace mg::theory::fixtures
