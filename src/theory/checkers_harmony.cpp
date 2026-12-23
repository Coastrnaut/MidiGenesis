// MG-753 (R6-217) located cadence checker and notes-to-chord labeller. Contract:
// specs/753-mg-753-located-harmony-and-cadence-checkers/contracts/cadence-checker-api.md. Frozen definitions
// (docs/lab/engineering/rounds/round6/contracts/theory-definitions.md) section 2 conventions and section 11 table.
// Written from the frozen definitions, the MG-753 spec and MG-728's contracts/reference-cli.md only (rule B5).
// Pure, Qt-free, no I/O.
#include "midigenesis/theory/checkers_harmony.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/theory/checkers.h"
#include "midigenesis/theory/theory.h"

namespace mg::theory {
namespace {

constexpr double kTieEps = 1e-9;

struct ModeKey {
    int tonic = 0;
    bool minor = false;
};

std::optional<ModeKey> modeKeyOf(const KeySignature& k) {
    static const std::set<std::string> minors = {"minor", "natural_minor", "harmonic_minor", "melodic_minor", "aeolian"};
    if (k.scale == "major" || k.scale == "ionian") return ModeKey{pc(k.tonic), false};
    if (minors.count(k.scale)) return ModeKey{pc(k.tonic), true};
    return std::nullopt;
}

Json keyJson(const ModeKey& k) {
    return Json(JsonObject{{"mode", Json(k.minor ? "minor" : "major")}, {"tonic_pc", Json(k.tonic)}});
}

// ---------------------------------------------------------------- vocabulary and labeller templates

struct Quality {
    const char* name;
    std::vector<int> iv;  // intervals above the root; [1] is the third, [3] the seventh
};

const std::vector<Quality>& qualities() {
    static const std::vector<Quality> q = {
        {"maj", {0, 4, 7}},      {"min", {0, 3, 7}},      {"dim", {0, 3, 6}},
        {"aug", {0, 4, 8}},      {"dom7", {0, 4, 7, 10}}, {"maj7", {0, 4, 7, 11}},
        {"min7", {0, 3, 7, 10}}, {"hdim7", {0, 3, 6, 10}}, {"dim7", {0, 3, 6, 9}},
    };
    return q;
}

// Plan §Labeller naming table: (root offset from the tonic, quality) -> roman of the frozen vocabulary.
std::string romanFor(const ModeKey& k, int root, const std::string& quality) {
    static const std::map<std::pair<int, std::string>, std::string> major = {
        {{0, "maj"}, "I"},   {{2, "min"}, "ii"},    {{2, "min7"}, "ii7"},   {{4, "min"}, "iii"},
        {{5, "maj"}, "IV"},  {{7, "maj"}, "V"},     {{7, "dom7"}, "V7"},    {{9, "min"}, "vi"},
        {{11, "dim"}, "viio"}, {{11, "dim7"}, "viio7"}, {{11, "hdim7"}, "viih7"}};
    static const std::map<std::pair<int, std::string>, std::string> minor = {
        {{0, "min"}, "i"},  {{2, "dim"}, "iio"}, {{2, "hdim7"}, "iih7"}, {{3, "maj"}, "III"}, {{5, "min"}, "iv"},
        {{7, "maj"}, "V"},  {{7, "dom7"}, "V7"}, {{8, "maj"}, "VI"},     {{11, "dim"}, "viio"}, {{11, "dim7"}, "viio7"}};
    const auto& t = k.minor ? minor : major;
    const auto it = t.find({pc(root - k.tonic), quality});
    return it == t.end() ? std::string() : it->second;
}

// MG-4191: the table above plus the four diatonic sevenths it leaves out (vi7, I7, IV7 in major; i7 in minor). It names
// the labeller's output and chord-symbol chord-map spans; the tie-break and the cadence vocabulary keep the table above,
// so no cadence outcome, label root or quality changes.
std::string romanForWide(const ModeKey& k, int root, const std::string& quality) {
#ifdef MG_PLANT_4191_TABLE  // planted fault for the tests only (never defined in a build of record): the present table
    return romanFor(k, root, quality);
#else
    std::string r = romanFor(k, root, quality);
    if (!r.empty()) return r;
    static const std::map<std::pair<int, std::string>, std::string> major = {
        {{9, "min7"}, "vi7"}, {{0, "maj7"}, "I7"}, {{5, "maj7"}, "IV7"}};
    static const std::map<std::pair<int, std::string>, std::string> minor = {{{0, "min7"}, "i7"}};
    const auto& t = k.minor ? minor : major;
    const auto it = t.find({pc(root - k.tonic), quality});
    return it == t.end() ? std::string() : it->second;
#endif
}

bool inVocabulary(const ModeKey& k, const std::string& roman) {
    static const std::set<std::string> major = {"I", "ii", "iii", "IV", "V", "vi", "viio", "V7", "ii7", "viio7", "viih7"};
    static const std::set<std::string> minor = {"i", "iio", "III", "iv", "V", "VI", "viio", "V7", "iih7", "viio7"};
#ifdef MG_PLANT_4191_VOCAB  // planted fault for the tests only (never defined in a build of record): the four judged
    if ((k.minor && roman == "i7") || (!k.minor && (roman == "vi7" || roman == "I7" || roman == "IV7"))) return true;
#endif
    return (k.minor ? minor : major).count(roman) > 0;
}

// MG-4191: the name of a chord the wide table names but the cadence vocabulary does not contain, else empty; the
// detail of an unknown_chord entry.
std::string outsideName(const ModeKey& k, const std::string& roman) {
    if (roman.empty() || inVocabulary(k, roman)) return {};
    if (k.minor ? roman == "i7" : (roman == "vi7" || roman == "I7" || roman == "IV7")) return roman;
    return {};
}

// ---------------------------------------------------------------- voices and note readings

// Percussion is never a voice (spec Edge Cases): GM channel 10, or a Drums / Percussion role (the role the product's
// own metrics use for drum tracks).
bool isVoiceTrack(const Track& t) {
    return t.channel != kPercussionChannel && t.role != TrackRole::Drums && t.role != TrackRole::Percussion;
}

std::vector<std::size_t> defaultVoices(const Composition& c) {
    std::vector<std::size_t> v;
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (isVoiceTrack(c.tracks[i])) v.push_back(i);
    return v;
}

// Mean pitch per track, highest first, ties by index (FR-011); tracks without a sounding note are left out.
std::vector<std::size_t> meanPitchOrder(const Composition& c) {
    std::vector<std::tuple<double, std::size_t>> m;
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        const auto& t = c.tracks[i];
        if (!isVoiceTrack(t)) continue;
        long long sum = 0, n = 0;
        for (const auto& x : t.notes)
            if (x.duration > 0) {
                sum += x.pitch;
                ++n;
            }
        if (n == 0) continue;
        m.emplace_back(double(sum) / double(n), i);
    }
    std::stable_sort(m.begin(), m.end(), [](const auto& a, const auto& b) {
        if (std::get<0>(a) != std::get<0>(b)) return std::get<0>(a) > std::get<0>(b);
        return std::get<1>(a) < std::get<1>(b);
    });
    std::vector<std::size_t> out;
    for (const auto& e : m) out.push_back(std::get<1>(e));
    return out;
}

// Onset tolerance of the realised readings (reading R28, reversible lead decision): PPQ/16 ticks (30 at 480). On
// quantised input (grid PPQ/4 or PPQ/6) no onset lies that close to another grid point, so the readings equal the
// frozen ones there; the chord-map mode always uses tolerance 0 (the frozen reading).
Tick onsetTolerance(const Composition& c) { return std::max<Tick>(0, c.timeMap.ppq() / 16); }

// Bass at t (frozen §2, FR-018): the lowest pitch of track `tr` sounding at t, none when it rests. With tolerance tol:
// a note of that track starting in (t, t + tol] replaces a note that ends in (t, t + tol] or a rest at t.
std::optional<int> bassAt(const Track& tr, Tick t, Tick tol) {
    std::optional<int> sounding, late;
    bool soundingLongs = false;
    for (const auto& n : tr.notes) {
        if (n.duration <= 0) continue;
        if (n.start <= t && t < n.end()) {
            if (!sounding || n.pitch < *sounding) sounding = n.pitch;
            if (n.end() > t + tol) soundingLongs = true;
        } else if (tol > 0 && n.start > t && n.start <= t + tol) {
            if (!late || n.pitch < *late) late = n.pitch;
        }
    }
    if (late && !soundingLongs) return late;
    return sounding;
}

// Top (frozen §11, FR-018): highest track's last onset in [fs, fe) (highest pitch among notes with that onset); else
// its note sounding at fs - 1 whose onset is in [ps, fs); otherwise none. With tolerance tol the onsets in the last tol
// ticks of the final span are left out (a next attack humanised early).
std::optional<int> topOf(const Track& tr, Tick ps, Tick fs, Tick fe, Tick tol) {
    std::optional<Tick> last;
    std::optional<int> top;
    const Tick limit = tol > 0 ? fe - tol : fe;
    for (const auto& n : tr.notes) {
        if (n.duration <= 0 || n.start < fs || n.start >= limit) continue;
        if (!last || n.start > *last) {
            last = n.start;
            top = n.pitch;
        } else if (n.start == *last && n.pitch > *top) {
            top = n.pitch;
        }
    }
    if (top) return top;
    last.reset();
    for (const auto& n : tr.notes) {
        if (n.duration <= 0) continue;
        if (!(n.start <= fs - 1 && fs - 1 < n.end())) continue;
        if (n.start < ps || n.start >= fs) continue;
        if (!last || n.start > *last) {
            last = n.start;
            top = n.pitch;
        } else if (n.start == *last && n.pitch > *top) {
            top = n.pitch;
        }
    }
    return top;
}

bool somethingSounds(const Composition& c, const std::vector<std::size_t>& voices, Tick t) {
    for (auto i : voices)
        for (const auto& n : c.tracks[i].notes)
            if (n.duration > 0 && n.start <= t && t < n.end()) return true;
    return false;
}

// ---------------------------------------------------------------- location

void locate(const Composition& c, Tick t, int& bar, double& beat) {
    const auto bp = c.timeMap.tickToBar(t);
    const Tick perBeat = c.timeMap.ticksPerBeat(bp.bar);
    bar = bp.bar + 1;
    beat = 1.0 + double(bp.tickInBar) / double(perBeat > 0 ? perBeat : 480);
}

// ---------------------------------------------------------------- shared section 11 classifier

struct SpanView {
    std::string roman;
    int root = 0;
    std::vector<int> pcs;
    std::optional<int> bass;
};

struct Verdict {
    std::string subtype;
    std::vector<std::string> iacReason;
    std::optional<std::string> noneReason;
};

Verdict classify(const ModeKey& k, const SpanView& pen, const SpanView& fin, std::optional<int> top) {
    const std::string tonic = k.minor ? "i" : "I";
    const std::string sub = k.minor ? "iv" : "IV";
    const std::string sixth = k.minor ? "VI" : "vi";
    auto rootPos = [](const SpanView& s) { return s.bass && pc(*s.bass) == pc(s.root); };
    const bool penBassChordTone =
        pen.bass && std::find(pen.pcs.begin(), pen.pcs.end(), pc(*pen.bass)) != pen.pcs.end();
    const bool penV = pen.roman == "V" || pen.roman == "V7";
    const bool penLt = pen.roman == "viio" || pen.roman == "viio7";
    Verdict v;
    if (fin.roman == tonic && penBassChordTone && (penV || penLt)) {
        std::vector<std::string> r;
        if (!rootPos(pen) || !rootPos(fin)) r.push_back("inversion");
        if (top && pc(*top) != k.tonic) r.push_back("soprano_not_tonic");
        if (!top) r.push_back("no_top");
        if (penLt) r.push_back("leading_tone_chord");
        if (r.empty()) {
            v.subtype = "PAC";
            return v;
        }
        std::sort(r.begin(), r.end());
        v.subtype = "IAC";
        v.iacReason = std::move(r);
        return v;
    }
    if (penV && fin.roman == sixth) return {"DC", {}, std::nullopt};
    if (pen.roman == sub && fin.roman == tonic) return {"PC", {}, std::nullopt};
    if (fin.roman == "V" && rootPos(fin)) return {"HC", {}, std::nullopt};
    v.subtype = "none";
    if (fin.roman == "V7") v.noneReason = "v7_final";
    else if (fin.roman == "V") v.noneReason = "inverted_v_final";
    else if (penV && fin.roman == sub) v.noneReason = "v_to_iv";
    else v.noneReason = "other";
    return v;
}

Json optInt(std::optional<int> v) { return v ? Json(*v) : Json(); }

Json stringArray(const std::vector<std::string>& v) {
    JsonArray a;
    for (const auto& s : v) a.push_back(Json(s));
    return Json(std::move(a));
}

Json intArray(const std::vector<int>& v) {
    JsonArray a;
    for (int x : v) a.push_back(Json(x));
    return Json(std::move(a));
}

// ---------------------------------------------------------------- voices of a report

struct VoiceSet {
    std::vector<std::size_t> order;
    bool declared = false;
    // MG-890 sep/1: per order position the input track it comes from and whether it is a separated line; the
    // separated input tracks (ascending).
    bool sep1 = false;
    std::vector<std::size_t> source;
    std::vector<bool> line;
    std::vector<int> separated;
};

VoiceSet voicesFor(const Composition& c, const CadenceOptions& o) {
    VoiceSet v;
    if (o.voiceOrder) {
        v.declared = true;
        for (auto i : *o.voiceOrder)
            if (i < c.tracks.size()) v.order.push_back(i);
    } else {
        v.order = meanPitchOrder(c);
    }
    return v;
}

// MG-890: the composition the readings run on. With sep/1 it is a copy of the input whose separated voice tracks are
// followed by their lines (appended tracks named "<track name>.<k>"); the voice order points at the lines. Without it
// the input itself is used.
struct Separated {
    Composition comp;
    VoiceSet v;
};

Separated separateVoices(const Composition& c, const CadenceOptions& o) {
    Separated s;
    s.comp = c;
    const VoiceSet base = voicesFor(c, o);
    s.v.declared = base.declared;
    s.v.sep1 = true;
    for (auto i : base.order) {
        std::vector<int> ranks;
        const auto lines = sep1Lines(c.tracks[i], &ranks);
        if (lines.empty()) {
            s.v.order.push_back(i);
            s.v.source.push_back(i);
            s.v.line.push_back(false);
            continue;
        }
        s.v.separated.push_back(static_cast<int>(i));
        for (std::size_t k = 0; k < lines.size(); ++k) {
            Track t = c.tracks[i];
            t.name = c.tracks[i].name + "." + std::to_string(ranks[k]);
            t.notes.clear();
            const auto& idx = lines[k];
            for (std::size_t q = 0; q < idx.size(); ++q) {
                Note n = c.tracks[i].notes[idx[q]];
                if (q + 1 < idx.size()) n.duration = std::min(n.duration, c.tracks[i].notes[idx[q + 1]].start - n.start);
                t.notes.push_back(n);
            }
            s.comp.tracks.push_back(std::move(t));
            s.v.order.push_back(s.comp.tracks.size() - 1);
            s.v.source.push_back(i);
            s.v.line.push_back(true);
        }
    }
    std::sort(s.v.separated.begin(), s.v.separated.end());
    return s;
}

std::optional<Tick> nearestOnGrid(Tick t, Tick step) {
    if (step <= 0) return std::nullopt;
    Tick lo = (t / step) * step;
    if (lo > t) lo -= step;  // floor for negative ticks
    const Tick hi = lo + step;
    return (t - lo) <= (hi - t) ? lo : hi;
}

}  // namespace

