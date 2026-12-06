// MG-681 (R6-036): seeded-fault suite. See include/midigenesis/analysis/fault_suite.h, the class definitions frozen in
// tests/r6/faults/README.md and specs/681-mg-681-seeded-fault-song-set-and-answer-key/contracts/fault-labels.md.
// An addition to the R6-018 planting library: same conventions (canonical hashes, 1-based bars, labels from
// construction), integer arithmetic and the portable RandomStream only, so fault sets are byte-stable across builds.
#include "midigenesis/analysis/fault_suite.h"

#include <algorithm>
#include <map>
#include <tuple>

#include "midigenesis/analysis/transform_suite.h"
#include "midigenesis/core/random.h"

namespace mg::analysis {

namespace {

constexpr int kCollisionWindowBars = 2;
constexpr int kRecurrenceCopies = 3;
constexpr int kMinMelodyOnsets = 4;
constexpr std::int64_t kDriftPercent = 12;

int pc(int p) { return ((p % 12) + 12) % 12; }

bool pitched(const Track& t) {
    return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != kPercussionChannel && !t.notes.empty();
}

double meanPitch(const Track& t) {
    std::int64_t sum = 0;
    for (const auto& n : t.notes) sum += n.pitch;
    return t.notes.empty() ? 0.0 : static_cast<double>(sum) / static_cast<double>(t.notes.size());
}

// Top voice as in R6-018: the first pitched Lead track, else the pitched track with the highest mean pitch.
int topVoice(const Composition& c) {
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (pitched(c.tracks[i]) && c.tracks[i].role == TrackRole::Lead) return static_cast<int>(i);
    int best = -1;
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (pitched(c.tracks[i]) && (best < 0 || meanPitch(c.tracks[i]) > meanPitch(c.tracks[static_cast<std::size_t>(best)]))) best = static_cast<int>(i);
    return best;
}

// Bass track: the first pitched Bass-role track, else (two or more pitched tracks) the one with the lowest mean pitch.
int bassTrack(const Composition& c) {
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (pitched(c.tracks[i]) && c.tracks[i].role == TrackRole::Bass) return static_cast<int>(i);
    int best = -1, count = 0;
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        if (!pitched(c.tracks[i])) continue;
        ++count;
        if (best < 0 || meanPitch(c.tracks[i]) < meanPitch(c.tracks[static_cast<std::size_t>(best)])) best = static_cast<int>(i);
    }
    return count >= 2 ? best : -1;
}

int songBars(const Composition& c) {
    int bars = 0;
    for (const auto& s : c.sections) bars = std::max(bars, s.startBar + s.bars);
    Tick end = 0;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) end = std::max(end, n.end());
    if (end > 0) bars = std::max(bars, c.timeMap.tickToBar(end - 1).bar + 1);
    return bars;
}

const ChordEvent* chordAt(const Composition& c, Tick t) {
    for (const auto& ch : c.chords)
        if (ch.start <= t && t < ch.start + ch.duration) return &ch;
    return nullptr;
}

bool inChord(const ChordEvent* ch, int pitch) {
    return ch && std::find(ch->pitchClasses.begin(), ch->pitchClasses.end(), pc(pitch)) != ch->pitchClasses.end();
}

std::string sectionAt(const Composition& c, int bar0) {
    for (const auto& s : c.sections)
        if (bar0 >= s.startBar && bar0 < s.startBar + s.bars) return s.label;
    return {};
}

Json trackNoteJson(const Track& t, const Note& n) {
    Json j = Json::object();
    j["track"] = t.name;
    j["track_id"] = static_cast<std::int64_t>(t.id);
    j["start"] = static_cast<std::int64_t>(n.start);
    j["duration"] = static_cast<std::int64_t>(n.duration);
    j["pitch"] = n.pitch;
    j["velocity"] = n.velocity;
    return j;
}

Json movedJson(const Track& t, const Note& n, int to) {
    Json j = Json::object();
    j["track"] = t.name;
    j["track_id"] = static_cast<std::int64_t>(t.id);
    j["start"] = static_cast<std::int64_t>(n.start);
    j["duration"] = static_cast<std::int64_t>(n.duration);
    j["velocity"] = n.velocity;
    j["pitch_from"] = n.pitch;
    j["pitch_to"] = to;
    return j;
}

