// MG-707 (R6-136) metamorphic relation library. See include/midigenesis/analysis/metamorphic_relations.h and
// docs/lab/engineering/rounds/round6/contracts/metamorphic-relations.md. Qt-free, offline, deterministic.
#include "midigenesis/analysis/metamorphic_relations.h"

#include <algorithm>
#include <array>
#include <functional>
#include <map>
#include <numeric>
#include <set>

#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/theory/theory.h"

namespace mg::analysis::mr {
namespace {

using EK = ExpectationKind;
using CC = ComponentClass;
using SC = ScoreComponent;

constexpr int kDrum = kPercussionChannel;

template <class T>
Result<CaseResult<T>> badParameter(const std::string& rule, const std::string& message) {
    return Result<CaseResult<T>>::fail("mr.bad_parameter", rule + ": " + message);
}

// One expectation row in ComponentClass order: kinds and maps.
ExpectationSet makeSet(std::string variant, std::vector<std::pair<EK, std::string>> rows, std::vector<SC> footprint) {
    ExpectationSet s;
    s.variant = std::move(variant);
    for (std::size_t i = 0; i < rows.size(); ++i)
        s.expectations.push_back(Expectation{static_cast<CC>(i), rows[i].first, std::move(rows[i].second)});
    s.footprint = std::move(footprint);
    return s;
}
std::pair<EK, std::string> inv() { return {EK::Invariant, ""}; }
std::pair<EK, std::string> und() { return {EK::Undeclared, ""}; }
std::pair<EK, std::string> eqv(std::string m) { return {EK::Equivariant, std::move(m)}; }
std::pair<EK, std::string> kc(std::string m) { return {EK::KnownChange, std::move(m)}; }

std::vector<RelationInfo> buildCatalogue() {
    std::vector<RelationInfo> c;
    // Rows in ComponentClass order: pitch_absolute, pitch_relative, key, spelling, onset_ticks, metre_position,
    // bar_relative, duration_ticks, seconds, tempo, per_track, channel, section_local, song_recurrence, drums.
    c.push_back(RelationInfo{"transpose", Form::Composition, "k in +/-1..11 semitones", true, "transpose by -k",
        {makeSet("", {eqv("+k semitones"), inv(), eqv("tonic +k mod 12"), kc("chord symbols re-spelled for the new key"), inv(), inv(),
                      inv(), inv(), inv(), inv(), inv(), inv(), inv(), inv(), inv()},
                 {SC::PitchedNotePitch, SC::ChordPitch, SC::ChordSymbol, SC::Key})}});
    c.push_back(RelationInfo{"tempo_scale", Form::Composition, "s in {0.5, 0.75, 1.5, 2} (tempo map only)", true, "tempo_scale by 1/s",
        {makeSet("", {inv(), inv(), inv(), inv(), inv(), inv(), inv(), inv(), eqv("x 1/s (within 0.5 us per quarter)"), eqv("x s"),
                      inv(), inv(), inv(), inv(), inv()},
                 {SC::TempoMap})}});
    c.push_back(RelationInfo{"time_shift", Form::Composition,
        "whole bars n != 0 (bars of the first meter); sub-beat ticks 0 < |d| < one beat of the first meter", true,
        "time_shift by the opposite amount",
        {makeSet("bars", {inv(), inv(), inv(), inv(), eqv("+n bars of ticks"), inv(), inv(), inv(), eqv("+ length of n bars"), inv(),
                          inv(), inv(), inv(), inv(), inv()},
                 {SC::NoteTiming, SC::Controls, SC::ChordTiming, SC::TempoMap, SC::MeterMap, SC::KeyTiming, SC::Sections}),
         makeSet("ticks", {inv(), inv(), inv(), inv(), eqv("+d ticks"), kc("onsets move later by d within the beat and bar (earlier for d < 0)"),
                           und(), inv(), und(), inv(), inv(), inv(), und(), und(), und()},
                 {SC::NoteTiming, SC::Controls, SC::ChordTiming})}});
    c.push_back(RelationInfo{"track_reorder", Form::Composition, "permutation p of track indices (out[i] = in[p[i]])", true,
        "inverse permutation",
        {makeSet("", {inv(), inv(), inv(), inv(), inv(), inv(), inv(), inv(), inv(), inv(), eqv("permuted by p"), inv(), inv(), inv(), inv()},
                 {SC::TrackOrder})}});
    c.push_back(RelationInfo{"channel_remap", Form::Composition, "permutation p of MIDI channels 0..15 with p[9] = 9 (channel 10 fixed)",
        true, "inverse permutation",
        {makeSet("", {inv(), inv(), inv(), inv(), inv(), inv(), inv(), inv(), inv(), inv(), inv(), eqv("channel c -> p[c], channel 10 fixed"),
                      inv(), inv(), inv()},
                 {SC::TrackChannel})}});
    c.push_back(RelationInfo{"enharmonic_respell", Form::Both, "mode black_keys | full (MGL note names and absolute chord symbols)",
        true, "itself (involution)",
        {makeSet("", {inv(), inv(), inv(), kc("every respellable name becomes its enharmonic twin"), inv(), inv(), inv(), inv(), inv(),
                      inv(), inv(), inv(), inv(), inv(), inv()},
                 {})}});
    c.push_back(RelationInfo{"section_reorder", Form::Mgl, "permutation p of SECTION indices with p[0] = 0 (first section first)",
        true, "inverse permutation",
        {makeSet("", {und(), und(), inv(), inv(), kc("material moves with its section"), und(), und(), und(), und(), inv(), und(), inv(),
                      eqv("permuted by p"), und(), und()},
                 {})}});
    return c;
}

bool isPermutation(const std::vector<int>& p, std::size_t n) {
    if (p.size() != n) return false;
    std::vector<bool> seen(n, false);
    for (int v : p) {
        if (v < 0 || static_cast<std::size_t>(v) >= n || seen[static_cast<std::size_t>(v)]) return false;
        seen[static_cast<std::size_t>(v)] = true;
    }
    return true;
}
bool isIdentity(const std::vector<int>& p) {
    for (std::size_t i = 0; i < p.size(); ++i)
        if (p[i] != static_cast<int>(i)) return false;
    return true;
}
int mod12(int v) { return ((v % 12) + 12) % 12; }

bool sameTempos(const TimeMap& a, const TimeMap& b) {
    if (a.tempos().size() != b.tempos().size()) return false;
    for (std::size_t i = 0; i < a.tempos().size(); ++i)
        if (a.tempos()[i].tick != b.tempos()[i].tick || a.tempos()[i].microsPerQuarter != b.tempos()[i].microsPerQuarter) return false;
    return true;
}
bool sameMeters(const TimeMap& a, const TimeMap& b) {
    if (a.meters().size() != b.meters().size()) return false;
    for (std::size_t i = 0; i < a.meters().size(); ++i) {
        const auto& x = a.meters()[i];
        const auto& y = b.meters()[i];
        if (x.bar != y.bar || x.numerator != y.numerator || x.denominator != y.denominator) return false;
    }
    return true;
}

// Rebuilds a time map with the given entries (tick 0 / bar 0 entries replace the defaults).
TimeMap rebuild(int ppq, const std::vector<TempoChange>& tempos, const std::vector<MeterChange>& meters) {
    TimeMap m(ppq);
    for (const auto& t : tempos) m.setTempoMicros(t.tick, t.microsPerQuarter);
    for (const auto& x : meters) m.setMeter(x.bar, x.numerator, x.denominator);
    return m;
}

// round(m * num / den), half up, in 64-bit.
std::int64_t roundRatio(std::int64_t m, std::int64_t num, std::int64_t den) { return (2 * m * num + den) / (2 * den); }

Rational reduce(Rational r) {
    const std::int64_t g = std::gcd(r.num < 0 ? -r.num : r.num, r.den < 0 ? -r.den : r.den);
    if (g > 0) { r.num /= g; r.den /= g; }
    if (r.den < 0) { r.num = -r.num; r.den = -r.den; }
    return r;
}

KeySignature keyAtTick(const Composition& c, Tick t) {
    KeySignature k = c.key;
    const int bar = t >= 0 ? c.timeMap.tickToBar(t).bar : 0;
    for (const auto& kc2 : c.keyChanges)
        if (kc2.bar <= bar) k = kc2.key;
    return k;
}

// ---- enharmonic twins ----
struct Spelled { char letter = 'C'; int acc = 0; };  // acc: -1 flat, +1 sharp, 0 natural
// Twin of a letter+accidental and the octave change it needs; false when none in this mode.
bool twinOf(Spelled s, RespellMode mode, Spelled& out, int& octaveDelta) {
    octaveDelta = 0;
    static const std::array<std::pair<std::pair<char, int>, std::pair<char, int>>, 5> black = {{
        {{'C', 1}, {'D', -1}}, {{'D', 1}, {'E', -1}}, {{'F', 1}, {'G', -1}}, {{'G', 1}, {'A', -1}}, {{'A', 1}, {'B', -1}}}};
    for (const auto& [a, b] : black) {
        if (a.first == s.letter && a.second == s.acc) { out = {b.first, b.second}; return true; }
        if (b.first == s.letter && b.second == s.acc) { out = {a.first, a.second}; return true; }
    }
    if (mode != RespellMode::Full) return false;
    struct Edge { char l1; int a1; char l2; int a2; int d12; };  // name1 at octave o == name2 at octave o + d12
    static const std::array<Edge, 4> edges = {{{'B', 0, 'C', -1, 1}, {'E', 0, 'F', -1, 0}, {'C', 0, 'B', 1, -1}, {'F', 0, 'E', 1, 0}}};
    for (const auto& e : edges) {
        if (e.l1 == s.letter && e.a1 == s.acc) { out = {e.l2, e.a2}; octaveDelta = e.d12; return true; }
        if (e.l2 == s.letter && e.a2 == s.acc) { out = {e.l1, e.a1}; octaveDelta = -e.d12; return true; }
    }
    return false;
}
// Parses "[A-G](#|b)?" at the start of `s`; returns the length consumed (0 if not a single-accidental name).
std::size_t parseClass(std::string_view s, Spelled& out) {
    if (s.empty() || s[0] < 'A' || s[0] > 'G') return 0;
    out.letter = s[0];
    out.acc = 0;
    std::size_t p = 1;
    if (p < s.size() && (s[p] == '#' || s[p] == 'b')) { out.acc = s[p] == '#' ? 1 : -1; ++p; }
    return p;
}
std::string classText(Spelled s) { return std::string(1, s.letter) + (s.acc > 0 ? "#" : s.acc < 0 ? "b" : ""); }

// Calls fn(name, isChord) for every spelling site of the document, in a fixed order.
void forEachSpelling(mgl::Document& d, const std::function<void(std::string&, bool)>& fn) {
    for (auto& t : d.themes) {
        for (auto& m : t.motif)
            if (mgl::isPitchName(m)) fn(m, false);
        if (t.intervals && mgl::isPitchName(t.intervals->start)) fn(t.intervals->start, false);
        for (auto& x : t.transforms)
            if (x.axis && mgl::isPitchName(*x.axis)) fn(*x.axis, false);
    }
    for (auto& ph : d.phrases)
        for (auto& it : ph.items)
            for (auto& x : it.transforms)
                if (x.axis && mgl::isPitchName(*x.axis)) fn(*x.axis, false);
    for (auto& t : d.tracks) {
        if (t.registerLow && mgl::isPitchName(*t.registerLow)) fn(*t.registerLow, false);
        if (t.registerHigh && mgl::isPitchName(*t.registerHigh)) fn(*t.registerHigh, false);
    }
    for (auto& p : d.patches)
        for (auto& op : p.ops)
            if (op.pitch && mgl::isPitchName(*op.pitch)) fn(*op.pitch, false);
    std::function<void(std::vector<mgl::HarmonyBar>&)> bars = [&](std::vector<mgl::HarmonyBar>& bs) {
        for (auto& b : bs) {
            for (auto& ch : b.chords)
                if (!mgl::isRomanNumeral(ch)) fn(ch, true);
            bars(b.group);
        }
    };
    for (auto& h : d.harmonies) bars(h.bars);
}

std::vector<std::pair<std::string, bool>> spellings(const mgl::Document& d) {
    mgl::Document copy = d;
    std::vector<std::pair<std::string, bool>> out;
    forEachSpelling(copy, [&](std::string& s, bool chord) { out.emplace_back(s, chord); });
    return out;
}

// ---- score comparison ----
struct Alignment {
    std::vector<std::pair<std::size_t, std::size_t>> pairs;  // (before index, after index)
    bool orderChanged = false;
    bool setChanged = false;
};
Alignment alignTracks(const Composition& a, const Composition& b) {
    Alignment al;
    auto uniqueIds = [](const Composition& c) {
        std::set<StableId> s;
        for (const auto& t : c.tracks) s.insert(t.id);
        return s.size() == c.tracks.size() ? s : std::set<StableId>{};
    };
    const auto ia = uniqueIds(a), ib = uniqueIds(b);
    if (!a.tracks.empty() && !ia.empty() && ia == ib) {
        for (std::size_t i = 0; i < a.tracks.size(); ++i)
            for (std::size_t j = 0; j < b.tracks.size(); ++j)
                if (a.tracks[i].id == b.tracks[j].id) {
                    al.pairs.emplace_back(i, j);
                    if (i != j) al.orderChanged = true;
                }
        return al;
    }
    al.setChanged = a.tracks.size() != b.tracks.size();
    for (std::size_t i = 0; i < std::min(a.tracks.size(), b.tracks.size()); ++i) al.pairs.emplace_back(i, i);
    return al;
}

void addOnce(std::vector<SC>& v, SC c) {
    if (std::find(v.begin(), v.end(), c) == v.end()) v.push_back(c);
}

}  // namespace

// ---------------- catalogue ----------------

const std::vector<RelationInfo>& catalogue() {
    static const std::vector<RelationInfo> c = buildCatalogue();
    return c;
}
const RelationInfo* findRelation(std::string_view name) {
    for (const auto& r : catalogue())
        if (r.name == name) return &r;
    return nullptr;
}
std::string kindName(ExpectationKind k) {
    switch (k) {
        case EK::Invariant: return "invariant";
        case EK::Equivariant: return "equivariant";
        case EK::KnownChange: return "known-change";
        case EK::Undeclared: return "undeclared";
    }
    return "undeclared";
}
std::string className(ComponentClass c) {
    static const char* n[] = {"pitch_absolute", "pitch_relative", "key", "spelling", "onset_ticks", "metre_position", "bar_relative",
                              "duration_ticks", "seconds", "tempo", "per_track", "channel", "section_local", "song_recurrence", "drums"};
    return n[static_cast<int>(c)];
}
std::string componentName(ScoreComponent c) {
    static const char* n[] = {"pitched_note_pitch", "drum_note_pitch", "note_timing", "note_attributes", "controls", "track_meta",
                              "track_channel", "track_order", "chord_pitch", "chord_symbol", "chord_timing", "key", "key_timing",
                              "tempo_map", "meter_map", "sections", "song_meta"};
    return n[static_cast<int>(c)];
}
std::string outcomeName(CaseOutcome o) {
    switch (o) {
        case CaseOutcome::Applied: return "applied";
        case CaseOutcome::Identity: return "identity";
        case CaseOutcome::Inapplicable: return "inapplicable";
    }
    return "applied";
}

std::vector<int> invertPermutation(const std::vector<int>& perm) {
    std::vector<int> inv(perm.size(), 0);
    for (std::size_t i = 0; i < perm.size(); ++i)
        if (perm[i] >= 0 && static_cast<std::size_t>(perm[i]) < perm.size()) inv[static_cast<std::size_t>(perm[i])] = static_cast<int>(i);
    return inv;
}

std::vector<std::uint8_t> smfBytes(const Composition& c) { return midi::writeSmf(midi::compositionToSmf(c)); }

// ---------------- transforms ----------------

Result<CaseResult<Composition>> transpose(const Composition& c, int k) {
    if (k == 0 || k < -11 || k > 11) return badParameter<Composition>("transpose.range", "semitones must be +/-1..11, got " + std::to_string(k));
    CaseResult<Composition> r;
    for (const auto& t : c.tracks) {
        if (t.channel == kDrum) continue;
        for (const auto& n : t.notes)
            if (n.pitch + k < 0 || n.pitch + k > 127) {
                r.outcome = CaseOutcome::Inapplicable;
                r.reason = "transpose.out_of_range";
                r.value = c;
                return r;
            }
    }
    Composition out = c;
    for (auto& t : out.tracks) {
        if (t.channel == kDrum) continue;
        for (auto& n : t.notes) { n.pitch += k; ++r.changed; }
    }
    out.key.tonic = mod12(out.key.tonic + k);
    for (auto& kc2 : out.keyChanges) kc2.key.tonic = mod12(kc2.key.tonic + k);
    for (auto& ch : out.chords) {
        const auto old = ch.symbol.empty() ? Result<theory::Chord>::fail("x", "x") : theory::parseChordSymbol(ch.symbol);
        ch.root = mod12(ch.root + k);
        for (auto& pcv : ch.pitchClasses) pcv = mod12(pcv + k);
        if (ch.bass >= 0) ch.bass = mod12(ch.bass + k);
        if (old.ok()) {
            const KeySignature key = keyAtTick(out, ch.start);
            auto nc = theory::makeChord(ch.root, old.value().quality.symbol, ch.bass);
            if (nc.ok()) ch.symbol = nc.value().symbol(theory::keyPrefersFlats(key.tonic, key.scale));
        }
    }
    r.value = std::move(out);
    return r;
}

Result<CaseResult<Composition>> scaleTempo(const Composition& c, Rational factor) {
    const Rational f = reduce(factor);
    static const std::array<std::pair<int, int>, 6> allowed = {{{1, 2}, {3, 4}, {3, 2}, {2, 1}, {2, 3}, {4, 3}}};
    bool ok = false;
    for (const auto& [n, d] : allowed) ok = ok || (f.num == n && f.den == d);
    if (!ok) return badParameter<Composition>("tempo_scale.factor", "factor must be 1/2, 3/4, 3/2, 2 or an inverse 2/3, 4/3; got " +
                                                                    std::to_string(factor.num) + "/" + std::to_string(factor.den));
    CaseResult<Composition> r;
    std::vector<TempoChange> tempos = c.timeMap.tempos();
    for (auto& t : tempos) {
        const std::int64_t m = t.microsPerQuarter;
        const std::int64_t scaled = roundRatio(m, f.den, f.num);  // m / f
        if (scaled < 1 || scaled > 0xFFFFFF) {
            r.outcome = CaseOutcome::Inapplicable; r.reason = "tempo_scale.out_of_range"; r.value = c; return r;
        }
        if (roundRatio(scaled, f.num, f.den) != m) {  // the inverse factor must restore it exactly
            r.outcome = CaseOutcome::Inapplicable; r.reason = "tempo_scale.not_invertible"; r.value = c; return r;
        }
        t.microsPerQuarter = static_cast<std::uint32_t>(scaled);
        ++r.changed;
    }
    Composition out = c;
    out.timeMap = rebuild(c.timeMap.ppq(), tempos, c.timeMap.meters());
    r.value = std::move(out);
    return r;
}

Result<CaseResult<Composition>> shiftTime(const Composition& c, ShiftUnit unit, int amount) {
    CaseResult<Composition> r;
    auto inapplicable = [&](const char* why) {
        r.outcome = CaseOutcome::Inapplicable;
        r.reason = why;
        r.value = c;
        r.changed = 0;
        return r;
    };
    if (amount == 0) return badParameter<Composition>(unit == ShiftUnit::Bars ? "time_shift.zero" : "time_shift.not_sub_beat", "amount must be non-zero");
    Tick delta = 0;
    int bars = 0;
    if (unit == ShiftUnit::Bars) {
        bars = amount;
        delta = static_cast<Tick>(amount) * c.timeMap.ticksPerBar(0);
    } else {
        const Tick beat = c.timeMap.ticksPerBeat(0);
        if (amount <= -beat || amount >= beat)
            return badParameter<Composition>("time_shift.not_sub_beat", "|d| must be below one beat (" + std::to_string(beat) + " ticks)");
        delta = amount;
    }
    // Events: notes, controls, chords.
    Composition out = c;
    for (auto& t : out.tracks) {
        for (auto& n : t.notes) {
            n.start += delta;
            if (n.start < 0) return inapplicable("time_shift.before_start");
            ++r.changed;
        }
        for (auto& e : t.controls) {
            e.tick += delta;
            if (e.tick < 0) return inapplicable("time_shift.before_start");
            ++r.changed;
        }
    }
    for (auto& ch : out.chords) {
        ch.start += delta;
        if (ch.start < 0) return inapplicable("time_shift.before_start");
        ++r.changed;
    }
    if (unit == ShiftUnit::Bars) {
        const int m = bars < 0 ? -bars : 0;  // bars removed
        std::vector<TempoChange> tempos;
        for (const auto& t : c.timeMap.tempos()) {
            if (t.tick == 0) { tempos.push_back(t); continue; }
            if (bars < 0 && t.tick <= -delta) return inapplicable("time_shift.before_start");
            tempos.push_back(TempoChange{t.tick + delta, t.microsPerQuarter});
        }
        std::vector<MeterChange> meters;
        for (const auto& x : c.timeMap.meters()) {
            if (x.bar == 0) { meters.push_back(x); continue; }
            if (bars < 0 && x.bar <= m) return inapplicable("time_shift.before_start");
            meters.push_back(MeterChange{x.bar + bars, x.numerator, x.denominator});
        }
        for (auto& kc2 : out.keyChanges) {
            kc2.bar += bars;
            if (kc2.bar < 0) return inapplicable("time_shift.before_start");
        }
        for (auto& s : out.sections) {
            s.startBar += bars;
            if (s.startBar < 0) return inapplicable("time_shift.before_start");
        }
        out.timeMap = rebuild(c.timeMap.ppq(), tempos, meters);
    }
    r.value = std::move(out);
    return r;
}

Result<CaseResult<Composition>> reorderTracks(const Composition& c, const std::vector<int>& perm) {
    if (!isPermutation(perm, c.tracks.size()))
        return badParameter<Composition>("track_reorder.permutation", "not a permutation of the " + std::to_string(c.tracks.size()) + " track indices");
    CaseResult<Composition> r;
    Composition out = c;
    for (std::size_t i = 0; i < perm.size(); ++i) out.tracks[i] = c.tracks[static_cast<std::size_t>(perm[i])];
    r.outcome = isIdentity(perm) ? CaseOutcome::Identity : CaseOutcome::Applied;
    for (std::size_t i = 0; i < perm.size(); ++i) r.changed += perm[i] != static_cast<int>(i);
    r.value = std::move(out);
    return r;
}

Result<CaseResult<Composition>> remapChannels(const Composition& c, const std::vector<int>& perm16) {
    if (!isPermutation(perm16, 16)) return badParameter<Composition>("channel_remap.permutation", "not a permutation of channels 0..15");
    if (perm16[kDrum] != kDrum) return badParameter<Composition>("channel_remap.drum_channel", "channel 10 (index 9) must map to itself");
    CaseResult<Composition> r;
    Composition out = c;
    for (auto& t : out.tracks) {
        if (t.channel < 0 || t.channel > 15 || t.channel == kDrum) continue;
        const int to = perm16[static_cast<std::size_t>(t.channel)];
        if (to != t.channel) { t.channel = to; ++r.changed; }
    }
    r.outcome = r.changed ? CaseOutcome::Applied : CaseOutcome::Identity;
    r.value = std::move(out);
    return r;
}

CaseResult<Composition> respellComposition(const Composition& c) {
    CaseResult<Composition> r;
    r.outcome = CaseOutcome::Identity;
    r.value = c;
    return r;
}

std::string respellPitchName(std::string_view name, RespellMode mode) {
    if (!mgl::isPitchName(name)) return {};
    Spelled s;
    const std::size_t p = parseClass(name, s);
    if (p == 0 || p >= name.size() || name[p] == '#' || name[p] == 'b') return {};  // double accidentals: no twin
    const std::string oct(name.substr(p));
    const int octave = oct == "-1" ? -1 : oct[0] - '0';
    Spelled t;
    int d = 0;
    if (!twinOf(s, mode, t, d)) return {};
    const int no = octave + d;
    if (no < -1 || no > 9) return {};
    const std::string out = classText(t) + std::to_string(no);
    auto a = mgl::pitchToMidi(name), b = mgl::pitchToMidi(out);
    if (!a.ok() || !b.ok() || a.value() != b.value()) return {};
    return out;
}

std::string respellChordSymbol(std::string_view symbol, RespellMode mode) {
    if (symbol.empty() || mgl::isRomanNumeral(symbol)) return {};
    const std::string sym(symbol);
    auto before = theory::parseChordSymbol(sym);
    if (!before.ok()) return {};
    Spelled root;
    const std::size_t p = parseClass(sym, root);
    if (p == 0) return {};
    std::string rest = sym.substr(p);
    std::string bassText;
    std::size_t slash = rest.rfind("6/9", 0) == 0 ? rest.find('/', 3) : rest.find('/');
    if (slash != std::string::npos) {
        bassText = rest.substr(slash + 1);
        rest = rest.substr(0, slash);
    }
    bool changed = false;
    std::string out;
    Spelled tr;
    int d = 0;
    if (twinOf(root, mode, tr, d)) { out = classText(tr); changed = true; } else out = classText(root);
    out += rest;
    if (!bassText.empty()) {
        Spelled bs;
        const std::size_t bp = parseClass(bassText, bs);
        if (bp != bassText.size()) return {};
        Spelled tb;
        if (twinOf(bs, mode, tb, d)) { out += "/" + classText(tb); changed = true; } else out += "/" + bassText;
    }
    if (!changed) return {};
    auto after = theory::parseChordSymbol(out);
    if (!after.ok() || after.value().root != before.value().root || after.value().bass != before.value().bass ||
        after.value().quality.symbol != before.value().quality.symbol)
        return {};
    return out;
}

Result<CaseResult<mgl::Document>> respellDocument(const mgl::Document& d, RespellMode mode) {
    CaseResult<mgl::Document> r;
    mgl::Document out = d;
    forEachSpelling(out, [&](std::string& s, bool chord) {
        const std::string t = chord ? respellChordSymbol(s, mode) : respellPitchName(s, mode);
        if (t.empty()) { ++r.unchanged; return; }
        s = t;
        ++r.changed;
    });
    r.outcome = r.changed ? CaseOutcome::Applied : CaseOutcome::Identity;
    r.value = std::move(out);
    return r;
}

namespace {

// MG-2644: tempo and metre statements stand at bars of the whole song. Each one goes with the section that contains it; at the
// first bar of a section the value it had there is written again where the section before it now leaves another one. Keys need
// no move: a section's harmony, with its key changes, starts again with the section.
bool onDownbeat(const mgl::TempoStmt& t) { return !t.at || t.at->beat == Rational{1, 1}; }
bool onDownbeat(const mgl::MeterStmt&) { return true; }
mgl::TempoStmt atDownbeat(mgl::TempoStmt t) {
    if (t.at) t.at->beat = Rational{1, 1};
    return t;
}
mgl::MeterStmt atDownbeat(mgl::MeterStmt m) { return m; }
Rational beatOf(const mgl::TempoStmt& t) { return t.at ? t.at->beat : Rational{1, 1}; }
Rational beatOf(const mgl::MeterStmt&) { return Rational{1, 1}; }

template <class Statement, class Bar, class Move, class Same>
std::vector<Statement> movedStatements(const std::vector<Statement>& all, const std::vector<mgl::SectionStmt>& sections, const std::vector<int>& perm,
                                       const Statement& initial, Bar barOf, Move moveTo, Same same) {
    std::vector<int> start(sections.size() + 1, 1);
    for (std::size_t i = 0; i < sections.size(); ++i) start[i + 1] = start[i] + std::max(0, sections[i].bars);
    std::vector<Statement> sorted = all;
    std::stable_sort(sorted.begin(), sorted.end(), [&](const Statement& a, const Statement& b) { return barOf(a) != barOf(b) ? barOf(a) < barOf(b) : beatOf(a) < beatOf(b); });
    // Nothing after the first section (which stays) or only after the end: nothing moves.
    if (std::none_of(sorted.begin(), sorted.end(), [&](const Statement& t) { return barOf(t) >= start[1] && barOf(t) < start.back(); })) return all;
    std::vector<Statement> out;
    Statement inForce = initial;
    const auto take = [&](const Statement& t, int bar) {
        if (same(inForce, t)) return;
        out.push_back(moveTo(t, bar));
        inForce = t;
    };
    for (const Statement& t : sorted)
        if (barOf(t) < start[1]) {  // before and in the first section: as written
            out.push_back(t);
            inForce = t;
        }
    int bar = start[1];
    for (std::size_t i = 1; i < perm.size(); ++i) {
        const auto from = static_cast<std::size_t>(perm[i]);
        const int offset = bar - start[from];
        const Statement* atStart = &initial;
        for (const Statement& t : sorted)
            if (barOf(t) < start[from] || (barOf(t) == start[from] && onDownbeat(t))) atStart = &t;
        if (start[from + 1] > start[from]) take(atDownbeat(*atStart), bar);
        for (const Statement& t : sorted)
            if (barOf(t) >= start[from] && barOf(t) < start[from + 1] && !(barOf(t) == start[from] && onDownbeat(t))) take(t, barOf(t) + offset);
        bar += start[from + 1] - start[from];
    }
    for (const Statement& t : sorted)
        if (barOf(t) >= start.back()) out.push_back(t);  // after the last section: at the end of the song, as written
    return out;
}

mgl::Document permutedSections(const mgl::Document& d, const std::vector<int>& perm) {
    mgl::Document out = d;
    for (std::size_t i = 0; i < perm.size(); ++i) out.sections[i] = d.sections[static_cast<std::size_t>(perm[i])];
    if (perm.empty() || isIdentity(perm)) return out;
    out.tempos = movedStatements(d.tempos, d.sections, perm, mgl::TempoStmt{},
        [](const mgl::TempoStmt& t) { return t.at ? t.at->bar : 1; },
        [](mgl::TempoStmt t, int bar) {
            if (!t.at) t.at = mgl::BeatPosition{};
            t.at->bar = bar;
            return t;
        },
        [](const mgl::TempoStmt& a, const mgl::TempoStmt& b) { return a.bpm == b.bpm; });
    out.meters = movedStatements(d.meters, d.sections, perm, mgl::MeterStmt{},
        [](const mgl::MeterStmt& m) { return m.bar.value_or(1); },
        [](mgl::MeterStmt m, int bar) { m.bar = bar; return m; },
        [](const mgl::MeterStmt& a, const mgl::MeterStmt& b) { return a.numerator == b.numerator && a.denominator == b.denominator; });
    return out;
}

}  // namespace

mgl::Document permuteDocumentSections(const mgl::Document& d, const std::vector<int>& perm) { return permutedSections(d, perm); }

Result<CaseResult<mgl::Document>> reorderSections(const mgl::Document& d, const std::vector<int>& perm) {
    if (!isPermutation(perm, d.sections.size()))
        return Result<CaseResult<mgl::Document>>::fail("mr.bad_parameter", "section_reorder.permutation: not a permutation of the " +
                                                                               std::to_string(d.sections.size()) + " section indices");
    if (!perm.empty() && perm[0] != 0)
        return Result<CaseResult<mgl::Document>>::fail("mr.bad_parameter", "section_reorder.first_fixed: the first section must stay first");
    CaseResult<mgl::Document> r;
    mgl::Document out = permutedSections(d, perm);
    for (std::size_t i = 0; i < perm.size(); ++i) r.changed += perm[i] != static_cast<int>(i);
    r.outcome = isIdentity(perm) ? CaseOutcome::Identity : CaseOutcome::Applied;
    r.value = std::move(out);
    return r;
}

// ---------------- declared-change check ----------------

std::vector<ScoreComponent> changedComponents(const Composition& a, const Composition& b) {
    std::vector<SC> out;
    const Alignment al = alignTracks(a, b);
    if (al.orderChanged) addOnce(out, SC::TrackOrder);
    if (al.setChanged) { addOnce(out, SC::TrackOrder); addOnce(out, SC::TrackMeta); }
    for (const auto& [i, j] : al.pairs) {
        const Track& x = a.tracks[i];
        const Track& y = b.tracks[j];
        if (x.id != y.id || x.name != y.name || x.role != y.role || x.program != y.program || x.engine != y.engine ||
            x.locked != y.locked || x.muted != y.muted || x.solo != y.solo || x.group != y.group)
            addOnce(out, SC::TrackMeta);
        if (x.channel != y.channel) addOnce(out, SC::TrackChannel);
        const SC pitchComp = x.channel == kDrum ? SC::DrumNotePitch : SC::PitchedNotePitch;
        if (x.notes.size() != y.notes.size()) {
            addOnce(out, pitchComp); addOnce(out, SC::NoteTiming); addOnce(out, SC::NoteAttributes);
        } else {
            for (std::size_t k = 0; k < x.notes.size(); ++k) {
                const Note& n = x.notes[k];
                const Note& m = y.notes[k];
                if (n.pitch != m.pitch) addOnce(out, pitchComp);
                if (n.start != m.start) addOnce(out, SC::NoteTiming);
                if (n.id != m.id || n.duration != m.duration || n.velocity != m.velocity || n.articulation != m.articulation ||
                    n.locked != m.locked || n.motifId != m.motifId)
                    addOnce(out, SC::NoteAttributes);
            }
        }
        if (x.controls != y.controls) addOnce(out, SC::Controls);
    }
    if (a.chords.size() != b.chords.size()) {
        addOnce(out, SC::ChordTiming); addOnce(out, SC::ChordPitch); addOnce(out, SC::ChordSymbol);
    } else {
        for (std::size_t k = 0; k < a.chords.size(); ++k) {
            const auto& x = a.chords[k];
            const auto& y = b.chords[k];
            if (x.start != y.start || x.duration != y.duration) addOnce(out, SC::ChordTiming);
            if (x.root != y.root || x.pitchClasses != y.pitchClasses || x.bass != y.bass) addOnce(out, SC::ChordPitch);
            if (x.symbol != y.symbol || x.roman != y.roman || x.locked != y.locked) addOnce(out, SC::ChordSymbol);
        }
    }
    if (!(a.key == b.key)) addOnce(out, SC::Key);
    if (a.keyChanges.size() != b.keyChanges.size()) {
        addOnce(out, SC::Key); addOnce(out, SC::KeyTiming);
    } else {
        for (std::size_t k = 0; k < a.keyChanges.size(); ++k) {
            if (a.keyChanges[k].bar != b.keyChanges[k].bar) addOnce(out, SC::KeyTiming);
            if (!(a.keyChanges[k].key == b.keyChanges[k].key)) addOnce(out, SC::Key);
        }
    }
    if (!sameTempos(a.timeMap, b.timeMap)) addOnce(out, SC::TempoMap);
    if (!sameMeters(a.timeMap, b.timeMap)) addOnce(out, SC::MeterMap);
    if (a.sections != b.sections) addOnce(out, SC::Sections);
    if (a.schemaVersion != b.schemaVersion || a.title != b.title || a.timeMap.ppq() != b.timeMap.ppq() || a.keyDeclared != b.keyDeclared ||
        a.tempoDeclared != b.tempoDeclared || a.motifs != b.motifs || a.seed != b.seed || a.metadata != b.metadata || a.nextId != b.nextId)
        addOnce(out, SC::SongMeta);
    std::sort(out.begin(), out.end());
    return out;
}

std::vector<Violation> checkDeclared(std::string_view relation, const RelationParams& p, const Composition& before,
                                     const Composition& after) {
    std::vector<Violation> v;
    const RelationInfo* info = findRelation(relation);
    if (!info) return {{"relation", "unknown relation '" + std::string(relation) + "'"}};
    if (info->form == Form::Mgl) return {{"relation", std::string(relation) + " acts on the MGL document; use checkDeclaredDocument"}};
    const ExpectationSet* set = &info->sets[0];
    if (info->sets.size() == 2) set = p.unit == ShiftUnit::Bars ? &info->sets[0] : &info->sets[1];
    for (SC c : changedComponents(before, after))
        if (std::find(set->footprint.begin(), set->footprint.end(), c) == set->footprint.end())
            v.push_back({componentName(c), "changed outside the footprint of " + std::string(relation) +
                                               (set->variant.empty() ? "" : " (" + set->variant + ")")});

    auto fail = [&](SC c, const std::string& m) { v.push_back({componentName(c), m}); };
    if (relation == "transpose") {
        const int k = p.semitones;
        if (before.tracks.size() != after.tracks.size()) return v;
        for (std::size_t i = 0; i < before.tracks.size(); ++i) {
            const auto& x = before.tracks[i];
            const auto& y = after.tracks[i];
            if (x.notes.size() != y.notes.size()) continue;
            for (std::size_t n = 0; n < x.notes.size(); ++n) {
                const int want = x.channel == kDrum ? x.notes[n].pitch : x.notes[n].pitch + k;
                if (y.notes[n].pitch != want) {
                    fail(x.channel == kDrum ? SC::DrumNotePitch : SC::PitchedNotePitch,
                         "track '" + x.name + "' note " + std::to_string(n) + " pitch " + std::to_string(y.notes[n].pitch) + ", declared " + std::to_string(want));
                    break;
                }
            }
        }
        if (before.chords.size() == after.chords.size())
            for (std::size_t n = 0; n < before.chords.size(); ++n) {
                const auto& x = before.chords[n];
                const auto& y = after.chords[n];
                std::vector<int> pcs = x.pitchClasses;
                for (auto& q : pcs) q = mod12(q + k);
                if (y.root != mod12(x.root + k) || y.pitchClasses != pcs || y.bass != (x.bass < 0 ? -1 : mod12(x.bass + k))) {
                    fail(SC::ChordPitch, "chord " + std::to_string(n) + " not moved by " + std::to_string(k));
                    break;
                }
                if (y.roman != x.roman || y.locked != x.locked) { fail(SC::ChordSymbol, "chord " + std::to_string(n) + " roman or lock changed"); break; }
            }
        if (after.key.tonic != mod12(before.key.tonic + k) || after.key.scale != before.key.scale) fail(SC::Key, "song key not moved by " + std::to_string(k));
        if (before.keyChanges.size() == after.keyChanges.size())
            for (std::size_t n = 0; n < before.keyChanges.size(); ++n)
                if (after.keyChanges[n].key.tonic != mod12(before.keyChanges[n].key.tonic + k) || after.keyChanges[n].key.scale != before.keyChanges[n].key.scale)
                    fail(SC::Key, "key change " + std::to_string(n) + " not moved by " + std::to_string(k));
    } else if (relation == "tempo_scale") {
        const Rational f = reduce(p.factor);
        const auto& x = before.timeMap.tempos();
        const auto& y = after.timeMap.tempos();
        if (x.size() != y.size()) fail(SC::TempoMap, "tempo change count differs");
        else
            for (std::size_t n = 0; n < x.size(); ++n)
                if (y[n].tick != x[n].tick || static_cast<std::int64_t>(y[n].microsPerQuarter) != roundRatio(x[n].microsPerQuarter, f.den, f.num)) {
                    fail(SC::TempoMap, "tempo " + std::to_string(n) + " is not round(m / s)");
                    break;
                }
    } else if (relation == "time_shift") {
        Tick delta = p.unit == ShiftUnit::Bars ? static_cast<Tick>(p.amount) * before.timeMap.ticksPerBar(0) : p.amount;
        if (before.tracks.size() == after.tracks.size())
            for (std::size_t i = 0; i < before.tracks.size(); ++i) {
                const auto& x = before.tracks[i];
                const auto& y = after.tracks[i];
                if (x.notes.size() == y.notes.size())
                    for (std::size_t n = 0; n < x.notes.size(); ++n)
                        if (y.notes[n].start != x.notes[n].start + delta) { fail(SC::NoteTiming, "track '" + x.name + "' note not shifted by " + std::to_string(delta)); break; }
                if (x.controls.size() != y.controls.size()) fail(SC::Controls, "control count differs");
                else
                    for (std::size_t n = 0; n < x.controls.size(); ++n) {
                        ControlEvent e = x.controls[n];
                        e.tick += delta;
                        if (!(y.controls[n] == e)) { fail(SC::Controls, "track '" + x.name + "' control not shifted by " + std::to_string(delta)); break; }
                    }
            }
        if (before.chords.size() == after.chords.size())
            for (std::size_t n = 0; n < before.chords.size(); ++n)
                if (after.chords[n].start != before.chords[n].start + delta) { fail(SC::ChordTiming, "chord not shifted"); break; }
        if (p.unit == ShiftUnit::Bars) {
            const int b = p.amount;
            if (before.sections.size() == after.sections.size())
                for (std::size_t n = 0; n < before.sections.size(); ++n) {
                    Section s = before.sections[n];
                    s.startBar += b;
                    if (!(after.sections[n] == s)) { fail(SC::Sections, "section '" + s.label + "' not moved by " + std::to_string(b) + " bars"); break; }
                }
            if (before.keyChanges.size() == after.keyChanges.size())
                for (std::size_t n = 0; n < before.keyChanges.size(); ++n)
                    if (after.keyChanges[n].bar != before.keyChanges[n].bar + b) { fail(SC::KeyTiming, "key change not moved"); break; }
            // Tempo and meter maps: the tick-0 / bar-0 entry stays, every later one moves.
            std::vector<std::pair<Tick, std::uint32_t>> wantT;
            for (const auto& t : before.timeMap.tempos()) wantT.emplace_back(t.tick == 0 ? 0 : t.tick + delta, t.microsPerQuarter);
            std::vector<std::pair<Tick, std::uint32_t>> gotT;
            for (const auto& t : after.timeMap.tempos()) gotT.emplace_back(t.tick, t.microsPerQuarter);
            if (wantT != gotT) fail(SC::TempoMap, "tempo map not shifted as declared");
            std::vector<std::array<int, 3>> wantM, gotM;
            for (const auto& m : before.timeMap.meters()) wantM.push_back({m.bar == 0 ? 0 : m.bar + b, m.numerator, m.denominator});
            for (const auto& m : after.timeMap.meters()) gotM.push_back({m.bar, m.numerator, m.denominator});
            if (wantM != gotM) fail(SC::MeterMap, "meter map not shifted as declared");
        }
    } else if (relation == "track_reorder") {
        if (!isPermutation(p.permutation, before.tracks.size()) || after.tracks.size() != before.tracks.size()) fail(SC::TrackOrder, "permutation does not fit the tracks");
        else
            for (std::size_t i = 0; i < p.permutation.size(); ++i)
                if (!(after.tracks[i] == before.tracks[static_cast<std::size_t>(p.permutation[i])])) {
                    fail(SC::TrackOrder, "track " + std::to_string(i) + " is not input track " + std::to_string(p.permutation[i]));
                    break;
                }
    } else if (relation == "channel_remap") {
        if (!isPermutation(p.permutation, 16) || p.permutation[kDrum] != kDrum) fail(SC::TrackChannel, "permutation must fix channel 10");
        else if (before.tracks.size() == after.tracks.size())
            for (std::size_t i = 0; i < before.tracks.size(); ++i) {
                const int c = before.tracks[i].channel;
                const int want = (c < 0 || c > 15 || c == kDrum) ? c : p.permutation[static_cast<std::size_t>(c)];
                if (after.tracks[i].channel != want) fail(SC::TrackChannel, "track '" + before.tracks[i].name + "' channel " +
                                                                               std::to_string(after.tracks[i].channel) + ", declared " + std::to_string(want));
            }
    }
    return v;
}

std::vector<Violation> checkDeclaredDocument(std::string_view relation, const RelationParams& p, const mgl::Document& before,
                                             const mgl::Document& after) {
    std::vector<Violation> v;
    if (relation == "enharmonic_respell") {
        const auto a = spellings(before);
        const auto b = spellings(after);
        if (a.size() != b.size()) return {{"pitch_names", "number of spelling sites differs"}};
        for (std::size_t i = 0; i < a.size(); ++i) {
            const std::string twin = a[i].second ? respellChordSymbol(a[i].first, p.mode) : respellPitchName(a[i].first, p.mode);
            const std::string want = twin.empty() ? a[i].first : twin;
            if (b[i].first != want) {
                v.push_back({a[i].second ? "chord_symbols" : "pitch_names",
                             "'" + a[i].first + "' became '" + b[i].first + "', declared '" + want + "'"});
                break;
            }
        }
        // Everything else identical: blank every spelling site in both and compare.
        mgl::Document x = before, y = after;
        forEachSpelling(x, [](std::string& s, bool) { s = "C4"; });
        forEachSpelling(y, [](std::string& s, bool) { s = "C4"; });
        if (!mgl::sameAst(x, y)) v.push_back({"document", "a statement other than a note name or chord symbol changed"});
        return v;
    }
    if (relation == "section_reorder") {
        if (!isPermutation(p.permutation, before.sections.size()) || (!p.permutation.empty() && p.permutation[0] != 0))
            return {{"sections", "permutation must keep the first section first"}};
        const mgl::Document want = permutedSections(before, p.permutation);
        if (after.sections.size() != want.sections.size()) return {{"sections", "section count differs"}};
        // Sections permuted as declared, and every other statement identical.
        if (!mgl::sameAst(want, after)) {
            mgl::Document x = want, y = after;
            x.sections.clear();
            y.sections.clear();
            if (!mgl::sameAst(x, y)) v.push_back({"document", "a statement other than the section order changed"});
            else v.push_back({"sections", "sections are not the input permuted by p"});
        }
        return v;
    }
    return {{"relation", std::string(relation) + " has no MGL-level form"}};
}

}  // namespace mg::analysis::mr