std::optional<Tick> snapOnsetPre1(Tick t, int ppq) {
    const Tick q4 = ppq / 4, q6 = ppq / 6, window = ppq / 16;
    const auto a = nearestOnGrid(t, q4), b = nearestOnGrid(t, q6);
    std::optional<Tick> best;
    Tick bestDist = 0;
    for (const auto& g : {a, b}) {  // PPQ/4 first: a later candidate wins only when strictly nearer
        if (!g) continue;
        const Tick d = *g > t ? *g - t : t - *g;
        if (!best || d < bestDist) {
            best = g;
            bestDist = d;
        }
    }
    if (!best || bestDist > window) return std::nullopt;
    return best;
}

std::vector<std::vector<std::size_t>> sep1Lines(const Track& t, std::vector<int>* ranks) {
    std::vector<std::size_t> pos;  // positive-duration notes, note-list order
    for (std::size_t i = 0; i < t.notes.size(); ++i)
        if (t.notes[i].duration > 0) pos.push_back(i);
    bool overlap = false;
    for (std::size_t a = 0; a < pos.size() && !overlap; ++a)
        for (std::size_t b = a + 1; b < pos.size() && !overlap; ++b) {
            const Note& x = t.notes[pos[a]];
            const Note& y = t.notes[pos[b]];
            overlap = x.start < y.end() && y.start < x.end();
        }
    if (!overlap) return {};
    std::map<int, std::vector<std::size_t>> lines;
    for (std::size_t a = 0; a < pos.size(); ++a) {
        const Note& n = t.notes[pos[a]];
        int rank = 1;
        for (std::size_t b = 0; b < pos.size(); ++b) {
            if (b == a) continue;
            const Note& m = t.notes[pos[b]];
            if (!(m.start <= n.start && n.start < m.end())) continue;
            if (m.pitch > n.pitch || (m.pitch == n.pitch && b < a)) ++rank;
        }
        lines[rank].push_back(pos[a]);
    }
    std::vector<std::vector<std::size_t>> out;
    for (auto& [k, idx] : lines) {
        std::stable_sort(idx.begin(), idx.end(), [&](std::size_t a, std::size_t b) { return t.notes[a].start < t.notes[b].start; });
        out.push_back(std::move(idx));
        if (ranks) ranks->push_back(k);
    }
    return out;
}