Json tempoJson(Tick tick, std::uint32_t from, std::uint32_t to) {
    Json j = Json::object();
    j["tick"] = static_cast<std::int64_t>(tick);
    j["micros_from"] = static_cast<std::int64_t>(from);
    j["micros_to"] = static_cast<std::int64_t>(to);
    return j;
}

std::uint32_t driftMicros(std::int64_t base, std::int64_t bars, std::int64_t direction, std::int64_t k) {
    return static_cast<std::uint32_t>(base * 100 * bars / (100 * bars + direction * kDriftPercent * (k + 1)));
}

// Label skeleton: window, empty changes.
struct Builder {
    Json L = Json::object();
    Json removed = Json::array(), moved = Json::array(), added = Json::array(), tempo = Json::array(), sections = Json::array();
    Builder(const FaultRequest& r) {
        L["schema"] = kFaultLabelsSchema;
        L["generator_version"] = kFaultSuiteVersion;
        L["song"] = r.songId;
        L["class"] = r.faultClass;
        L["seed"] = static_cast<std::int64_t>(r.seed);
    }
    void window(const Composition& c, const Track* t, int bar0, int lastBar0) {
        const Tick a = c.timeMap.barToTick(bar0), b = c.timeMap.barToTick(lastBar0 + 1);
        L["track"] = t ? Json(t->name) : Json();
        L["track_id"] = t ? static_cast<std::int64_t>(t->id) : static_cast<std::int64_t>(-1);
        L["section"] = sectionAt(c, bar0);
        L["bar"] = bar0 + 1;
        L["bar_last"] = lastBar0 + 1;
        L["start_tick"] = static_cast<std::int64_t>(a);
        L["end_tick"] = static_cast<std::int64_t>(b);
    }
    FaultResult finish(const Composition& in, Composition out, Json params) {
        for (auto& t : out.tracks) t.sortEvents();
        L["params"] = std::move(params);
        Json ch = Json::object();
        ch["removed_notes"] = removed;
        ch["moved_notes"] = moved;
        ch["added_notes"] = added;
        ch["tempo_set"] = tempo;
        ch["section_changes"] = sections;
        L["changes"] = ch;
        L["input_sha256"] = compositionSha256(in);
        L["output_sha256"] = compositionSha256(out);
        return FaultResult{std::move(out), std::move(L)};
    }
};

Error refuse(const std::string& code, const std::string& msg) { return Error{code, msg}; }

Result<FaultResult> wrongChordTone(const Composition& in, const FaultRequest& r, RandomStream& rng) {
    struct Cand { std::size_t track; int bar; std::vector<std::pair<std::size_t, int>> notes; };  // (note, direction)
    std::vector<Cand> cands;
    const int bars = songBars(in);
    const int bass = bassTrack(in);
    for (std::size_t i = 0; i < in.tracks.size(); ++i) {
        const Track& t = in.tracks[i];
        if (!pitched(t) || t.locked || t.role == TrackRole::Bass || static_cast<int>(i) == bass) continue;
        for (int b = 0; b < bars; ++b) {
            const Tick a = in.timeMap.barToTick(b), e = in.timeMap.barToTick(b + 1);
            Cand c{i, b, {}};
            for (std::size_t k = 0; k < t.notes.size(); ++k) {
                const Note& n = t.notes[k];
                if (n.start < a || n.start >= e || n.locked) continue;
                const ChordEvent* ch = chordAt(in, n.start);
                if (!inChord(ch, n.pitch)) continue;
                for (int d : {1, -1})
                    if (n.pitch + d >= 0 && n.pitch + d <= 127 && !inChord(ch, n.pitch + d)) { c.notes.emplace_back(k, d); break; }
            }
            if (!c.notes.empty()) cands.push_back(std::move(c));
        }
    }
    if (cands.empty()) return refuse("fault.no_chord_tone", "no unlocked chord-tone note on a non-bass pitched track");
    const Cand& c = cands[static_cast<std::size_t>(rng.below(cands.size()))];
    const int dir = rng.below(2) == 0 ? 1 : -1;
    Composition out = in;
    Builder B(r);
    const Track& t = in.tracks[c.track];
    for (const auto& [k, firstOk] : c.notes) {
        const Note& n = t.notes[k];
        const ChordEvent* ch = chordAt(in, n.start);
        int to = n.pitch + dir;
        if (to < 0 || to > 127 || inChord(ch, to)) to = n.pitch + firstOk;
        out.tracks[c.track].notes[k].pitch = to;
        B.moved.push(movedJson(t, n, to));
    }
    B.window(in, &t, c.bar, c.bar);
    Json p = Json::object();
    p["direction"] = dir;
    return B.finish(in, std::move(out), p);
}

