// MG-717 (R6-145): graded construct planting classes of the one MG-675 planting library. See
// include/midigenesis/analysis/transform_suite.h and
// specs/717-mg-717-graded-construct-planting-classes-in-the-one-pla/contracts/construct-planting.md.
// Each construct has one planted unit and an eligibility rule computed on the input; a level plants
// round_half_up(level / 5 x eligible) units (motif recurrence: min(level, eligible)), chosen in a seeded order. Every
// eligible unit's edit changes the song, so the label (a count of planted units) equals the count measured directly on
// the output. Labels come from construction only: this file includes no metric, evaluation or detector header.
// Integer arithmetic and the portable RandomStream only (byte-stable across builds).
#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstdint>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/analysis/transform_suite.h"
#include "midigenesis/core/random.h"

namespace mg::analysis {

namespace {

constexpr std::array<const char*, 12> kRootNames = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

bool isPitched(const Track& t) {
    return t.channel != kPercussionChannel && t.role != TrackRole::Drums && t.role != TrackRole::Percussion;
}

int pcOf(int p) { return ((p % 12) + 12) % 12; }

// round_half_up(level * eligible / 5) in integers.
int levelCount(int level, int eligible) { return (2 * level * eligible + 5) / 10; }

double meanPitch(const Track& t) {
    std::int64_t s = 0;
    for (const auto& n : t.notes) s += n.pitch;
    return t.notes.empty() ? 0.0 : static_cast<double>(s) / static_cast<double>(t.notes.size());
}

// MG-675's top voice: the first lead track with notes, else the pitched track with the highest mean pitch.
int topVoiceOf(const Composition& c) {
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (isPitched(c.tracks[i]) && !c.tracks[i].notes.empty() && c.tracks[i].role == TrackRole::Lead) return static_cast<int>(i);
    int best = -1;
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (isPitched(c.tracks[i]) && !c.tracks[i].notes.empty() &&
            (best < 0 || meanPitch(c.tracks[i]) > meanPitch(c.tracks[static_cast<std::size_t>(best)])))
            best = static_cast<int>(i);
    return best;
}

int songBars(const Composition& c) {
    int bars = 0;
    for (const auto& t : c.tracks)
        if (isPitched(t))
            for (const auto& n : t.notes) bars = std::max(bars, c.timeMap.tickToBar(n.start).bar + 1);
    return bars;
}

using Cell = std::tuple<int, Tick, Tick, int, int>;  // track, offset in bar, duration, pitch, velocity

// Notes of pitched tracks (or only `onlyTrack`) starting in bar `bar`, relative to the bar start, sorted.
std::vector<Cell> barContent(const Composition& c, int bar, int onlyTrack = -1) {
    const Tick a = c.timeMap.barToTick(bar), b = c.timeMap.barToTick(bar + 1);
    std::vector<Cell> out;
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        const auto& t = c.tracks[ti];
        if (!isPitched(t) || (onlyTrack >= 0 && static_cast<int>(ti) != onlyTrack)) continue;
        for (const auto& n : t.notes)
            if (n.start >= a && n.start < b) out.emplace_back(static_cast<int>(ti), n.start - a, n.duration, n.pitch, n.velocity);
    }
    std::sort(out.begin(), out.end());
    return out;
}

// Replaces the notes starting in bar `target` of `out` by the input's notes of bar `source` (pitched tracks, or only
// `onlyTrack`), shifted to the target bar, with fresh ids.
void copyBar(Composition& out, const Composition& in, int target, int source, int onlyTrack = -1) {
    const Tick ta = in.timeMap.barToTick(target), tb = in.timeMap.barToTick(target + 1);
    const Tick sa = in.timeMap.barToTick(source), sb = in.timeMap.barToTick(source + 1);
    for (std::size_t ti = 0; ti < out.tracks.size(); ++ti) {
        auto& t = out.tracks[ti];
        if (!isPitched(t) || (onlyTrack >= 0 && static_cast<int>(ti) != onlyTrack)) continue;
        std::vector<Note> kept;
        for (const auto& n : t.notes)
            if (n.start < ta || n.start >= tb) kept.push_back(n);
        for (const auto& n : in.tracks[ti].notes)
            if (n.start >= sa && n.start < sb) {
                Note m = n;
                m.start = n.start - sa + ta;
                m.id = out.allocateId();
                m.locked = false;
                kept.push_back(m);
            }
        t.notes = std::move(kept);
        t.sortEvents();
    }
}

std::vector<int> seededOrder(std::vector<int> units, const ConstructRequest& r) {
    RandomStream rng = RandomStream(r.seed).substream("construct:" + r.construct);
    rng.shuffle(units);
    return units;
}

// The first `count` units of the seeded order, ascending.
std::vector<int> choose(const std::vector<int>& eligible, int count, const ConstructRequest& r) {
    auto order = seededOrder(eligible, r);
    order.resize(static_cast<std::size_t>(std::min<int>(count, static_cast<int>(order.size()))));
    std::sort(order.begin(), order.end());
    return order;
}

struct Planting {
    std::string unit;
    int eligible = 0;
    std::vector<int> units;  // bar, block, chord index or note id (input)
    Json extra = Json::object();
};

// Note references: index into a flat list of (track, note) of the input; the label stores note ids.
struct NoteRef {
    std::size_t track, note;
};

Planting repetition(const Composition& in, Composition& out, const ConstructRequest& r) {
    Planting p;
    p.unit = "bar";
    const int bars = songBars(in);
    std::vector<int> el;
    for (int b = 1; b < bars; ++b)
        if (in.timeMap.ticksPerBar(b) == in.timeMap.ticksPerBar(b - 1) && barContent(in, b) != barContent(in, b - 1)) el.push_back(b);
    p.eligible = static_cast<int>(el.size());
    p.units = choose(el, levelCount(r.level, p.eligible), r);
    for (int b : p.units) copyBar(out, in, b, b - 1);
    return p;
}

std::vector<Cell> blockContent(const Composition& c, int block) {
    std::vector<Cell> out;
    for (int i = 0; i < 4; ++i) {
        auto bc = barContent(c, 4 * block + i);
        for (auto& x : bc) std::get<1>(x) += static_cast<Tick>(i) * 1000000;  // keep bar order distinct
        out.insert(out.end(), bc.begin(), bc.end());
    }
    return out;
}

Planting loopForm(const Composition& in, Composition& out, const ConstructRequest& r) {
    Planting p;
    p.unit = "block";
    const int blocks = songBars(in) / 4;
    std::vector<int> el;
    const auto first = blocks > 0 ? blockContent(in, 0) : std::vector<Cell>{};
    for (int k = 1; k < blocks; ++k) {
        bool same = true;
        for (int i = 0; i < 4; ++i) same = same && in.timeMap.ticksPerBar(4 * k + i) == in.timeMap.ticksPerBar(i);
        if (same && blockContent(in, k) != first) el.push_back(k);
    }
    p.eligible = static_cast<int>(el.size());
    p.units = choose(el, levelCount(r.level, p.eligible), r);
    for (int k : p.units)
        for (int i = 0; i < 4; ++i) copyBar(out, in, 4 * k + i, i);
    return p;
}

Planting motifRecurrence(const Composition& in, Composition& out, const ConstructRequest& r) {
    Planting p;
    p.unit = "bar";
    const int top = topVoiceOf(in);
    int existing = 0;
    std::vector<int> el;
    if (top >= 0) {
        const auto motif = barContent(in, 0, top);
        if (motif.size() >= 2) {
            const int bars = songBars(in);
            for (int b = 1; b < bars; ++b) {
                if (in.timeMap.ticksPerBar(b) != in.timeMap.ticksPerBar(0)) continue;
                if (barContent(in, b, top) == motif) ++existing;
                else el.push_back(b);
            }
        }
    }
    p.eligible = static_cast<int>(el.size());
    p.units = choose(el, std::min(r.level, p.eligible), r);
    for (int b : p.units) copyBar(out, in, b, 0, top);
    p.extra["existing"] = existing;
    p.extra["top_track"] = top;
    return p;
}

// MG-287 degradation predicate (not a drums or percussion role, not channel 10, at least two notes).
bool shuffleTrack(const Track& t) { return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != kPercussionChannel && t.notes.size() >= 2; }

Planting pitchOrder(const Composition& in, Composition& out, const ConstructRequest& r) {
    Planting p;
    p.unit = "note";
    std::vector<NoteRef> refs;
    for (std::size_t ti = 0; ti < in.tracks.size(); ++ti)
        if (shuffleTrack(in.tracks[ti]))
            for (std::size_t ni = 0; ni < in.tracks[ti].notes.size(); ++ni) refs.push_back({ti, ni});
    p.eligible = static_cast<int>(refs.size());
    std::vector<int> idx(refs.size());
    for (std::size_t i = 0; i < idx.size(); ++i) idx[i] = static_cast<int>(i);
    const auto chosen = choose(idx, levelCount(r.level, p.eligible), r);
    std::set<int> sel(chosen.begin(), chosen.end());
    // Fisher-Yates over the selected positions of each track with the main stream, in track order. At level 5 every
    // position is selected and this is exactly MG-287's validity::degrade.
    RandomStream rng(r.seed);
    std::size_t k = 0;
    for (std::size_t ti = 0; ti < out.tracks.size(); ++ti) {
        if (!shuffleTrack(in.tracks[ti])) continue;
        std::vector<std::size_t> pos;
        for (std::size_t ni = 0; ni < in.tracks[ti].notes.size(); ++ni, ++k)
            if (sel.count(static_cast<int>(k))) pos.push_back(ni);
        std::vector<int> pitches;
        for (auto ni : pos) pitches.push_back(out.tracks[ti].notes[ni].pitch);
        for (int i = static_cast<int>(pitches.size()) - 1; i > 0; --i)
            std::swap(pitches[static_cast<std::size_t>(i)], pitches[static_cast<std::size_t>(rng.range(0, i))]);
        for (std::size_t j = 0; j < pos.size(); ++j) out.tracks[ti].notes[pos[j]].pitch = pitches[j];
    }
    int changed = 0;
    for (int i : chosen) {
        const auto& ref = refs[static_cast<std::size_t>(i)];
        p.units.push_back(static_cast<int>(in.tracks[ref.track].notes[ref.note].id));
        if (in.tracks[ref.track].notes[ref.note].pitch != out.tracks[ref.track].notes[ref.note].pitch) ++changed;
    }
    std::sort(p.units.begin(), p.units.end());
    p.extra["selected"] = static_cast<int>(chosen.size());
    p.extra["changed"] = changed;
    return p;
}

std::vector<NoteRef> pitchedNotes(const Composition& c, int onlyTrack = -1) {
    std::vector<NoteRef> refs;
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti)
        if (isPitched(c.tracks[ti]) && (onlyTrack < 0 || static_cast<int>(ti) == onlyTrack))
            for (std::size_t ni = 0; ni < c.tracks[ti].notes.size(); ++ni) refs.push_back({ti, ni});
    return refs;
}