namespace {

// `c` is the input (scope and quantisation guard); `names` the composition the voice order indexes (the input, or the
// MG-890 separated copy).
void fillVoices(const Composition& c, const Composition& names, const VoiceSet& v, CadenceModeReport& r,
                QuantisationGuard guard) {
    r.voiceOrderSource = v.declared ? "declared" : "mean_pitch";
    for (auto i : v.order) r.voices.push_back(names.tracks[i].name);
    // Scope (FR-018, red-team M6).
    std::vector<int> poly;
    for (auto i : v.order) {
        if (v.sep1) break;  // MG-890: separated tracks are lines, never diagnostic_polyphonic
        std::vector<const Note*> ns;
        for (const auto& n : c.tracks[i].notes)
            if (n.duration > 0) ns.push_back(&n);
        std::stable_sort(ns.begin(), ns.end(), [](const Note* a, const Note* b) { return a->start < b->start; });
        Tick maxEnd = 0;
        bool first = true, overlap = false;
        for (const auto* n : ns) {
            if (!first && n->start < maxEnd) overlap = true;
            maxEnd = first ? n->end() : std::max(maxEnd, n->end());
            first = false;
        }
        if (overlap) poly.push_back(static_cast<int>(i));
    }
    std::sort(poly.begin(), poly.end());
    const Tick q4 = c.timeMap.ppq() / 4, q6 = c.timeMap.ppq() / 6;
    auto onGrid = [&](Tick t) { return (q4 > 0 && t % q4 == 0) || (q6 > 0 && t % q6 == 0); };
    std::size_t off = 0;
    const int ppq = c.timeMap.ppq();
    for (const auto& t : c.tracks) {
        if (!isVoiceTrack(t)) continue;
        for (const auto& n : t.notes) {
            if (guard == QuantisationGuard::V2) {
                if (!snapOnsetPre1(n.start, ppq)) ++off;  // MG-885: onsets only, after the pre/1 snap
            } else if (!onGrid(n.start) || !onGrid(n.end())) {
                ++off;
            }
        }
    }
    r.quantisationGuard = guard;
    if (v.sep1) {
        r.voiceSeparation = VoiceSeparation::Sep1;
        r.separatedTracks = v.separated;
    }
    r.polyphonicTracks = poly;
    r.offGridNotes = off;
    const std::string base = v.declared ? "declared_voices" : "monophonic_tracks";
    std::vector<std::string> flags = {base};
    if (!poly.empty()) flags.push_back("diagnostic_polyphonic");
    if (off > 0) flags.push_back("diagnostic_unquantised");
    std::sort(flags.begin(), flags.end());
    r.scopeFlags = flags;
    r.scope = off > 0 ? "diagnostic_unquantised" : (!poly.empty() ? "diagnostic_polyphonic" : base);
}

CadenceFinding makeFinding(const Composition& c, const VoiceSet& v, Tick tf, const ModeKey& k, const SpanView& pen,
                           const SpanView& fin, std::optional<int> top, const Verdict& verdict) {
    CadenceFinding f;
    f.subtype = verdict.subtype;
    f.tick = tf;
    locate(c, tf, f.bar, f.beat);
    if (!v.order.empty()) {
        f.tracks = {0, static_cast<int>(v.order.size()) - 1};
        f.voices = {c.tracks[v.order.front()].name, c.tracks[v.order.back()].name};
    }
    JsonObject e;
    e["key"] = keyJson(k);
    e["penultimate"] = Json(pen.roman);
    e["final"] = Json(fin.roman);
    e["bass"] = Json(JsonArray{optInt(pen.bass), optInt(fin.bass)});
    e["top"] = optInt(top);
    e["iac_reason"] = stringArray(verdict.iacReason);
    e["none_reason"] = verdict.noneReason ? Json(*verdict.noneReason) : Json();
    e["family"] = Json(cadenceName(classifyCadence(pen.roman, fin.roman)));
    if (v.sep1 && !v.order.empty() && (v.line.front() || v.line.back())) {
        // MG-890: the highest or lowest voice is a sep/1 line: name the input tracks it comes from.
        e["separation"] = Json(kVoiceSeparationSep1);
        e["composition_tracks"] = intArray({static_cast<int>(v.source.front()), static_cast<int>(v.source.back())});
    } else if (!v.declared && !v.order.empty()) {
        e["composition_tracks"] = intArray({static_cast<int>(v.order.front()), static_cast<int>(v.order.back())});
    }
    f.evidence = Json(std::move(e));
    return f;
}

// ---------------------------------------------------------------- phrase ends

struct PhraseEntry {
    Tick tf = 0;            // phrase-end tick (when found)
    bool found = true;
    Tick at = 0;            // location of an unknown_phrase_end entry
    std::string detail;
};

std::vector<Tick> sectionEnds(const Composition& c) {
    std::vector<Tick> e;
    for (const auto& s : c.sections) e.push_back(c.timeMap.barToTick(s.startBar + s.bars));
    std::stable_sort(e.begin(), e.end());
    return e;
}

std::set<Tick> sectionBoundaries(const Composition& c) {
    std::set<Tick> b;
    for (const auto& s : c.sections) {
        b.insert(c.timeMap.barToTick(s.startBar));
        b.insert(c.timeMap.barToTick(s.startBar + s.bars));
    }
    return b;
}

// Section-derived entries keyed by section end (FR-010, red-team m6); `lookup` gives the onset of the span holding E - 1.
template <class Lookup>
std::vector<PhraseEntry> fromSections(const Composition& c, Lookup lookup) {
    std::vector<PhraseEntry> out;
    std::set<Tick> used;
    for (Tick e : sectionEnds(c)) {
        PhraseEntry p;
        p.at = e;
        std::optional<Tick> tf = e > 0 ? lookup(e - 1) : std::nullopt;
        if (!tf) {
            p.found = false;
        } else if (used.count(*tf)) {
            p.found = false;
            p.detail = "shared_phrase_end";
        } else {
            used.insert(*tf);
            p.tf = *tf;
        }
        out.push_back(p);
    }
    return out;
}

std::vector<PhraseEntry> declaredEnds(const std::vector<Tick>& ends, Tick songEnd) {
    std::set<Tick> s(ends.begin(), ends.end());
    std::vector<PhraseEntry> out;
    for (Tick t : s) {
        PhraseEntry p;
        p.at = t;
        if (t < 0 || t >= songEnd) p.found = false;
        else p.tf = t;
        out.push_back(p);
    }
    return out;
}

void addNa(CadenceModeReport& r, std::optional<Tick> t, std::string reason, std::string detail = {}) {
    r.notApplicable.push_back({t, std::move(reason), std::move(detail)});
}

void finish(CadenceModeReport& r) {
    std::stable_sort(r.findings.begin(), r.findings.end(),
                     [](const CadenceFinding& a, const CadenceFinding& b) { return a.tick < b.tick; });
    std::stable_sort(r.notApplicable.begin(), r.notApplicable.end(),
                     [](const CadenceNotApplicable& a, const CadenceNotApplicable& b) {
                         const bool ra = !a.tick, rb = !b.tick;
                         if (ra != rb) return ra;
                         const Tick ta = a.tick.value_or(0), tb = b.tick.value_or(0);
                         return std::tie(ta, a.reason, a.detail) < std::tie(tb, b.reason, b.detail);
                     });
    std::sort(r.phraseEnds.begin(), r.phraseEnds.end());
}

Tick songEndOf(const Composition& c) {
    Tick e = 0;
    for (const auto& t : c.tracks) {
        if (!isVoiceTrack(t)) continue;
        for (const auto& n : t.notes)
            if (n.duration > 0) e = std::max(e, n.end());
    }
    return e;
}

// ---------------------------------------------------------------- chord-map mode helpers

struct MergedSpan {
    Tick start = 0, end = 0;
    std::string roman;
    int root = 0;
    std::vector<int> pcs;
};

std::vector<int> pcSet(const std::vector<int>& v) {
    std::set<int> s;
    for (int x : v) s.insert(pc(x));
    return {s.begin(), s.end()};
}

// The roman of a chord-map span: the declared roman; a span declared without one (a chord symbol only, as MGL
// harmony written with symbols compiles) is named from its declared root and pitch classes by the plan §Labeller
// naming table (reading R29, reversible lead decision; the MG-742 song adapter does the same). Any other set of pitch
// classes stays unnamed, so the span is unknown.
std::string declaredRoman(const ModeKey& k, const MergedSpan& s) {
    if (!s.roman.empty()) return s.roman;
    std::set<int> rel;
    for (int p : s.pcs) rel.insert(pc(p - s.root));
    for (const auto& q : qualities()) {
        std::set<int> t(q.iv.begin(), q.iv.end());
        if (t == rel) return romanForWide(k, s.root, q.name);  // MG-4191
    }
    return {};
}

std::vector<MergedSpan> mergedChords(const Composition& c) {
    std::vector<const ChordEvent*> ev;
    for (const auto& ch : c.chords)
        if (ch.duration > 0) ev.push_back(&ch);
    std::stable_sort(ev.begin(), ev.end(), [](const ChordEvent* a, const ChordEvent* b) { return a->start < b->start; });
    std::vector<MergedSpan> out;
    for (const auto* ch : ev) {
        MergedSpan s{ch->start, ch->start + ch->duration, ch->roman, pc(ch->root), pcSet(ch->pitchClasses)};
        if (!out.empty() && out.back().end == s.start && out.back().roman == s.roman && out.back().pcs == s.pcs) {
            out.back().end = s.end;
            continue;
        }
        out.push_back(std::move(s));
    }
    return out;
}

}  // namespace