Result<FaultResult> registerCollision(const Composition& in, const FaultRequest& r, RandomStream& rng) {
    const int bi = bassTrack(in);
    if (bi < 0) return refuse("fault.no_collision", "no bass track");
    const Track& bass = in.tracks[static_cast<std::size_t>(bi)];
    struct Cand { std::size_t track; int bar; int high; std::vector<std::pair<std::size_t, int>> notes; };  // (note, to)
    std::vector<Cand> cands;
    const int bars = songBars(in);
    for (int b = 0; b + kCollisionWindowBars <= bars; ++b) {
        const Tick a = in.timeMap.barToTick(b), e = in.timeMap.barToTick(b + kCollisionWindowBars);
        int high = -1;
        for (const auto& n : bass.notes)
            if (n.start < e && n.end() > a) high = std::max(high, n.pitch);
        if (high < 0) continue;
        for (std::size_t i = 0; i < in.tracks.size(); ++i) {
            const Track& t = in.tracks[i];
            if (static_cast<int>(i) == bi || !pitched(t) || t.locked || t.role == TrackRole::Bass) continue;
            Cand c{i, b, high, {}};
            for (std::size_t k = 0; k < t.notes.size(); ++k) {
                const Note& n = t.notes[k];
                if (n.start < a || n.start >= e || n.locked) continue;
                const int oct = std::max(1, (n.pitch - high + 11) / 12);
                if (n.pitch - 12 * oct >= 0) c.notes.emplace_back(k, n.pitch - 12 * oct);
            }
            if (c.notes.size() >= 2) cands.push_back(std::move(c));
        }
    }
    if (cands.empty()) return refuse("fault.no_collision", "no 2-bar window with a bass note and two movable notes on another pitched track");
    const Cand& c = cands[static_cast<std::size_t>(rng.below(cands.size()))];
    Composition out = in;
    Builder B(r);
    const Track& t = in.tracks[c.track];
    for (const auto& [k, to] : c.notes) {
        B.moved.push(movedJson(t, t.notes[k], to));
        out.tracks[c.track].notes[k].pitch = to;
    }
    B.window(in, &t, c.bar, c.bar + kCollisionWindowBars - 1);
    Json p = Json::object();
    p["bass_track_id"] = static_cast<std::int64_t>(bass.id);
    p["bass_high"] = c.high;
    p["window_bars"] = kCollisionWindowBars;
    return B.finish(in, std::move(out), p);
}

Result<FaultResult> brokenSectionCount(const Composition& in, const FaultRequest& r, RandomStream& rng) {
    std::vector<std::size_t> cands;
    for (std::size_t s = 0; s < in.sections.size(); ++s) {
        const Section& sec = in.sections[s];
        if (sec.bars < 2 || sec.locked) continue;
        const int lb = sec.startBar + sec.bars - 1;
        const Tick a = in.timeMap.barToTick(lb), e = in.timeMap.barToTick(lb + 1);
        bool ok = true;
        for (const auto& t : in.tracks)
            for (const auto& n : t.notes)
                if (n.start >= a && n.start < e && (n.locked || t.locked)) ok = false;
        if (ok) cands.push_back(s);
    }
    if (cands.empty()) return refuse("fault.no_section", "no unlocked section of at least 2 bars whose last bar is free of locked notes");
    const std::size_t s = cands[static_cast<std::size_t>(rng.below(cands.size()))];
    const Section& sec = in.sections[s];
    const int lb = sec.startBar + sec.bars - 1;
    const Tick a = in.timeMap.barToTick(lb), e = in.timeMap.barToTick(lb + 1);
    Composition out = in;
    Builder B(r);
    for (std::size_t i = 0; i < in.tracks.size(); ++i) {
        auto& notes = out.tracks[i].notes;
        for (const auto& n : in.tracks[i].notes)
            if (n.start >= a && n.start < e) B.removed.push(trackNoteJson(in.tracks[i], n));
        notes.erase(std::remove_if(notes.begin(), notes.end(), [&](const Note& n) { return n.start >= a && n.start < e; }), notes.end());
    }
    out.sections[s].bars -= 1;
    Json sc = Json::object();
    sc["label"] = sec.label;
    sc["start_bar"] = sec.startBar + 1;
    sc["bars_from"] = sec.bars;
    sc["bars_to"] = sec.bars - 1;
    B.sections.push(sc);
    B.window(in, nullptr, lb, lb);
    Json p = Json::object();
    p["removed_bar"] = lb + 1;
    return B.finish(in, std::move(out), p);
}