template <class Edit>
Planting noteConstruct(const Composition& in, Composition& out, const ConstructRequest& r, const std::vector<NoteRef>& el, Edit edit) {
    Planting p;
    p.unit = "note";
    p.eligible = static_cast<int>(el.size());
    std::vector<int> idx(el.size());
    for (std::size_t i = 0; i < idx.size(); ++i) idx[i] = static_cast<int>(i);
    const auto chosen = choose(idx, levelCount(r.level, p.eligible), r);
    RandomStream rng = RandomStream(r.seed).substream("edit:" + r.construct);
    for (int i : chosen) {
        const auto& ref = el[static_cast<std::size_t>(i)];
        p.units.push_back(static_cast<int>(in.tracks[ref.track].notes[ref.note].id));
        edit(out.tracks[ref.track].notes[ref.note], rng);
    }
    std::sort(p.units.begin(), p.units.end());
    return p;
}

Planting onsetRegularity(const Composition& in, Composition& out, const ConstructRequest& r) {
    const Tick j = std::max<Tick>(1, static_cast<Tick>(in.timeMap.ppq() / 16));
    auto p = noteConstruct(in, out, r, pitchedNotes(in), [j](Note& n, RandomStream& rng) {
        const bool down = rng.chance(0.5);
        n.start = (down && n.start >= j) ? n.start - j : n.start + j;
    });
    for (auto& t : out.tracks) t.sortEvents();
    p.extra["shift_ticks"] = static_cast<std::int64_t>(j);
    return p;
}