// ---------------------------------------------------------------- labeller (FR-007)

SpanLabel labelSpan(const Composition& c, Tick start, Tick end, const KeySignature& key,
                    const std::vector<std::size_t>& voiceOrder, const SpanLabelOptions& o) {
    SpanLabel l;
    const std::vector<std::size_t> voices = voiceOrder.empty() ? defaultVoices(c) : voiceOrder;
    const Tick len = end - start;
    const Tick beat = c.timeMap.ticksPerBeat(c.timeMap.tickToBar(start).bar);
    std::array<Tick, 12> soundTime{};  // union sounding time per pitch class (seventh-superset rule)
    std::array<bool, 12> heldFromOnset{};
    std::array<std::vector<std::pair<Tick, Tick>>, 12> intervals;
    for (auto i : voices) {
        if (i >= c.tracks.size() || !isVoiceTrack(c.tracks[i])) continue;
        for (const auto& n : c.tracks[i].notes) {
            if (n.duration <= 0) continue;
            const Tick a = std::max(start, n.start), b = std::min(end, n.end());
            if (a >= b) continue;
            const int p = pc(n.pitch);
            l.weights[static_cast<std::size_t>(p)] += b - a;
            intervals[static_cast<std::size_t>(p)].push_back({a, b});
            if (n.start <= start && start < n.end() && n.end() - start >= beat) heldFromOnset[static_cast<std::size_t>(p)] = true;
        }
    }
    for (std::size_t p = 0; p < 12; ++p) {
        auto& iv = intervals[p];
        std::sort(iv.begin(), iv.end());
        Tick cur = -1, tot = 0;
        for (auto [a, b] : iv) {
            a = std::max(a, cur);
            if (b > a) {
                tot += b - a;
                cur = b;
            }
        }
        soundTime[p] = tot;
    }
    if (!voices.empty() && voices.back() < c.tracks.size()) {
        if (auto b = bassAt(c.tracks[voices.back()], start, onsetTolerance(c))) l.bass = *b;
    }
    long long total = 0;
    for (auto w : l.weights) total += w;
    if (total == 0 || len <= 0) {
        l.reason = "empty";
        return l;
    }
    auto sounds = [&](int p) { return l.weights[static_cast<std::size_t>(pc(p))] > 0; };
    auto chordTone = [&](int p) {
        const auto q = static_cast<std::size_t>(pc(p));
        return 2 * soundTime[q] > len || heldFromOnset[q];
    };
    auto triadEligible = [&](int root, const std::vector<int>& iv) { return sounds(root) && sounds(root + iv[1]); };

    struct Cand {
        int root;
        std::string quality;
        double coverage;
        std::vector<int> pcs;
    };
    std::vector<Cand> cands;
    for (int r = 0; r < 12; ++r)
        for (const auto& q : qualities()) {
            if (!sounds(r) || !sounds(r + q.iv[1])) continue;
            std::set<int> pcs;
            for (int x : q.iv) pcs.insert(pc(r + x));
            if (q.iv.size() == 4) {
                if (!sounds(r + q.iv[3])) continue;
                // Seventh-superset rule (red-team M3): every eligible triad inside the seventh chord needs the pitch
                // class the seventh chord adds to it to be a chord tone by duration or metrical weight.
                bool ok = true;
                for (int r2 = 0; r2 < 12 && ok; ++r2)
                    for (std::size_t t = 0; t < 4 && ok; ++t) {
                        const auto& tq = qualities()[t];
                        std::set<int> tp;
                        for (int x : tq.iv) tp.insert(pc(r2 + x));
                        if (!std::includes(pcs.begin(), pcs.end(), tp.begin(), tp.end())) continue;
                        if (!triadEligible(r2, tq.iv)) continue;
                        for (int x : pcs)
                            if (!tp.count(x) && !chordTone(x)) ok = false;
                    }
                if (!ok) continue;
            }
            long long in = 0;
            for (int x : pcs) in += l.weights[static_cast<std::size_t>(x)];
            cands.push_back({r, q.name, double(in) / double(total), {pcs.begin(), pcs.end()}});
        }
    if (cands.empty()) {
        l.reason = "no_template";
        return l;
    }
    double best = 0;
    for (const auto& cd : cands) best = std::max(best, cd.coverage);
    l.coverage = best;
    if (best < o.coverageFloor) {
        l.reason = "low_coverage";
        return l;
    }
    std::vector<const Cand*> tied;
    for (const auto& cd : cands)
        if (best - cd.coverage <= kTieEps) tied.push_back(&cd);
    const auto mk = modeKeyOf(key);
    const Cand* win = nullptr;
    if (tied.size() == 1) {
        win = tied.front();
    } else {
        std::vector<const Cand*> pool;
        if (mk)
            for (const auto* cd : tied)
#ifdef MG_PLANT_4191_TIE  // planted fault for the tests only (never defined in a build of record): ties by the new names
                if (!romanForWide(*mk, cd->root, cd->quality).empty()) pool.push_back(cd);
#else
                if (!romanFor(*mk, cd->root, cd->quality).empty()) pool.push_back(cd);  // MG-4191: the present table
#endif
        if (pool.size() == 1) {
            win = pool.front();
        } else {
            if (pool.empty()) pool = tied;
            std::vector<const Cand*> byBass;
            if (l.bass >= 0)
                for (const auto* cd : pool)
                    if (cd->root == pc(l.bass)) byBass.push_back(cd);
            if (byBass.size() == 1) win = byBass.front();
        }
    }
    if (!win) {
        l.reason = "tie";
        for (const auto* cd : tied) l.tied.emplace_back(cd->root, cd->quality);
        std::sort(l.tied.begin(), l.tied.end());
        return l;
    }
    l.root = win->root;
    l.quality = win->quality;
    l.pitchClasses = win->pcs;
    const std::string roman = mk ? romanForWide(*mk, win->root, win->quality) : std::string();  // MG-4191
    if (roman.empty()) {
        l.status = SpanLabel::Status::Unknown;
        l.roman = "unknown";
    } else {
        l.status = SpanLabel::Status::Labelled;
        l.roman = roman;
    }
    return l;
}