Result<FaultResult> tempoDrift(const Composition& in, const FaultRequest& r, RandomStream& rng) {
    std::vector<std::size_t> cands;
    for (std::size_t s = 0; s < in.sections.size(); ++s) {
        const Section& sec = in.sections[s];
        if (sec.bars < 2 || sec.locked) continue;
        const Tick a = in.timeMap.barToTick(sec.startBar), e = in.timeMap.barToTick(sec.startBar + sec.bars);
        if (std::none_of(in.timeMap.tempos().begin(), in.timeMap.tempos().end(), [&](const TempoChange& t) { return t.tick > a && t.tick < e; }))
            cands.push_back(s);
    }
    if (cands.empty()) return refuse("fault.no_steady_section", "no unlocked section of at least 2 bars without a tempo change inside it");
    const Section& sec = in.sections[cands[static_cast<std::size_t>(rng.below(cands.size()))]];
    const int dir = rng.below(2) == 0 ? 1 : -1;
    const Tick a = in.timeMap.barToTick(sec.startBar), e = in.timeMap.barToTick(sec.startBar + sec.bars);
    const std::int64_t base = in.timeMap.microsAt(a);
    Composition out = in;
    Builder B(r);
    for (int k = 0; k < sec.bars; ++k) {
        const Tick t = in.timeMap.barToTick(sec.startBar + k);
        const std::uint32_t to = driftMicros(base, sec.bars, dir, k);
        B.tempo.push(tempoJson(t, in.timeMap.microsAt(t), to));
        out.timeMap.setTempoMicros(t, to);
    }
    B.tempo.push(tempoJson(e, in.timeMap.microsAt(e), in.timeMap.microsAt(e)));
    out.timeMap.setTempoMicros(e, in.timeMap.microsAt(e));
    B.window(in, nullptr, sec.startBar, sec.startBar + sec.bars - 1);
    Json p = Json::object();
    p["direction"] = dir;
    p["drift_percent"] = kDriftPercent;
    p["base_micros"] = base;
    return B.finish(in, std::move(out), p);
}

using Key = std::tuple<Tick, Tick, int, int>;
Key keyOf(const Note& n) { return {n.start, n.duration, n.pitch, n.velocity}; }

std::vector<Key> keysStarting(const Track& t, Tick a, Tick e, Tick shift = 0) {
    std::vector<Key> out;
    for (const auto& n : t.notes)
        if (n.start >= a && n.start < e) out.emplace_back(n.start - a + shift, n.duration, n.pitch, n.velocity);
    std::sort(out.begin(), out.end());
    return out;
}

