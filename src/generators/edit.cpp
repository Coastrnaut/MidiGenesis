// MG-110..MG-113 lock-respecting editing operations.
#include "midigenesis/generators/edit.h"

#include <algorithm>
#include <cmath>

namespace mg::edit {

Tick snapTick(Tick t, Tick grid) {
    if (grid <= 0) return t;
    Tick q = (t + grid / 2) / grid * grid;
    return t < 0 ? -snapTick(-t, grid) : q;
}

namespace {
Track* track(Composition& c, StableId id) { return c.findTrack(id); }
Note* note(Track& t, StableId id) { for (auto& n : t.notes) if (n.id == id) return &n; return nullptr; }
Status editable(Track* t, Note* n) {
    if (!t) return Status::fail("edit.no_track", "unknown track");
    if (t->locked) return Status::fail("edit.locked", "track is locked");
    if (n && n->locked) return Status::fail("edit.locked", "note is locked");
    return okStatus();
}
}  // namespace

Result<StableId> addNote(Composition& c, StableId tid, Tick start, Tick duration, int pitch, int velocity) {
    Track* t = track(c, tid);
    if (auto st = editable(t, nullptr); !st) return st.error();
    if (start < 0 || duration <= 0 || pitch < 0 || pitch > 127 || velocity < 1 || velocity > 127) return Result<StableId>::fail("edit.range", "note fields out of range");
    StableId id = c.allocateId();
    t->notes.push_back({id, start, duration, pitch, velocity});
    t->sortEvents();
    return id;
}

Status moveNote(Composition& c, StableId tid, StableId nid, Tick dt, int dp, Tick snap) {
    Track* t = track(c, tid);
    Note* n = t ? note(*t, nid) : nullptr;
    if (t && !n) return Status::fail("edit.no_note", "unknown note");
    if (auto st = editable(t, n); !st) return st;
    Tick s = snapTick(n->start + dt, snap);
    int p = n->pitch + dp;
    if (s < 0 || p < 0 || p > 127) return Status::fail("edit.range", "move would leave the valid range");
    n->start = s;
    n->pitch = p;
    t->sortEvents();
    return okStatus();
}

Status resizeNote(Composition& c, StableId tid, StableId nid, Tick d, Tick snap) {
    Track* t = track(c, tid);
    Note* n = t ? note(*t, nid) : nullptr;
    if (t && !n) return Status::fail("edit.no_note", "unknown note");
    if (auto st = editable(t, n); !st) return st;
    Tick nd = snap > 0 ? std::max(snap, snapTick(d, snap)) : d;
    if (nd <= 0) return Status::fail("edit.range", "duration must be positive");
    n->duration = nd;
    return okStatus();
}

Status setVelocity(Composition& c, StableId tid, StableId nid, int v) {
    Track* t = track(c, tid);
    Note* n = t ? note(*t, nid) : nullptr;
    if (t && !n) return Status::fail("edit.no_note", "unknown note");
    if (auto st = editable(t, n); !st) return st;
    if (v < 1 || v > 127) return Status::fail("edit.range", "velocity must be 1..127");
    n->velocity = v;
    return okStatus();
}

Status deleteNote(Composition& c, StableId tid, StableId nid) {
    Track* t = track(c, tid);
    Note* n = t ? note(*t, nid) : nullptr;
    if (t && !n) return Status::fail("edit.no_note", "unknown note");
    if (auto st = editable(t, n); !st) return st;
    t->notes.erase(std::remove_if(t->notes.begin(), t->notes.end(), [&](const Note& x) { return x.id == nid; }), t->notes.end());
    return okStatus();
}

Result<Region> setChordSymbol(Composition& c, std::size_t i, const std::string& symbol) {
    if (i >= c.chords.size()) return Result<Region>::fail("edit.no_chord", "chord index out of range");
    if (c.chords[i].locked) return Result<Region>::fail("edit.locked", "chord is locked");
    auto chord = theory::parseChordSymbol(symbol);
    if (!chord) return chord.error();
    auto& e = c.chords[i];
    e.symbol = symbol;
    e.root = chord.value().root;
    e.bass = chord.value().bass;
    e.pitchClasses = chord.value().pitchClasses();
    e.roman.clear();  // no longer derived from the grammar
    int a = c.timeMap.tickToBar(e.start).bar;
    auto endPos = c.timeMap.tickToBar(e.start + e.duration);
    int b = endPos.bar + (endPos.tickInBar > 0 ? 1 : 0);
    return Region{a, std::max(a + 1, b)};
}

std::vector<StableId> audibleTracks(const Composition& c) {
    bool anySolo = std::any_of(c.tracks.begin(), c.tracks.end(), [](const Track& t) { return t.solo; });
    std::vector<StableId> out;
    for (const auto& t : c.tracks) if (!t.muted && (!anySolo || t.solo)) out.push_back(t.id);
    return out;
}

Status setTrackProgram(Composition& c, StableId tid, int program) {
    Track* t = track(c, tid);
    if (!t) return Status::fail("edit.no_track", "unknown track");
    // MG-520 (MG-515 follow-up): the instrument is track content; a locked track keeps it (as setTrackInstrument does).
    if (t->locked) return Status::fail("edit.locked", "the track is locked: unlock it to change its instrument");
    if (program < 0 || program > 127) return Status::fail("edit.range", "program must be 0..127");
    t->program = program;
    return okStatus();
}

Status setTrackChannel(Composition& c, StableId tid, int ch) {
    Track* t = track(c, tid);
    if (!t) return Status::fail("edit.no_track", "unknown track");
    // MG-520 follow-up: the channel routes the track's instrument; a locked track keeps it (as setTrackProgram does).
    if (t->locked) return Status::fail("edit.locked", "the track is locked: unlock it to change its channel");
    if (ch < 0 || ch > 15) return Status::fail("edit.range", "channel must be 0..15");
    bool drums = t->role == TrackRole::Drums || t->role == TrackRole::Percussion;
    if (drums && ch != kPercussionChannel) return Status::fail("edit.drum_channel", "drum tracks must stay on channel 10 (index 9)");
    if (!drums && ch == kPercussionChannel) return Status::fail("edit.drum_channel", "channel 10 is reserved for percussion");
    t->channel = ch;
    return okStatus();
}

Result<RegenReport> regenerateRegion(Composition& c, const RegenSpec& spec) {
    using R = Result<RegenReport>;
    if (spec.startBar < 0 || spec.endBar <= spec.startBar) return R::fail("regen.bad_region", "region must satisfy 0 <= start < end");
    if (spec.tracks.empty()) return R::fail("regen.no_tracks", "select at least one track");
    for (StableId id : spec.tracks) {
        Track* t = c.findTrack(id);
        if (!t) return R::fail("regen.no_track", "unknown track");
        if (t->locked) return R::fail("regen.locked", "track '" + t->name + "' is locked");
    }
    Tick a = c.timeMap.barToTick(spec.startBar), b = c.timeMap.barToTick(spec.endBar);
    RegenReport rep;
    gen::Context ctx;
    ctx.timeMap = c.timeMap; ctx.key = c.key; ctx.chords = c.chords;
    RandomStream root(spec.seed);
    const auto& reg = gen::GeneratorRegistry::builtin();
    for (StableId id : spec.tracks) {
        Track& t = *c.findTrack(id);
        std::string strategy = !spec.strategy.empty() ? spec.strategy : (reg.contains(t.engine) ? t.engine : std::string(t.role == TrackRole::Drums ? "drums_rock" : t.role == TrackRole::Bass ? "bass_root_fifth" : "contour_arch"));
        if (!reg.contains(strategy)) return R::fail("regen.unknown_strategy", "unknown strategy '" + strategy + "'");
        const auto& inst = theory::defaultInstrumentFor(t.role);
        int lo = 127, hi = 0;
        for (auto& n : t.notes) { lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); }
        gen::StrategyInput in;
        in.ctx = ctx;
        in.role = t.role;
        in.startBar = spec.startBar;
        in.bars = spec.endBar - spec.startBar;
        in.low = lo <= hi ? std::max(inst.low, lo - 2) : inst.low;
        in.high = lo <= hi ? std::min(inst.high, std::max(hi + 2, in.low + 12)) : inst.high;
        if (t.role == TrackRole::Drums || t.role == TrackRole::Percussion) { in.low = 27; in.high = 87; }
        auto fresh = reg.run(strategy, in, root.substream("regen:" + std::to_string(id)));
        if (!fresh) return fresh.error();
        std::vector<Note> kept;
        for (const auto& n : t.notes) {
            if (!n.locked && n.start >= a && n.start < b) { ++rep.notesRemoved; continue; }
            kept.push_back(n);
        }
        for (auto n : fresh.value()) {
            if (n.start < a || n.start >= b) continue;
            n.duration = std::min(n.duration, b - n.start);  // boundary repair: never spill past the region
            n.id = c.allocateId();
            kept.push_back(n);
            ++rep.notesAdded;
        }
        t.notes = std::move(kept);
        t.sortEvents();
        rep.log.push_back("regenerated " + t.name + " bars " + std::to_string(spec.startBar) + "-" + std::to_string(spec.endBar) + " with " + strategy);
    }
    return rep;
}

}  // namespace mg::edit