Json toJson(const SpanLabel& l) {
    JsonObject o;
    o["status"] = Json(l.status == SpanLabel::Status::Labelled ? "labelled"
                       : l.status == SpanLabel::Status::Unknown ? "unknown"
                                                                 : "unlabelled");
    o["roman"] = l.roman.empty() ? Json() : Json(l.roman);
    o["reason"] = l.reason.empty() ? Json() : Json(l.reason);
    o["root"] = l.root >= 0 ? Json(l.root) : Json();
    o["quality"] = l.quality.empty() ? Json() : Json(l.quality);
    o["pitch_classes"] = intArray(l.pitchClasses);
    o["coverage"] = Json(l.coverage);
    o["bass"] = l.bass >= 0 ? Json(l.bass) : Json();
    JsonArray w;
    for (auto x : l.weights) w.push_back(Json(static_cast<std::int64_t>(x)));
    o["weights"] = Json(std::move(w));
    JsonArray t;
    for (const auto& [r, q] : l.tied) t.push_back(Json(JsonArray{Json(r), Json(q)}));
    o["tied"] = Json(std::move(t));
    return Json(std::move(o));
}

// ---------------------------------------------------------------- chord-map mode (FR-004)

namespace {
CadenceModeReport chordMapOn(const Composition& input, const Composition& c, const VoiceSet& v, const CadenceOptions& o);
}  // namespace