Result<FaultResult> recurrenceOverCeiling(const Composition& in, const FaultRequest& r, RandomStream& rng) {
    const int top = topVoice(in);
    if (top < 0 || in.tracks[static_cast<std::size_t>(top)].locked) return refuse("fault.no_melody_bar", "no unlocked top voice");
    const Track& t = in.tracks[static_cast<std::size_t>(top)];
    const int bars = songBars(in);
    std::vector<int> cands;
    for (int b = 0; b + kRecurrenceCopies < bars; ++b) {
        const Tick a = in.timeMap.barToTick(b), bpt = in.timeMap.ticksPerBar(b);
        std::vector<Tick> onsets;
        for (const auto& n : t.notes)
            if (n.start >= a && n.start < a + bpt) onsets.push_back(n.start);
        std::sort(onsets.begin(), onsets.end());
        if (std::unique(onsets.begin(), onsets.end()) - onsets.begin() < kMinMelodyOnsets) continue;
        bool ok = true, differs = false;
        const auto src = keysStarting(t, a, a + bpt);
        for (int k = 1; k <= kRecurrenceCopies && ok; ++k) {
            if (in.timeMap.ticksPerBar(b + k) != bpt || in.timeMap.barToTick(b + k) != a + k * bpt) ok = false;
            for (const auto& n : t.notes)
                if (n.locked && n.start >= a + k * bpt && n.start < a + (k + 1) * bpt) ok = false;
            if (keysStarting(t, a + k * bpt, a + (k + 1) * bpt) != src) differs = true;
        }
        if (ok && differs) cands.push_back(b);
    }
    if (cands.empty()) return refuse("fault.no_melody_bar", "no top-voice bar with 4 onsets followed by 3 bars of the same length that differ from it");
    // Candidates in seeded order; with an acceptance check the first accepted one is taken (README class 5).
    rng.shuffle(cands);
    for (const int b : cands) {
        const Tick a = in.timeMap.barToTick(b), bpt = in.timeMap.ticksPerBar(b);
        const Tick w0 = a + bpt, w1 = a + (kRecurrenceCopies + 1) * bpt;
        Composition out = in;
        Builder B(r);
        Track& ot = out.tracks[static_cast<std::size_t>(top)];
        for (const auto& n : t.notes)
            if (n.start >= w0 && n.start < w1) B.removed.push(trackNoteJson(t, n));
        ot.notes.erase(std::remove_if(ot.notes.begin(), ot.notes.end(), [&](const Note& n) { return n.start >= w0 && n.start < w1; }), ot.notes.end());
        for (int k = 1; k <= kRecurrenceCopies; ++k)
            for (const auto& n : t.notes) {
                if (n.start < a || n.start >= a + bpt) continue;
                Note c = n;
                c.id = out.allocateId();
                c.start = n.start + k * bpt;
                c.locked = false;
                c.motifId.clear();
                ot.notes.push_back(c);
                B.added.push(trackNoteJson(t, c));
            }
        B.window(in, &t, b + 1, b + kRecurrenceCopies);
        Json p = Json::object();
        p["source_bar"] = b + 1;
        p["copies"] = kRecurrenceCopies;
        auto res = B.finish(in, std::move(out), p);
        if (!r.accept || r.accept(in, res.output)) return res;
    }
    return refuse("fault.no_melody_bar", "no top-voice bar whose copy over the next 3 bars passes the acceptance check");
}

}  // namespace

const std::vector<std::string>& faultClasses() {
    static const std::vector<std::string> names = {"wrong_chord_tone", "register_collision", "broken_section_count",
                                                   "tempo_drift", "recurrence_over_ceiling"};
    return names;
}

Result<FaultResult> plantFault(const Composition& input, const FaultRequest& request) {
    RandomStream rng = RandomStream(request.seed).substream("fault." + request.faultClass);
    if (request.faultClass == "wrong_chord_tone") return wrongChordTone(input, request, rng);
    if (request.faultClass == "register_collision") return registerCollision(input, request, rng);
    if (request.faultClass == "broken_section_count") return brokenSectionCount(input, request, rng);
    if (request.faultClass == "tempo_drift") return tempoDrift(input, request, rng);
    if (request.faultClass == "recurrence_over_ceiling") return recurrenceOverCeiling(input, request, rng);
    return refuse("fault.unknown_class", "unknown fault class '" + request.faultClass + "'");
}

// ---- verifier (reads the label only) ----

namespace {

Key keyOfJson(const Json& n, const char* pitchField = "pitch") {
    return {n["start"].asInt(), n["duration"].asInt(), static_cast<int>(n[pitchField].asInt()), static_cast<int>(n["velocity"].asInt())};
}

std::string keyText(const Key& k) {
    return "start " + std::to_string(std::get<0>(k)) + " dur " + std::to_string(std::get<1>(k)) + " pitch " +
           std::to_string(std::get<2>(k)) + " vel " + std::to_string(std::get<3>(k));
}

int trackIndex(const Composition& c, std::int64_t id) {
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (static_cast<std::int64_t>(c.tracks[i].id) == id) return static_cast<int>(i);
    return -1;
}

std::vector<Key> sortedKeys(const Track& t) {
    std::vector<Key> v;
    for (const auto& n : t.notes) v.push_back(keyOf(n));
    std::sort(v.begin(), v.end());
    return v;
}

}  // namespace