Planting chordFit(const Composition& in, Composition& out, const ConstructRequest& r) {
    Planting p;
    p.unit = "chord";
    std::vector<int> el;
    for (std::size_t i = 0; i < in.chords.size(); ++i)
        if (!in.chords[i].pitchClasses.empty()) el.push_back(static_cast<int>(i));
    p.eligible = static_cast<int>(el.size());
    p.units = choose(el, levelCount(r.level, p.eligible), r);
    for (int i : p.units) {
        auto& ch = out.chords[static_cast<std::size_t>(i)];
        ch.root = pcOf(ch.root + 6);
        for (auto& pc : ch.pitchClasses) pc = pcOf(pc + 6);
        if (ch.bass >= 0) ch.bass = pcOf(ch.bass + 6);
        // Rename the root of the symbol (letter plus an optional accidental); keep the quality suffix.
        std::size_t len = ch.symbol.empty() ? 0 : 1;
        if (ch.symbol.size() > 1 && (ch.symbol[1] == '#' || ch.symbol[1] == 'b')) len = 2;
        const std::string suffix = ch.symbol.substr(len);
        ch.symbol = std::string(kRootNames[static_cast<std::size_t>(ch.root)]) + suffix;
        ch.roman.clear();
    }
    return p;
}

// The pitch with the pitch class of `p` nearest `center` within 0..127 (ties: lower).
int nearestOctave(int p, int center) {
    int best = -1;
    for (int q = pcOf(p); q <= 127; q += 12)
        if (best < 0 || std::abs(q - center) < std::abs(best - center)) best = q;
    return best;
}