CadenceModeReport checkCadencesChordMap(const Composition& c, const CadenceOptions& o) {
    if (o.voiceSeparation == VoiceSeparation::Sep1) {
        const Separated s = separateVoices(c, o);
        return chordMapOn(c, s.comp, s.v, o);
    }
    return chordMapOn(c, c, voicesFor(c, o), o);
}

namespace {
CadenceModeReport chordMapOn(const Composition& input, const Composition& c, const VoiceSet& v, const CadenceOptions& o) {
    CadenceModeReport r;
    r.mode = "chord_map";
    r.keySource = "declared";
    r.keyScope = "phrase_end";
    fillVoices(input, c, v, r, o.quantisationGuard);
    if (c.keyDeclared) r.key = c.key;
    if (c.chords.empty()) {
        addNa(r, std::nullopt, "no_chord_map");
        finish(r);
        return r;
    }
    if (!c.keyDeclared || !modeKeyOf(c.key)) {
        addNa(r, std::nullopt, "no_key", c.keyDeclared ? "unsupported_mode" : "");
        finish(r);
        return r;
    }
    const auto spans = mergedChords(c);
    std::vector<PhraseEntry> entries;
    if (o.phraseEnds) {
        if (o.phraseEnds->empty()) {
            addNa(r, std::nullopt, "no_phrase_end");
            finish(r);
            return r;
        }
        Tick end = c.endTick();
        for (const auto& s : spans) end = std::max(end, s.end);
        entries = declaredEnds(*o.phraseEnds, end);
    } else {
        entries = fromSections(c, [&](Tick t) -> std::optional<Tick> {
            for (const auto& s : spans)
                if (s.start <= t && t < s.end) return s.start;
            return std::nullopt;
        });
        if (entries.empty()) {
            addNa(r, std::nullopt, "no_phrase_end");
            finish(r);
            return r;
        }
    }
    auto keyAt = [&](Tick t) {
        KeySignature k = c.key;
        Tick best = -1;
        for (const auto& kc : c.keyChanges) {
            const Tick kt = c.timeMap.barToTick(kc.bar);
            if (kt <= t && kt >= best) {
                best = kt;
                k = kc.key;
            }
        }
        return k;
    };
    for (const auto& e : entries) {
        if (!e.found) {
            addNa(r, e.at, "unknown_phrase_end", e.detail);
            continue;
        }
        const Tick tf = e.tf;
        r.phraseEnds.push_back(tf);
        const auto mk = modeKeyOf(keyAt(tf));
        if (!mk) {
            addNa(r, tf, "unknown_chord", "unsupported_mode");
            continue;
        }
        const MergedSpan* pen = nullptr;
        const MergedSpan* fin = nullptr;
        for (const auto& s : spans) {
            if (s.end == tf) pen = &s;
            if (s.start == tf) fin = &s;
        }
        const std::string penRoman = pen ? declaredRoman(*mk, *pen) : std::string();
        const std::string finRoman = fin ? declaredRoman(*mk, *fin) : std::string();
        if (!pen || !fin || !inVocabulary(*mk, penRoman) || !inVocabulary(*mk, finRoman)) {
            std::string named = outsideName(*mk, penRoman);  // MG-4191: the penultimate first
            if (named.empty()) named = outsideName(*mk, finRoman);
            addNa(r, tf, "unknown_chord", named);
            continue;
        }
        SpanView pv{penRoman, pen->root, pen->pcs, std::nullopt};
        SpanView fv{finRoman, fin->root, fin->pcs, std::nullopt};
        std::optional<int> top;
        if (!v.order.empty()) {
            pv.bass = bassAt(c.tracks[v.order.back()], pen->start, 0);
            fv.bass = bassAt(c.tracks[v.order.back()], fin->start, 0);
            top = topOf(c.tracks[v.order.front()], pen->start, fin->start, fin->end, 0);
        }
        r.findings.push_back(makeFinding(c, v, tf, *mk, pv, fv, top, classify(*mk, pv, fv, top)));
    }
    finish(r);
    return r;
}
}  // namespace