std::vector<std::string> verifyFault(const Composition& input, const Composition& output, const Json& label) {
    std::vector<std::string> problems;
    auto fail = [&](const std::string& area, const std::string& m) { problems.push_back(area + ": " + m); };
    const std::string cls = label["class"].asString();
    if (label["schema"].asString() != kFaultLabelsSchema) fail("label", "schema is not " + std::string(kFaultLabelsSchema));
    if (std::find(faultClasses().begin(), faultClasses().end(), cls) == faultClasses().end()) fail("label", "unknown class");
    if (compositionSha256(input) != label["input_sha256"].asString()) fail("hash", "input hash differs from the label");
    if (compositionSha256(output) != label["output_sha256"].asString()) fail("hash", "output hash differs from the label");

    // Window: bars and ticks agree.
    const TimeMap& tm = input.timeMap;
    const auto bar = label["bar"].asInt(), barLast = label["bar_last"].asInt();
    const Tick w0 = label["start_tick"].asInt(), w1 = label["end_tick"].asInt();
    if (bar < 1 || barLast < bar || tm.barToTick(static_cast<int>(bar - 1)) != w0 || tm.barToTick(static_cast<int>(barLast)) != w1)
        fail("relation", "bar range and tick window disagree");

    // Rebuild the output from the input and the label.
    Composition rec = input;
    const Json& ch = label["changes"];
    std::vector<std::pair<int, Key>> removed, added;
    std::vector<std::tuple<int, Key, int>> moved;  // track, key (pitch_from), pitch_to
    for (const auto& r : ch["removed_notes"].asArray()) {
        const int ti = trackIndex(rec, r["track_id"].asInt());
        const Key k = keyOfJson(r);
        auto& notes = ti >= 0 ? rec.tracks[static_cast<std::size_t>(ti)].notes : rec.tracks.front().notes;
        auto it = ti < 0 ? notes.end() : std::find_if(notes.begin(), notes.end(), [&](const Note& n) { return keyOf(n) == k; });
        if (it == notes.end()) { fail("edit", "removed note not in input: " + keyText(k)); continue; }
        notes.erase(it);
        removed.emplace_back(ti, k);
    }
    for (const auto& m : ch["moved_notes"].asArray()) {
        const int ti = trackIndex(rec, m["track_id"].asInt());
        const Key k = keyOfJson(m, "pitch_from");
        auto& notes = ti >= 0 ? rec.tracks[static_cast<std::size_t>(ti)].notes : rec.tracks.front().notes;
        auto it = ti < 0 ? notes.end() : std::find_if(notes.begin(), notes.end(), [&](const Note& n) { return keyOf(n) == k; });
        if (it == notes.end()) { fail("edit", "moved note not in input: " + keyText(k)); continue; }
        it->pitch = static_cast<int>(m["pitch_to"].asInt());
        moved.emplace_back(ti, k, it->pitch);
    }
    for (const auto& a : ch["added_notes"].asArray()) {
        const int ti = trackIndex(rec, a["track_id"].asInt());
        if (ti < 0) { fail("edit", "added note on a track not in the song"); continue; }
        Note n;
        n.start = a["start"].asInt();
        n.duration = a["duration"].asInt();
        n.pitch = static_cast<int>(a["pitch"].asInt());
        n.velocity = static_cast<int>(a["velocity"].asInt());
        rec.tracks[static_cast<std::size_t>(ti)].notes.push_back(n);
        added.emplace_back(ti, keyOf(n));
    }
    for (const auto& t : ch["tempo_set"].asArray()) {
        const Tick tick = t["tick"].asInt();
        if (tm.microsAt(tick) != static_cast<std::uint32_t>(t["micros_from"].asInt())) fail("edit", "tempo before the edit differs at tick " + std::to_string(tick));
        const auto to = t["micros_to"].asInt();
        if (tick < 0 || to <= 0 || to > 16'777'215) { fail("edit", "bad tempo set"); continue; }
        rec.timeMap.setTempoMicros(tick, static_cast<std::uint32_t>(to));
    }
    for (const auto& s : ch["section_changes"].asArray()) {
        auto it = std::find_if(rec.sections.begin(), rec.sections.end(), [&](const Section& x) {
            return x.label == s["label"].asString() && x.startBar + 1 == s["start_bar"].asInt() && x.bars == s["bars_from"].asInt(); });
        if (it == rec.sections.end()) { fail("edit", "changed section not in input"); continue; }
        it->bars = static_cast<int>(s["bars_to"].asInt());
    }
    if (rec.tracks.size() != output.tracks.size()) fail("unlabelled", "track count differs");
    else
        for (std::size_t i = 0; i < rec.tracks.size(); ++i)
            if (rec.tracks[i].id != output.tracks[i].id || sortedKeys(rec.tracks[i]) != sortedKeys(output.tracks[i]))
                fail("unlabelled", "notes of track " + rec.tracks[i].name + " differ from the labelled edit");
    if (rec.sections != output.sections) fail("unlabelled", "sections differ from the labelled edit");
    if (rec.chords != output.chords) fail("unlabelled", "chords differ");
    {
        auto pairs = [](const TimeMap& m) {
            std::vector<std::pair<Tick, std::uint32_t>> v;
            for (const auto& t : m.tempos()) v.emplace_back(t.tick, t.microsPerQuarter);
            return v;
        };
        if (pairs(rec.timeMap) != pairs(output.timeMap)) fail("unlabelled", "tempo map differs from the labelled edit");
    }

    // Class relations.
    const Json& P = label["params"];
    const int ti = trackIndex(input, label["track_id"].asInt());
    const bool songLevel = cls == "broken_section_count" || cls == "tempo_drift";
    if (!songLevel && ti < 0) fail("relation", "fault track not in song");
    if (songLevel && (label["track_id"].asInt() != -1 || !label["track"].isNull())) fail("relation", "song-level fault names a track");
    auto inWindow = [&](Tick t) { return t >= w0 && t < w1; };
    const std::size_t nRemoved = removed.size(), nMoved = moved.size(), nAdded = added.size(), nTempo = ch["tempo_set"].size(),
                      nSections = ch["section_changes"].size();
    if (cls == "wrong_chord_tone") {
        if (nMoved == 0 || nRemoved || nAdded || nTempo || nSections) fail("relation", "wrong_chord_tone moves notes only");
        if (input.tracks.size() > static_cast<std::size_t>(std::max(ti, 0)) && ti >= 0 && input.tracks[static_cast<std::size_t>(ti)].role == TrackRole::Bass)
            fail("relation", "bass track faulted");
        for (const auto& [t, k, to] : moved) {
            const ChordEvent* c = chordAt(input, std::get<0>(k));
            if (t != ti || !inWindow(std::get<0>(k))) fail("relation", "moved note outside the fault window");
            if (std::abs(to - std::get<2>(k)) != 1 || !inChord(c, std::get<2>(k)) || inChord(c, to))
                fail("relation", "not a chord tone moved by one semitone to a non-chord tone: " + keyText(k));
        }
    } else if (cls == "register_collision") {
        if (nMoved < 2 || nRemoved || nAdded || nTempo || nSections) fail("relation", "register_collision moves notes only");
        const int bi = trackIndex(input, P["bass_track_id"].asInt());
        int high = -1;
        if (bi >= 0)
            for (const auto& n : input.tracks[static_cast<std::size_t>(bi)].notes)
                if (n.start < w1 && n.end() > w0) high = std::max(high, n.pitch);
        if (bi < 0 || bi == ti || high < 0 || high != P["bass_high"].asInt()) fail("relation", "bass track or its highest note in the window differs");
        for (const auto& [t, k, to] : moved) {
            const int d = std::get<2>(k) - to;
            if (t != ti || !inWindow(std::get<0>(k))) fail("relation", "moved note outside the fault window");
            if (d < 12 || d % 12 != 0 || to > high || (d > 12 && to + 12 <= high) || to < 0)
                fail("relation", "not the smallest whole-octave drop to at or below the bass: " + keyText(k));
        }
    } else if (cls == "broken_section_count") {
        if (nSections != 1 || nMoved || nAdded || nTempo) fail("relation", "broken_section_count changes one section and removes notes");
        else {
            const Json& s = ch["section_changes"].asArray()[0];
            const auto last = s["start_bar"].asInt() + s["bars_to"].asInt();
            if (s["bars_from"].asInt() < 2 || s["bars_to"].asInt() != s["bars_from"].asInt() - 1 || P["removed_bar"].asInt() != last ||
                bar != last || barLast != last)
                fail("relation", "section not shortened by its last bar");
        }
        for (const auto& [t, k] : removed)
            if (!inWindow(std::get<0>(k))) fail("relation", "removed note outside the removed bar");
        for (const auto& t : output.tracks)
            for (const auto& n : t.notes)
                if (inWindow(n.start)) { fail("relation", "a note still starts in the removed bar"); break; }
    } else if (cls == "tempo_drift") {
        const auto& ts = ch["tempo_set"].asArray();
        const std::int64_t n = barLast - bar + 1, dir = P["direction"].asInt(), base = P["base_micros"].asInt();
        if (nMoved || nRemoved || nAdded || nSections || static_cast<std::int64_t>(ts.size()) != n + 1 || n < 2 || (dir != 1 && dir != -1) ||
            P["drift_percent"].asInt() != kDriftPercent || base != tm.microsAt(w0))
            fail("relation", "tempo_drift sets one tempo per section bar and one at its end");
        else {
            for (std::int64_t k = 0; k < n; ++k)
                if (ts[static_cast<std::size_t>(k)]["tick"].asInt() != tm.barToTick(static_cast<int>(bar - 1 + k)) ||
                    ts[static_cast<std::size_t>(k)]["micros_to"].asInt() != driftMicros(base, n, dir, k))
                    fail("relation", "bar " + std::to_string(bar + k) + " is not on the steady drift");
            if (ts.back()["tick"].asInt() != w1 || ts.back()["micros_to"].asInt() != tm.microsAt(w1)) fail("relation", "tempo not restored at the section end");
            for (const auto& t : tm.tempos())
                if (t.tick > w0 && t.tick < w1) fail("relation", "input has a tempo change inside the section");
        }
    } else if (cls == "recurrence_over_ceiling") {
        const auto copies = P["copies"].asInt(), src = P["source_bar"].asInt();
        if (nMoved || nTempo || nSections || copies != kRecurrenceCopies || src != bar - 1 || barLast != bar + copies - 1 || ti < 0)
            fail("relation", "recurrence_over_ceiling copies the source bar over the next 3 bars");
        else {
            const Track& t = input.tracks[static_cast<std::size_t>(ti)];
            const Tick a = tm.barToTick(static_cast<int>(src - 1)), bpt = w0 - a;
            const auto source = keysStarting(t, a, w0);
            std::vector<Key> want, got, inWin;
            for (std::int64_t k = 1; k <= copies; ++k)
                for (const auto& s : source) want.emplace_back(std::get<0>(s) + a + k * bpt, std::get<1>(s), std::get<2>(s), std::get<3>(s));
            for (const auto& [tt, k] : added) {
                if (tt != ti) fail("relation", "added note on another track");
                got.push_back(k);
            }
            std::sort(want.begin(), want.end());
            std::sort(got.begin(), got.end());
            if (source.size() < static_cast<std::size_t>(kMinMelodyOnsets) || want != got) fail("relation", "added notes are not exact copies of the source bar");
            for (const auto& n : t.notes)
                if (inWindow(n.start)) inWin.push_back(keyOf(n));
            std::vector<Key> rem;
            for (const auto& [tt, k] : removed) {
                if (tt != ti || !inWindow(std::get<0>(k))) fail("relation", "removed note outside the copied bars");
                rem.push_back(k);
            }
            std::sort(inWin.begin(), inWin.end());
            std::sort(rem.begin(), rem.end());
            if (inWin != rem) fail("relation", "copied bars still hold notes of the input");
        }
    }
    return problems;
}

}  // namespace mg::analysis
