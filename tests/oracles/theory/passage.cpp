// Passage model of mg_oracle_theory (MG-1049). Section numbers point into theory-definitions.md; "V<n>" into
// theory-definitions-v2.md. Standard C++20 only.
#include "passage.h"

#include <algorithm>
#include <cmath>
#include <map>

namespace th {

const char* const kDefinitionsSha256 = "c89e75d8ad9bfc4b3fac3832c6d2a9055f0bce514c21495b20d8357051a6a9a8";
const char* const kDefinitionsV2Sha256 = "202eeebd3eed9754cdf9ac4f4ea516669e3fd41d6cd655d8864bad4d50ab4760";

using oracle::JValue;

const Note* Voice::noteAt(std::int64_t t) const {
    for (const Note& n : notes) {
        if (n.on <= t && t < n.end()) return &n;
        if (n.on > t) break;
    }
    return nullptr;
}

std::optional<std::int64_t> Voice::pitchAt(std::int64_t t) const {
    const Note* n = noteAt(t);
    if (n == nullptr) return std::nullopt;
    return n->pitch;
}

bool Voice::restsIn(std::int64_t start, std::int64_t end) const {
    std::int64_t t = start;
    while (t < end) {
        const Note* n = noteAt(t);
        if (n == nullptr) return true;
        t = n->end();
    }
    return false;
}

const Note* Voice::lastOnsetIn(std::int64_t start, std::int64_t end) const {
    const Note* found = nullptr;
    for (const Note& n : notes)
        if (start <= n.on && n.on < end) found = &n;
    return found;
}

bool Val::equalsInt(std::optional<std::int64_t> v) const {
    if (!v) return isNull;
    return isNum && num == static_cast<double>(*v);
}

PV toPV(const JValue& v) {
    switch (v.kind) {
    case JValue::Kind::Null: return PV::null();
    case JValue::Kind::Bool: return PV::boolean(v.b);
    case JValue::Kind::Number: return v.isInt ? PV::integer(static_cast<std::int64_t>(v.num)) : PV::real(v.num);
    case JValue::Kind::String: return PV::str(v.str);
    case JValue::Kind::Array: {
        PV a = PV::array();
        for (const JValue& x : v.arr) a.arr.push_back(toPV(x));
        return a;
    }
    case JValue::Kind::Object: {
        PV o = PV::object();
        for (const auto& [k, x] : v.obj) o.set(k, toPV(x));
        return o;
    }
    }
    return PV::null();
}

PV intOrNull(std::optional<std::int64_t> v) { return v ? PV::integer(*v) : PV::null(); }

PV pitchesPV(std::int64_t a, std::int64_t b) { return PV::array({PV::integer(a), PV::integer(b)}); }

PV finding(const std::string& rule, const std::optional<std::string>& subtype, const std::vector<const Voice*>& voices,
           std::int64_t tick, const std::string& severity, PV evidence) {
    PV f = PV::object();
    PV tracks = PV::array(), names = PV::array();
    for (const Voice* v : voices) {
        tracks.arr.push_back(PV::integer(v->index));
        names.arr.push_back(PV::str(v->name));
    }
    f.set("schema", PV::str("mg.theory.finding/1"));
    f.set("rule_id", PV::str(rule));
    f.set("subtype", subtype ? PV::str(*subtype) : PV::null());
    f.set("definitions_sha256", PV::str(kDefinitionsSha256));
    f.set("tracks", tracks);
    f.set("voices", names);
    f.set("bar", PV::integer(tick / kBar + 1));
    f.set("beat", PV::real(static_cast<double>(tick % kBar) / static_cast<double>(kBeat) + 1.0));
    f.set("tick", PV::integer(tick));
    f.set("severity", PV::str(severity));
    f.set("evidence", std::move(evidence));
    f.set("label_source", PV::str("checker"));
    return f;
}

namespace {

// ---- `need` of the reference: obj[key] of a JSON type (bool is never an int), else "missing" / "wrong type".

enum class Type { Int, Str, List };

const JValue* member(const JValue& obj, const std::string& key) {
    if (obj.kind != JValue::Kind::Object) return nullptr;
    const JValue* found = nullptr;
    for (const auto& [k, v] : obj.obj)
        if (k == key) found = &v;  // a repeated key keeps the last value, as json.load does
    return found;
}

const JValue& need(const JValue& obj, const std::string& key, Type type, const std::string& where) {
    const JValue* v = member(obj, key);
    if (v == nullptr) throw InputError(where + "." + key + ": missing");
    bool ok = false;
    if (type == Type::Int) ok = v->kind == JValue::Kind::Number && v->isInt;
    else if (type == Type::Str) ok = v->kind == JValue::Kind::String;
    else ok = v->kind == JValue::Kind::Array;
    if (!ok) throw InputError(where + "." + key + ": wrong type");
    return *v;
}

std::int64_t needInt(const JValue& obj, const std::string& key, const std::string& where) {
    return static_cast<std::int64_t>(need(obj, key, Type::Int, where).num);
}

void refuse(bool condition, const std::string& message) {
    if (condition) throw InputError(message);
}

bool isPlainInt(const JValue& v) { return v.kind == JValue::Kind::Number && v.isInt; }

// Python `value == number` for a JSON value (bools compare as 0/1, as in Python).
bool equalsNumber(const JValue& v, double x) {
    if (v.kind == JValue::Kind::Number) return v.num == x;
    if (v.kind == JValue::Kind::Bool) return (v.b ? 1.0 : 0.0) == x;
    return false;
}

Val toVal(const JValue& v) {
    Val out;
    if (v.kind == JValue::Kind::Null) return out;
    out.isNull = false;
    if (v.kind == JValue::Kind::Number) { out.isNum = true; out.num = v.num; }
    else if (v.kind == JValue::Kind::Bool) { out.isNum = true; out.num = v.b ? 1.0 : 0.0; }
    return out;
}

// pre/1 (V13): snap to the nearest PPQ/4 (120) or PPQ/6 (80) grid point within PPQ/16 (30); 120 wins a tie.
std::int64_t snap(std::int64_t t) {
    std::optional<std::int64_t> best;
    for (std::int64_t step : {std::int64_t{120}, std::int64_t{80}}) {
        // Python round() of the float quotient: round half to even.
        const std::int64_t point =
            static_cast<std::int64_t>(std::nearbyint(static_cast<double>(t) / static_cast<double>(step))) * step;
        const std::int64_t dist = point > t ? point - t : t - point;
        if (dist <= 30 && (!best || dist < (*best > t ? *best - t : t - *best))) best = point;
    }
    return best ? *best : t;
}

bool onGrid(std::int64_t t) { return t % 120 == 0 || t % 80 == 0; }

// pre/1 (V13, RD-V2-7): snap onsets and ends, then bridge a rest shorter than PPQ/4 inside the line by extending the
// earlier note. Returns the notes and the onsets still off the grid.
std::vector<Note> pre1(const std::vector<Note>& notes, std::vector<std::int64_t>& bad) {
    struct Raw { std::int64_t s, e, p; };
    std::vector<Raw> out;
    for (const Note& n : notes) {
        const std::int64_t start = snap(n.on), end = snap(n.on + n.dur);
        out.push_back({start, std::max(end, start + (start % 120 == 0 ? 120 : 80)), n.pitch});
    }
    for (std::size_t k = 0; k + 1 < out.size(); ++k) {
        Raw& a = out[k];
        const Raw& b = out[k + 1];
        if ((a.e < b.s && b.s - a.e < 120) || (0 < a.e - b.s && a.e - b.s <= 30)) a.e = b.s;
    }
    std::set<std::int64_t> badSet;
    for (const Raw& r : out)
        if (!onGrid(r.s) || !onGrid(r.e)) badSet.insert(r.s);
    bad.assign(badSet.begin(), badSet.end());
    std::vector<Note> res;
    for (const Raw& r : out) res.push_back({r.s, r.e - r.s, r.p});
    return res;
}

// sep/1 (V7, RD-V2-6): overlapping notes become lines by pitch rank (highest first) among the notes sounding at the
// onset; within a line a note ends where the next one begins.
std::vector<Voice> separate(const Voice& voice) {
    const std::vector<Note>& notes = voice.notes;
    bool plain = true;
    for (std::size_t k = 0; k + 1 < notes.size(); ++k)
        if (notes[k].end() > notes[k + 1].on) plain = false;
    if (plain) return {voice};
    std::map<std::size_t, std::vector<Note>> lines;
    for (const Note& n : notes) {
        std::vector<Note> sounding;
        for (const Note& m : notes)
            if (m.on <= n.on && n.on < m.end()) sounding.push_back(m);
        std::stable_sort(sounding.begin(), sounding.end(), [](const Note& a, const Note& b) { return a.pitch > b.pitch; });
        const std::size_t rank = static_cast<std::size_t>(std::find(sounding.begin(), sounding.end(), n) - sounding.begin()) + 1;
        lines[rank].push_back(n);
    }
    std::vector<Voice> out;
    for (auto& [k, line] : lines) {
        std::sort(line.begin(), line.end());
        std::vector<Note> trimmed;
        for (std::size_t j = 0; j + 1 < line.size(); ++j)
            trimmed.push_back({line[j].on, std::min(line[j].dur, line[j + 1].on - line[j].on), line[j].pitch});
        trimmed.push_back(line.back());
        Voice v;
        v.index = voice.index;
        v.name = voice.name + "." + std::to_string(k);
        v.low = voice.low;
        v.high = voice.high;
        v.notes = trimmed;
        v.base = voice.name;
        out.push_back(v);
    }
    return out;
}

void readPcs(const JValue& list, std::set<double>& nums, std::set<std::string>& other) {
    for (const JValue& x : list.arr) {
        if (x.kind == JValue::Kind::Number) nums.insert(x.num);
        else if (x.kind == JValue::Kind::Bool) nums.insert(x.b ? 1.0 : 0.0);
        else other.insert(oracle::JValue::Kind::String == x.kind ? "s:" + x.str : "x");
    }
}

}  // namespace

Passage loadPassage(const JValue& data, int version, bool performed) {
    refuse(data.kind != JValue::Kind::Object, "notes: not an object");
    refuse(need(data, "schema", Type::Str, "notes").str != "mg.theory.notes/1", "notes.schema: not mg.theory.notes/1");
    refuse(needInt(data, "ppq", "notes") != 480, "notes.ppq: must be 480");
    const JValue& meter = need(data, "meter", Type::List, "notes");
    refuse(!(meter.arr.size() == 2 && equalsNumber(meter.arr[0], 4.0) && equalsNumber(meter.arr[1], 4.0)),
           "notes.meter: must be [4, 4]");
    Passage p;
    std::set<std::string> names;
    const JValue& rawVoices = need(data, "voices", Type::List, "notes");
    refuse(rawVoices.arr.empty(), "notes.voices: at least one voice");
    for (std::size_t i = 0; i < rawVoices.arr.size(); ++i) {
        const JValue& v = rawVoices.arr[i];
        const std::string where = "notes.voices[" + std::to_string(i) + "]";
        const std::string name = need(v, "name", Type::Str, where).str;
        refuse(names.count(name) > 0, where + ".name: duplicate voice name");
        names.insert(name);
        const JValue& bounds = need(v, "range", Type::List, where);
        bool boundsOk = bounds.arr.size() == 2 && isPlainInt(bounds.arr[0]) && isPlainInt(bounds.arr[1]);
        if (boundsOk) boundsOk = bounds.arr[0].num <= bounds.arr[1].num;
        refuse(!boundsOk, where + ".range: must be [low, high] with low <= high");
        Voice voice;
        voice.index = static_cast<int>(i);
        voice.pos = static_cast<int>(i);
        voice.name = name;
        voice.low = static_cast<std::int64_t>(bounds.arr[0].num);
        voice.high = static_cast<std::int64_t>(bounds.arr[1].num);
        std::optional<std::int64_t> lastEnd;
        const JValue& rawNotes = need(v, "notes", Type::List, where);
        for (std::size_t k = 0; k < rawNotes.arr.size(); ++k) {
            const JValue& n = rawNotes.arr[k];
            const std::string nwhere = where + ".notes[" + std::to_string(k) + "]";
            const std::int64_t tick = needInt(n, "tick", nwhere), dur = needInt(n, "dur", nwhere),
                               pitch = needInt(n, "pitch", nwhere);
            refuse(tick < 0, nwhere + ".tick: negative");
            refuse(dur <= 0, nwhere + ".dur: must be positive");
            refuse(!(0 <= pitch && pitch <= 127), nwhere + ".pitch: outside 0..127");
            if (version == 1) refuse(lastEnd && tick < *lastEnd, nwhere + ".tick: notes unsorted or overlapping");
            else refuse(!voice.notes.empty() && tick < voice.notes.back().on, nwhere + ".tick: notes unsorted");
            lastEnd = tick + dur;
            voice.notes.push_back({tick, dur, pitch});
        }
        p.voices.push_back(voice);
    }
    if (performed) {
        for (Voice& v : p.voices) {
            std::vector<std::int64_t> bad;
            v.notes = pre1(v.notes, bad);
            for (std::int64_t t : bad) {
                PV d = PV::object();
                d.set("tick", PV::integer(t));
                d.set("voices", PV::array({PV::str(v.name)}));
                d.set("reason", PV::str("off_grid"));
                p.offGrid.push_back(d);
            }
        }
    }
    if (version == 2) {
        std::vector<Voice> lines;
        for (const Voice& v : p.voices)
            for (const Voice& line : separate(v)) lines.push_back(line);
        for (std::size_t k = 0; k < lines.size(); ++k) lines[k].pos = static_cast<int>(k);
        p.voices = lines;
    }
    const JValue* key = member(data, "key");
    refuse(key == nullptr, "notes.key: missing");
    if (key->kind != JValue::Kind::Null) {
        const std::string mode = need(*key, "mode", Type::Str, "notes.key").str;
        refuse(mode != "major" && mode != "minor", "notes.key.mode: must be major or minor");
        const std::int64_t tonic = needInt(*key, "tonic_pc", "notes.key");
        p.hasKey = true;
        p.tonic = ((tonic % 12) + 12) % 12;
        p.mode = mode;
    }
    const JValue& chords = need(data, "chords", Type::List, "notes");
    std::optional<std::int64_t> lastEnd;
    for (std::size_t k = 0; k < chords.arr.size(); ++k) {
        const JValue& c = chords.arr[k];
        const std::string where = "notes.chords[" + std::to_string(k) + "]";
        ChordIn ch;
        ch.tick = needInt(c, "tick", where);
        ch.dur = needInt(c, "dur", where);
        ch.roman = need(c, "roman", Type::Str, where).str;
        readPcs(need(c, "pcs", Type::List, where), ch.pcs, ch.other);
        for (const char* field : {"root_pc", "seventh_pc"})
            refuse(member(c, field) == nullptr, where + "." + field + ": missing");
        ch.root = toVal(*member(c, "root_pc"));
        ch.seventh = toVal(*member(c, "seventh_pc"));
        refuse(ch.tick < 0 || ch.dur <= 0, where + ": tick negative or dur not positive");
        refuse(lastEnd && ch.tick < *lastEnd, where + ".tick: chord spans unsorted or overlapping");
        lastEnd = ch.tick + ch.dur;
        p.chords.push_back(ch);
    }
    const JValue& phraseEnds = need(data, "phrase_ends", Type::List, "notes");
    std::set<std::int64_t> onsets;
    for (const ChordIn& c : p.chords) onsets.insert(c.tick);
    for (std::size_t k = 0; k < phraseEnds.arr.size(); ++k) {
        const JValue& t = phraseEnds.arr[k];
        refuse(!isPlainInt(t), "notes.phrase_ends[" + std::to_string(k) + "]: not an integer tick");
        const std::int64_t tick = static_cast<std::int64_t>(t.num);
        refuse(!p.chords.empty() && onsets.count(tick) == 0,
               "notes.phrase_ends[" + std::to_string(k) + "]: not the onset of a chord span");
        p.phraseEnds.push_back(tick);
    }
    const JValue* id = member(data, "passage_id");
    p.id = id ? toPV(*id) : PV::null();
    return p;
}

std::vector<Span> chordSpans(const std::vector<ChordIn>& chords, const std::string& mode) {
    static const std::set<std::string> major = {"I", "ii", "iii", "IV", "V", "vi", "viio", "V7", "ii7", "viio7", "viih7"};
    static const std::set<std::string> minor = {"i", "iio", "III", "iv", "V", "VI", "viio", "V7", "iih7", "viio7"};
    const std::set<std::string>& vocabulary = mode == "major" ? major : minor;
    std::vector<ChordIn> sorted = chords;
    std::stable_sort(sorted.begin(), sorted.end(), [](const ChordIn& a, const ChordIn& b) { return a.tick < b.tick; });
    std::vector<Span> merged;
    for (const ChordIn& c : sorted) {
        if (!merged.empty()) {
            Span& last = merged.back();
            if (last.roman && *last.roman == c.roman && last.pcs == c.pcs && last.other == c.other && last.end() == c.tick) {
                last.dur += c.dur;
                continue;
            }
            if (last.end() < c.tick) {
                Span gap;
                gap.tick = last.end();
                gap.dur = c.tick - last.end();
                merged.push_back(gap);
            }
        }
        Span s;
        s.tick = c.tick;
        s.dur = c.dur;
        s.roman = c.roman;
        s.root = c.root;
        s.pcs = c.pcs;
        s.other = c.other;
        s.seventh = c.seventh;
        s.known = vocabulary.count(c.roman) > 0;
        merged.push_back(s);
    }
    return merged;
}

}  // namespace th