// ---------------------------------------------------------------- realised mode (FR-005, FR-006, FR-009)

namespace {

struct HSpan {
    Tick start = 0, end = 0;
    SpanLabel label;
};

bool sameLabel(const SpanLabel& a, const SpanLabel& b) {
    return a.status == b.status && a.roman == b.roman && a.root == b.root && a.quality == b.quality && a.reason == b.reason;
}

std::string labelWord(const SpanLabel& l) {
    if (l.status == SpanLabel::Status::Unlabelled) return "unlabelled:" + l.reason;
    return l.roman;
}

// Harmonic segmentation (FR-006, red-team B1): beat windows, extra cuts at phrase ends and section boundaries, same
// labels merged across window cuts but never across a hard cut. Each span is labelled again over its whole extent; a
// span keeps its windows' common label.
std::vector<HSpan> harmonicSpans(const Composition& c, const KeySignature& key, const std::vector<std::size_t>& voices,
                                 const std::set<Tick>& hardCuts, Tick songEnd, const SpanLabelOptions& lo) {
    std::vector<HSpan> out;
    if (songEnd <= 0) return out;
    std::set<Tick> cuts = {0, songEnd};
    for (int b = 0;; ++b) {
        const Tick bs = c.timeMap.barToTick(b);
        if (bs >= songEnd) break;
        const Tick pb = c.timeMap.ticksPerBeat(b), bl = c.timeMap.ticksPerBar(b);
        if (pb <= 0 || bl <= 0) break;
        for (Tick t = bs; t < bs + bl && t < songEnd; t += pb) cuts.insert(t);
    }
    for (Tick t : hardCuts)
        if (t > 0 && t < songEnd) cuts.insert(t);
    std::vector<Tick> pts(cuts.begin(), cuts.end());
    for (std::size_t i = 0; i + 1 < pts.size(); ++i) {
        SpanLabel l = labelSpan(c, pts[i], pts[i + 1], key, voices, lo);
        const bool hard = hardCuts.count(pts[i]) > 0;
        if (!out.empty() && !hard && sameLabel(out.back().label, l)) {
            out.back().end = pts[i + 1];
            continue;
        }
        out.push_back({pts[i], pts[i + 1], std::move(l)});
    }
    // Span evidence: the label over the whole span (same chord as the windows'; coverage and weights of the span).
    for (auto& s : out) {
        SpanLabel whole = labelSpan(c, s.start, s.end, key, voices, lo);
        if (sameLabel(whole, s.label)) s.label = std::move(whole);
    }
    return out;
}

CadenceModeReport realisedOn(const Composition& input, const Composition& c, const VoiceSet& v, const KeySignature* key,
                             const std::string& source, const Json& keyEstimate, const std::string& naDetail,
                             const CadenceOptions& o);

// MG-890: with sep/1 the readings run on the separated copy; the key (estimated on the input) and the quantisation
// guard (input notes) do not change.
CadenceModeReport realisedWith(const Composition& c, const KeySignature* key, const std::string& source,
                               const Json& keyEstimate, const std::string& naDetail, const CadenceOptions& o) {
    if (o.voiceSeparation == VoiceSeparation::Sep1) {
        const Separated s = separateVoices(c, o);
        return realisedOn(c, s.comp, s.v, key, source, keyEstimate, naDetail, o);
    }
    return realisedOn(c, c, voicesFor(c, o), key, source, keyEstimate, naDetail, o);
}

CadenceModeReport realisedOn(const Composition& input, const Composition& c, const VoiceSet& v, const KeySignature* key,
                             const std::string& source, const Json& keyEstimate, const std::string& naDetail,
                             const CadenceOptions& o) {
    CadenceModeReport r;
    r.mode = "realised_notes";
    r.keySource = source;
    r.keyEstimate = keyEstimate;
    r.keyScope = "song";
    r.coverageFloor = o.label.coverageFloor;
    r.limitations = {"appoggiatura_at_tc"};
    fillVoices(input, c, v, r, o.quantisationGuard);
    if (key) r.key = *key;
    const auto mk = key ? modeKeyOf(*key) : std::nullopt;
    if (!mk) {
        addNa(r, std::nullopt, "no_key", key ? "unsupported_mode" : naDetail);
        finish(r);
        return r;
    }
    if (o.phraseEnds && o.phraseEnds->empty()) {
        addNa(r, std::nullopt, "no_phrase_end");
        finish(r);
        return r;
    }
    const Tick songEnd = songEndOf(c);
    const Tick tol = onsetTolerance(c);
    std::set<Tick> hard = sectionBoundaries(c);
    if (o.phraseEnds)
        for (Tick t : *o.phraseEnds) hard.insert(t);
    const auto spans = harmonicSpans(c, *key, v.order, hard, songEnd, o.label);
    {
        JsonArray a;
        for (const auto& s : spans) a.push_back(Json(JsonArray{Json(s.start), Json(s.end), Json(labelWord(s.label))}));
        r.spans = Json(std::move(a));
    }
    std::vector<PhraseEntry> entries;
    if (o.phraseEnds) {
        entries = declaredEnds(*o.phraseEnds, songEnd);
    } else {
        entries = fromSections(c, [&](Tick t) -> std::optional<Tick> {
            if (!somethingSounds(c, v.order, t)) return std::nullopt;
            for (const auto& s : spans)
                if (s.start <= t && t < s.end) return s.start;
            return std::nullopt;
        });
        if (entries.empty()) {
            addNa(r, std::nullopt, "no_phrase_end");
            finish(r);
            return r;
        }
    }
    for (const auto& e : entries) {
        if (!e.found) {
            addNa(r, e.at, "unknown_phrase_end", e.detail);
            continue;
        }
        const Tick tf = e.tf;
        r.phraseEnds.push_back(tf);
        if (tf == 0) {
            addNa(r, tf, "no_penultimate");
            continue;
        }
        const HSpan* pen = nullptr;
        const HSpan* fin = nullptr;
        for (const auto& s : spans) {
            if (s.end == tf) pen = &s;
            if (s.start == tf) fin = &s;
        }
        if (!pen || !fin) {
            addNa(r, tf, "unknown_phrase_end");
            continue;
        }
        bool skip = false;
        for (const HSpan* s : {pen, fin}) {
            if (s->label.status == SpanLabel::Status::Unlabelled) {
                addNa(r, tf, "unlabelled_span", s->label.reason);
                skip = true;
                break;
            }
            if (s->label.status == SpanLabel::Status::Unknown || !inVocabulary(*mk, s->label.roman)) {
                // MG-4191: the detail names one of the four, the penultimate first, looking at both spans
                std::string named;
                for (const HSpan* n : {pen, fin})
                    if (named.empty() && n->label.status == SpanLabel::Status::Labelled) named = outsideName(*mk, n->label.roman);
                addNa(r, tf, "unknown_chord", named);
                skip = true;
                break;
            }
        }
        if (skip) continue;
        SpanView pv{pen->label.roman, pen->label.root, pen->label.pitchClasses, std::nullopt};
        SpanView fv{fin->label.roman, fin->label.root, fin->label.pitchClasses, std::nullopt};
        std::optional<int> top;
        if (!v.order.empty()) {
            pv.bass = bassAt(c.tracks[v.order.back()], pen->start, tol);
            fv.bass = bassAt(c.tracks[v.order.back()], fin->start, tol);
            top = topOf(c.tracks[v.order.front()], pen->start, fin->start, fin->end, tol);
        }
        auto f = makeFinding(c, v, tf, *mk, pv, fv, top, classify(*mk, pv, fv, top));
        auto& ev = f.evidence;
        ev["spans"] = Json(JsonObject{{"final", Json(JsonArray{Json(fin->start), Json(fin->end)})},
                                      {"penultimate", Json(JsonArray{Json(pen->start), Json(pen->end)})}});
        ev["labels"] = Json(JsonObject{{"final", toJson(fin->label)}, {"penultimate", toJson(pen->label)}});
        ev["key_source"] = Json(source);
        r.findings.push_back(std::move(f));
    }
    finish(r);
    return r;
}

}  // namespace