Planting registerSeparation(const Composition& in, Composition& out, const ConstructRequest& r) {
    const int top = topVoiceOf(in);
    int bass = -1;
    for (std::size_t i = 0; i < in.tracks.size(); ++i)
        if (static_cast<int>(i) != top && isPitched(in.tracks[i]) && !in.tracks[i].notes.empty() &&
            (bass < 0 || meanPitch(in.tracks[i]) < meanPitch(in.tracks[static_cast<std::size_t>(bass)])))
            bass = static_cast<int>(i);
    std::vector<NoteRef> el;
    int center = 0;
    if (top >= 0 && bass >= 0) {
        center = static_cast<int>(meanPitch(in.tracks[static_cast<std::size_t>(top)]) + 0.5);
        for (const auto& ref : pitchedNotes(in, bass))
            if (nearestOctave(in.tracks[ref.track].notes[ref.note].pitch, center) != in.tracks[ref.track].notes[ref.note].pitch) el.push_back(ref);
    }
    auto p = noteConstruct(in, out, r, el, [center](Note& n, RandomStream&) { n.pitch = nearestOctave(n.pitch, center); });
    p.extra["bass_track"] = bass;
    p.extra["top_track"] = top;
    p.extra["center_pitch"] = center;
    return p;
}

Planting dynamics(const Composition& in, Composition& out, const ConstructRequest& r) {
    std::int64_t sum = 0, count = 0;
    for (const auto& ref : pitchedNotes(in)) {
        sum += in.tracks[ref.track].notes[ref.note].velocity;
        ++count;
    }
    const int v = count ? static_cast<int>((2 * sum + count) / (2 * count)) : 0;
    std::vector<NoteRef> el;
    for (const auto& ref : pitchedNotes(in))
        if (in.tracks[ref.track].notes[ref.note].velocity != v) el.push_back(ref);
    auto p = noteConstruct(in, out, r, el, [v](Note& n, RandomStream&) { n.velocity = v; });
    p.extra["velocity"] = v;
    return p;
}