CadenceModeReport checkCadencesRealisedWithKey(const Composition& c, const KeySignature& supplied, const CadenceOptions& o) {
    return realisedWith(c, &supplied, "supplied", Json(), "", o);
}

Result<CadenceModeReport> checkCadencesRealised(const Composition& c, const analysis::KeyEstimateResult& k,
                                                const CadenceOptions& o) {
    if (k.options.mode != analysis::KeyMode::NotesOnly)
        return Result<CadenceModeReport>::fail("cadence.key_not_notes_only",
                                               "the realised mode takes a notes_only key estimate (MG-736)");
    const Json kj = analysis::toJson(k);
    if (!k.defined || !k.key) return realisedWith(c, nullptr, "notes_only", kj, k.reason, o);
    if (k.tied) return realisedWith(c, nullptr, "notes_only", kj, "tied", o);
    return realisedWith(c, &*k.key, "notes_only", kj, "", o);
}

Result<CadenceResult> checkCadences(const Composition& c, const CadenceOptions& o) {
    analysis::KeyOptions ko;
    ko.mode = analysis::KeyMode::NotesOnly;
    auto k = analysis::estimateKeyWith(c, ko);
    if (!k) return Result<CadenceResult>::fail(k.error().code, k.error().message);
    auto realised = checkCadencesRealised(c, k.value(), o);
    if (!realised) return Result<CadenceResult>::fail(realised.error().code, realised.error().message);
    CadenceResult res;
    res.realised = std::move(realised.value());
    res.chordMap = checkCadencesChordMap(c, o);
    return res;
}

// ---------------------------------------------------------------- JSON

Json findingToJson(const CadenceFinding& f) {
    JsonObject o;
    o["schema"] = Json("mg.theory.finding/1");
    o["rule_id"] = Json("cad.type");
    o["subtype"] = Json(f.subtype);
    o["definitions_sha256"] = Json(kTheoryDefinitionsSha256);
    o["tracks"] = intArray(f.tracks);
    o["voices"] = stringArray(f.voices);
    o["bar"] = Json(f.bar);
    o["beat"] = Json(f.beat);
    o["tick"] = Json(f.tick);
    o["severity"] = Json("info");
    o["evidence"] = f.evidence;
    o["label_source"] = Json("checker");
    return Json(std::move(o));
}

Json toJson(const CadenceModeReport& r) {
    JsonObject o;
    o["mode"] = Json(r.mode);
    o["definitions_sha256"] = Json(kTheoryDefinitionsSha256);
    if (r.key) {
        const auto mk = modeKeyOf(*r.key);
        o["key"] = mk ? keyJson(*mk) : Json(JsonObject{{"scale", Json(r.key->scale)}, {"tonic_pc", Json(pc(r.key->tonic))}});
    } else {
        o["key"] = Json();
    }
    o["key_source"] = Json(r.keySource);
    if (!r.keyEstimate.isNull()) o["key_estimate"] = r.keyEstimate;
    o["key_scope"] = Json(r.keyScope);
    o["voice_order"] = Json(r.voiceOrderSource);
    o["voices"] = stringArray(r.voices);
    o["scope"] = Json(r.scope);
    o["scope_flags"] = stringArray(r.scopeFlags);
    o["polyphonic_tracks"] = intArray(r.polyphonicTracks);
    o["off_grid_notes"] = Json(static_cast<std::int64_t>(r.offGridNotes));
    if (r.quantisationGuard == QuantisationGuard::V2) o["quantisation_guard"] = Json(kQuantisationGuardV2);
    if (r.voiceSeparation == VoiceSeparation::Sep1) {  // MG-890 (seam deviation 3)
        o["voice_separation"] = Json(kVoiceSeparationSep1);
        o["separated_tracks"] = intArray(r.separatedTracks);
    }
    if (r.mode == "realised_notes") {
        o["coverage_floor"] = Json(r.coverageFloor);
        o["limitations"] = stringArray(r.limitations);
        o["spans"] = r.spans;
    }
    JsonArray pe;
    for (Tick t : r.phraseEnds) pe.push_back(Json(t));
    o["phrase_ends"] = Json(std::move(pe));
    JsonArray fs;
    for (const auto& f : r.findings) fs.push_back(findingToJson(f));
    o["findings"] = Json(std::move(fs));
    JsonArray na;
    for (const auto& n : r.notApplicable) {
        JsonObject e;
        e["rule_id"] = Json("cad.type");
        e["tick"] = n.tick ? Json(*n.tick) : Json();
        e["reason"] = Json(n.reason);
        if (!n.detail.empty()) e["detail"] = Json(n.detail);
        na.push_back(Json(std::move(e)));
    }
    o["not_applicable"] = Json(std::move(na));
    return Json(std::move(o));
}

Json toJson(const CadenceResult& r) {
    return Json(JsonObject{{"schema", Json("mg.theory.cadence_result/1")},
                           {"realised_notes", toJson(r.realised)},
                           {"chord_map", toJson(r.chordMap)}});
}

}  // namespace mg::theory