Planting density(const Composition& in, Composition& out, const ConstructRequest& r) {
    const int top = topVoiceOf(in);
    std::vector<NoteRef> el;
    if (top >= 0)
        for (const auto& ref : pitchedNotes(in, top))
            if (in.tracks[ref.track].notes[ref.note].duration >= 2) el.push_back(ref);
    std::vector<Note> added;
    auto p = noteConstruct(in, out, r, el, [&](Note& n, RandomStream&) {
        const Tick first = n.duration / 2;
        Note second = n;
        second.start = n.start + first;
        second.duration = n.duration - first;
        n.duration = first;
        added.push_back(second);
    });
    if (top >= 0) {
        auto& t = out.tracks[static_cast<std::size_t>(top)];
        for (auto& n : added) {
            n.id = out.allocateId();
            t.notes.push_back(n);
        }
        t.sortEvents();
    }
    p.extra["top_track"] = top;
    return p;
}

}  // namespace

const std::vector<std::string>& constructNames() {
    static const std::vector<std::string> names = {"repetition",       "loop_form",           "motif_recurrence",
                                                   "pitch_order",      "onset_regularity",    "chord_fit",
                                                   "register_separation", "dynamics",         "density"};
    return names;
}

Result<PlantResult> plantConstruct(const Composition& input, const ConstructRequest& request) {
    const auto& names = constructNames();
    if (std::find(names.begin(), names.end(), request.construct) == names.end())
        return Result<PlantResult>::fail("construct.unknown", "unknown construct '" + request.construct + "'");
    if (request.level < 0 || request.level >= kConstructLevels)
        return Result<PlantResult>::fail("construct.bad_level", "level must be 0.." + std::to_string(kConstructLevels - 1));
    PlantResult res;
    res.output = input;
    // Level 0 still computes the eligible count (on a scratch copy) but returns the input unchanged.
    ConstructRequest req = request;
    Composition scratch = input;
    Composition& out = request.level == 0 ? scratch : res.output;
    Planting p;
    const std::string& c = request.construct;
    if (c == "repetition") p = repetition(input, out, req);
    else if (c == "loop_form") p = loopForm(input, out, req);
    else if (c == "motif_recurrence") p = motifRecurrence(input, out, req);
    else if (c == "pitch_order") p = pitchOrder(input, out, req);
    else if (c == "onset_regularity") p = onsetRegularity(input, out, req);
    else if (c == "chord_fit") p = chordFit(input, out, req);
    else if (c == "register_separation") p = registerSeparation(input, out, req);
    else if (c == "dynamics") p = dynamics(input, out, req);
    else p = density(input, out, req);
    if (request.level == 0) p.units.clear();

    Json L = Json::object();
    L["schema"] = kPlantedLabelsSchema;
    L["class"] = "construct";
    L["generator_version"] = kConstructSuiteVersion;
    L["song_id"] = request.songId;
    L["construct"] = request.construct;
    L["level"] = request.level;
    L["seed"] = std::to_string(request.seed);
    L["unit"] = p.unit;
    L["eligible"] = p.eligible;
    L["planted"] = static_cast<int>(p.units.size());
    Json units = Json::array();
    for (int u : p.units) units.push(u);
    L["units"] = units;
    for (const auto& [k, v] : p.extra.asObject()) L[k] = v;
    if (request.construct == "pitch_order" && request.level == 0) {
        L["selected"] = 0;
        L["changed"] = 0;
    }
    L["input_sha256"] = compositionSha256(input);
    L["output_sha256"] = compositionSha256(res.output);
    res.label = std::move(L);
    return res;
}

}  // namespace mg::analysis
