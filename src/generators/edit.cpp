// MG-110..MG-113 lock-respecting editing operations.
#include "midigenesis/generators/edit.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/analysis/findings.h"
#include "midigenesis/core/engine_record.h"
#include "midigenesis/core/owned_bars.h"
#include "midigenesis/core/preview_sound.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/core/time.h"
#include "midigenesis/generators/listen_context.h"
#include "midigenesis/generators/motif_context.h"
#include "midigenesis/generators/pipeline.h"
#include "midigenesis/generators/region_context.h"
#include "midigenesis/generators/regen_form.h"
#include "midigenesis/theory/low_tuning.h"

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
    e.estimated = false;  // MG-1602: the person's choice now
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
    chooseSound(c, *t, program);  // MG-3552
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

// ---------------- MG-1059 scoped regeneration ----------------

std::string regenScopeText(const RegenScope& s) {
    std::string o = "regen T";
    for (std::size_t i = 0; i < s.tracks.size(); ++i) o += (i ? "," : "") + std::to_string(s.tracks[i]);
    return o + " [" + std::to_string(s.begin) + "," + std::to_string(s.end) + ")";
}

const char* strategyOriginName(StrategyOrigin o) {
    switch (o) {
        case StrategyOrigin::Explicit: return "explicit";
        case StrategyOrigin::Recorded: return "recorded";
        case StrategyOrigin::RoleDefault: return "role_default";
    }
    return "explicit";
}

std::string ResolvedStrategy::text() const {
    switch (origin) {
        case StrategyOrigin::Explicit: return id + " (explicit)";
        case StrategyOrigin::Recorded: return id + " (recorded engine)";
        case StrategyOrigin::RoleDefault:
            return trackOrigin.empty() ? id + " (role default (no recorded engine))"
                                       : id + " (role default (track origin: " + trackOrigin + "))";
    }
    return id;
}

// MG-4378 FR-005 (US2 scenario 3): a lane an MG Chart wrote records the chart writer ("mgchart", chart_smf.cpp), not a strategy, so the
// offline Regenerate treats it like an imported lane (role default, track origin named) instead of refusing it.
bool isEngineSentinel(const std::string& engine) { return engine == "import" || engine == "pipeline" || engine == "mgchart"; }

namespace {
std::string roleDefaultStrategy(TrackRole r) { return r == TrackRole::Drums ? "drums_rock" : r == TrackRole::Bass ? "bass_root_fifth" : "contour_arch"; }

// MG-1059 amendment 001 (RR22-0002): a strategy refusal offers choices: the role default, then at most five enabled
// strategies of the registry that declare the track's role, in id order. Message text only; the codes are unchanged.
std::string strategyChoices(const Track& t, const gen::GeneratorRegistry& reg) {
    const std::string def = roleDefaultStrategy(t.role);
    std::vector<std::string> ids;
    for (const auto& info : reg.list())
        if (info.id != def && std::find(info.roles.begin(), info.roles.end(), t.role) != info.roles.end()) ids.push_back(info.id);
    std::sort(ids.begin(), ids.end());
    std::string out = "; choices for " + roleName(t.role) + ": " + def + " (role default)";
    for (std::size_t i = 0; i < ids.size() && i < 5; ++i) out += ", " + ids[i];
    return out;
}
}  // namespace

Result<ResolvedStrategy> resolveStoredStrategy(const Track& t, const std::string& explicitStrategy,
                                               const gen::GeneratorRegistry& reg) {
    using R = Result<ResolvedStrategy>;
    if (!explicitStrategy.empty()) {
        if (!reg.contains(explicitStrategy))
            return R::fail("regen.unknown_strategy", "unknown strategy '" + explicitStrategy + "'" + strategyChoices(t, reg));
        return ResolvedStrategy{explicitStrategy, StrategyOrigin::Explicit};
    }
    if (!t.engine.empty() && !isEngineSentinel(t.engine)) {
        if (!reg.contains(t.engine))
            return R::fail("regen.unknown_stored_strategy", "track '" + t.name + "' records engine '" + t.engine +
                                                                "', which this build does not know; choose a strategy explicitly" +
                                                                strategyChoices(t, reg));
        return ResolvedStrategy{t.engine, StrategyOrigin::Recorded};
    }
    std::string role = roleDefaultStrategy(t.role);
    // MG-1059 FR-009a: the role-default table (Drums -> drums_rock, Bass -> bass_root_fifth, every other role ->
    // contour_arch) is named in the spec; an engine sentinel is reported as the track origin.
    return ResolvedStrategy{role, StrategyOrigin::RoleDefault, t.engine};
}

namespace {

int trackIndex(const Composition& c, StableId id) {
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (c.tracks[i].id == id) return static_cast<int>(i);
    return -1;
}
const Track* findTrackC(const Composition& c, StableId id) {
    int i = trackIndex(c, id);
    return i < 0 ? nullptr : &c.tracks[static_cast<std::size_t>(i)];
}

// MG-1059 FR-011: the MG-1054 location text, "T<track>:<bar.beat.tick> [<start>,<end>)" (or "song:...").
std::string regenLocation(const Composition& c, int track, Tick start, Tick end, std::vector<StableId> ids = {}) {
    return analysis::locationText(analysis::locateNotes(c, track, std::move(ids), start, end));
}
std::string noteLocation(const Composition& c, int track, const Note& n) {
    return regenLocation(c, track, n.start, n.start + std::max<Tick>(n.duration, 1), {n.id});
}

struct Protection {
    std::vector<RegionLock> regions;   // notes-kind region locks
    std::vector<RegionLock> sections;  // locked sections (all tracks)
    bool protects(StableId track, const Note& n) const {
        for (const auto& l : regions)
            if ((l.kinds & kRegionNotes) && regionLockCovers(l, track) && noteSoundsIn(n, l)) return true;
        for (const auto& l : sections)
            if (noteSoundsIn(n, l)) return true;
        return false;
    }
};

Result<Protection> protectionOf(const Composition& c) {
    auto rl = regionLocksOf(c);
    if (!rl) return Result<Protection>::fail("regen.locked", "the song's region locks cannot be read (" + rl.error().message +
                                                                 "); nothing was regenerated");
    Protection p;
    p.regions = rl.value();
    p.sections = lockedSectionRegions(c);
    return p;
}

// MG-3472: the locks that together cover every moment of [a, b) on this track, in words; "" when a moment is free.
std::string locksCovering(const Composition& c, const Protection& p, StableId track, Tick a, Tick b) {
    struct Span { Tick start, end; std::string name; };
    std::vector<Span> spans;
    for (const auto& s : c.sections)
        if (s.locked) spans.push_back({c.timeMap.barToTick(s.startBar), c.timeMap.barToTick(s.startBar + s.bars), "section '" + s.label + "'"});
    for (const auto& l : p.regions)
        if ((l.kinds & kRegionNotes) && regionLockCovers(l, track)) spans.push_back({l.start, l.end, "lock " + l.id + (l.reason.empty() ? "" : " (" + l.reason + ")")});
    std::sort(spans.begin(), spans.end(), [](const Span& x, const Span& y) { return std::tie(x.start, x.end, x.name) < std::tie(y.start, y.end, y.name); });
    std::string names;
    Tick free = a;  // everything before it is locked
    for (const Span& s : spans) {
        if (s.start > free || free >= b) break;
        if (s.end <= free) continue;
        free = s.end;
        names += (names.empty() ? "" : ", ") + s.name;
    }
    return free >= b ? names : std::string();
}

bool contains(const std::vector<StableId>& v, StableId id) { return std::find(v.begin(), v.end(), id) != v.end(); }

}  // namespace

std::vector<Note> resolveFreshNotes(const std::vector<Note>& retained, std::vector<Note> fresh, Tick a, Tick b,
                                    RegenReport& rep) {
    std::stable_sort(fresh.begin(), fresh.end(), [](const Note& x, const Note& y) { return x.start < y.start; });
    std::vector<Note> kept;
    for (auto n : fresh) {
        if (n.start < a || n.start >= b) continue;
        if (n.start + n.duration > b) { n.duration = b - n.start; ++rep.clippedAtEnd; }
        bool leftOut = false, shortened = false;
        auto against = [&](const Note& o) {
            if (leftOut || o.pitch != n.pitch) return;
            Tick oEnd = o.start + std::max<Tick>(o.duration, 1);
            Tick nEnd = n.start + std::max<Tick>(n.duration, 1);
            if (!(n.start < oEnd && o.start < nEnd)) return;  // no overlap
            if (n.start < o.start && o.start - n.start >= kMinCollisionRemainder) {
                n.duration = o.start - n.start;
                shortened = true;
            } else {
                leftOut = true;
            }
        };
        // Retained notes first (never changed), then earlier fresh notes (the later onset yields).
        for (const auto& o : retained) against(o);
        for (const auto& o : kept) against(o);
        if (leftOut) { ++rep.leftOutForCollision; continue; }
        if (shortened) ++rep.shortenedForCollision;
        kept.push_back(n);
    }
    return kept;
}

std::string motifReportText(const RegenReport& rep) {
    const auto count = [](int n, const char* one, const char* many) { return std::to_string(n) + " " + (n == 1 ? one : many); };
    std::string t = "Motif of the bar before: ";
    if (rep.motifPlaced > 0) {
        t += count(rep.motifPlaced, "note", "notes") + " placed";
        const int shift = rep.motifOctaveShift;
        if (shift != 0) t += std::string(", moved ") + (shift > 0 ? "up " : "down ") + std::to_string(std::abs(shift)) + " semitones";
    } else {
        const std::string& why = rep.motifUnavailable;
        t += "not placed";
        if (why == "no_hook") t += ", because the bar before has fewer than two notes of the track";
        if (why == "no_fresh_notes") t += ", because there was no new note to place it on";
        if (why == "song_start") t += ", because there is no bar before the chosen bars";
        if (why == "empty_window") t += ", because the bar before is empty";
    }
    if (rep.registerFolded > 0) t += "; " + count(rep.registerFolded, "new note", "new notes") + " moved by octaves into the register";
    if (rep.leftOutRegister > 0) t += "; " + count(rep.leftOutRegister, "new note", "new notes") + " left out, because the motif or the register left no room";
    if (rep.finalBeatRetargeted > 0) t += "; " + count(rep.finalBeatRetargeted, "last note", "last notes") + " moved to a chord tone";
    const int kept = rep.leftOutForCollision + rep.leftOutProtected;
    if (kept > 0) t += "; " + count(kept, "new note", "new notes") + " left out beside kept or locked notes";
    return t + ".";
}

std::string canonicalEventHash(const Composition& c, const std::vector<StableId>& tracks) {
    std::vector<const Track*> ts;
    for (const auto& t : c.tracks)
        if (tracks.empty() || contains(tracks, t.id)) ts.push_back(&t);
    std::sort(ts.begin(), ts.end(), [](const Track* x, const Track* y) { return x->id < y->id; });
    std::string text;
    for (const Track* t : ts) {
        text += "track " + std::to_string(t->id) + "\n";
        std::vector<std::array<long long, 4>> rows;
        for (const auto& n : t->notes) rows.push_back({static_cast<long long>(n.start), static_cast<long long>(n.duration), n.pitch, n.velocity});
        std::sort(rows.begin(), rows.end());
        for (const auto& r : rows)
            text += std::to_string(r[0]) + " " + std::to_string(r[1]) + " " + std::to_string(r[2]) + " " + std::to_string(r[3]) + "\n";
    }
    return sha256Hex(text);
}

Status checkScopedResult(const Composition& before, const Composition& after, const RegenScope& scope,
                         const std::vector<StableId>& extraProtected, int earlyNotes) {
    auto prot = protectionOf(before);
    if (!prot) return prot.error();
    const Protection& p = prot.value();
    auto fail = [](const char* code, const std::string& what, const std::string& where) {
        return Status::fail(code, what + " at " + where + "; nothing was changed");
    };
    // Song fields and tracks outside the scope: compare everything except the selected tracks' notes and nextId.
    {
        Composition x = after;
        x.nextId = before.nextId;
        for (auto& t : x.tracks)
            if (contains(scope.tracks, t.id))
                if (const Track* bt = findTrackC(before, t.id)) t.notes = bt->notes;
        for (StableId id : scope.tracks) {  // MG-2232: the record of who wrote the bars follows the notes
            const auto old = before.metadata.find(engineRecordKey(id));
            if (old == before.metadata.end()) x.metadata.erase(engineRecordKey(id));
            else x.metadata[engineRecordKey(id)] = old->second;
        }
        gen::storePadBassGuard(x, gen::padBassGuardOf(before));  // MG-1544: the guard setting may be stored with the song
        if (projectText(x) != projectText(before)) {
            // Name the first differing note of an unselected track when there is one.
            for (std::size_t i = 0; i < before.tracks.size(); ++i) {
                const Track& bt = before.tracks[i];
                if (contains(scope.tracks, bt.id)) continue;
                const Track* at = findTrackC(after, bt.id);
                if (!at) return fail("regen.outside_scope", "track '" + bt.name + "' outside the scope was removed", regenLocation(before, static_cast<int>(i), 0, 0));
                for (const auto& n : bt.notes)
                    if (std::find(at->notes.begin(), at->notes.end(), n) == at->notes.end())
                        return fail("regen.outside_scope", "a note of track '" + bt.name + "' outside the scope changed", noteLocation(before, static_cast<int>(i), n));
                for (const auto& n : at->notes)
                    if (std::find(bt.notes.begin(), bt.notes.end(), n) == bt.notes.end())
                        return fail("regen.outside_scope", "a note was added to track '" + bt.name + "' outside the scope", noteLocation(before, static_cast<int>(i), n));
            }
            return fail("regen.outside_scope", "song data outside the regenerated notes changed", regenLocation(before, -1, 0, 0));
        }
    }
    const OwnedBars bars = ownedBars(before, scope.begin, scope.end, earlyNotes);  // MG-5404: an early first note belongs to its own bar
    for (StableId id : scope.tracks) {
        const Track* bt = findTrackC(before, id);
        const Track* at = findTrackC(after, id);
        int ti = trackIndex(before, id);
        if (!bt || !at) return Status::fail("regen.no_track", "unknown track");
        // Every protected note of `before` must be present unchanged.
        for (const auto& n : bt->notes) {
            bool outside = !bars.contains(n);
            bool locked = n.locked || p.protects(id, n) || contains(extraProtected, n.id);
            if (!outside && !locked) continue;
            if (std::find(at->notes.begin(), at->notes.end(), n) != at->notes.end()) continue;
            if (outside) return fail("regen.outside_scope", "a note outside the scope on track '" + bt->name + "' changed", noteLocation(before, ti, n));
            return fail("regen.lock_violation", "a protected note on track '" + bt->name + "' changed", noteLocation(before, ti, n));
        }
        // Every new or changed note must belong to the scope and must not sound inside a protected range.
        for (const auto& n : at->notes) {
            if (std::find(bt->notes.begin(), bt->notes.end(), n) != bt->notes.end()) continue;
            if (!bars.contains(n))
                return fail("regen.outside_scope", "a new note on track '" + bt->name + "' starts outside the scope", noteLocation(after, ti, n));
            if (p.protects(id, n))
                return fail("regen.lock_violation", "a new note on track '" + bt->name + "' sounds inside a locked range", noteLocation(after, ti, n));
        }
    }
    if (auto v = regionLockViolations(before, after); !v.empty())
        return fail("regen.lock_violation", "locked material changed (" + describeLockViolations(before, v) + ")", regenLocation(before, -1, scope.begin, scope.end));
    return okStatus();
}

Status checkRegenReport(const Composition& before, const Composition& after, const RegenReport& report) {
    const auto wrong = [](const std::string& what) { return Status::fail("regen.report_wrong", "the report does not match the song: " + what); };
    if (report.log.size() != report.tracks.size()) return wrong("it needs one line for each track");
    int removedInAll = 0, addedInAll = 0;
    for (StableId id : report.scope.tracks) {
        const Track* was = findTrackC(before, id);
        const Track* is = findTrackC(after, id);
        if (!was || !is) return wrong("track " + std::to_string(id) + " is missing");
        std::vector<StableId> old, now;
        for (const auto& n : was->notes) old.push_back(n.id);
        for (const auto& n : is->notes) now.push_back(n.id);
        std::sort(old.begin(), old.end());
        std::sort(now.begin(), now.end());
        std::vector<StableId> gone, fresh;
        std::set_difference(old.begin(), old.end(), now.begin(), now.end(), std::back_inserter(gone));
        std::set_difference(now.begin(), now.end(), old.begin(), old.end(), std::back_inserter(fresh));
        const int removed = static_cast<int>(gone.size()), added = static_cast<int>(fresh.size());
        const auto entry = std::find_if(report.tracks.begin(), report.tracks.end(), [id](const RegenTrackReport& t) { return t.track == id; });
        if (entry == report.tracks.end()) return wrong("track '" + was->name + "' has no entry");
        if (entry->removed != removed || entry->added != added)
            return wrong("track '" + was->name + "' lost " + std::to_string(removed) + " and got " + std::to_string(added) + " notes, the report says " +
                         std::to_string(entry->removed) + " and " + std::to_string(entry->added));
        const std::string& line = report.log[static_cast<std::size_t>(entry - report.tracks.begin())];  // names can occur twice, so the place counts
        const bool saysRegenerated = line.rfind("regenerated " + was->name + " bars ", 0) == 0;
        if (saysRegenerated != (removed + added > 0)) return wrong("track '" + was->name + "' is " + (saysRegenerated ? "called regenerated but did not change" : "changed but not named"));
        removedInAll += removed;
        addedInAll += added;
    }
    if (report.tracks.size() != report.scope.tracks.size()) return wrong("it has an entry for a track outside the scope");
    if (report.notesRemoved != removedInAll || report.notesAdded != addedInAll) return wrong("the sums are wrong");
    return okStatus();
}

KeySignature keyInBar(const Composition& song, int bar) {
    KeySignature key = song.key;
    int from = -1;
    for (const KeyChange& change : song.keyChanges)
        if (change.bar <= bar && change.bar >= from) {
            key = change.key;
            from = change.bar;
        }
    return key;
}

namespace {

// MG-1496 infill controls.
Status checkInfillControls(const InfillControls& k, int bars) {
    const auto bad = [](const std::string& what) { return Status::fail("regen.bad_controls", what); };
    if (k.low.has_value() != k.high.has_value()) return bad("a pitch range needs both low and high");
    if (k.low && (*k.low < 0 || *k.high > 127 || *k.low > *k.high)) return bad("a pitch range needs 0 <= low <= high <= 127");
    if (k.polyphony && *k.polyphony < 1) return bad("polyphony must be at least 1");
    if (!k.density.empty() && k.density.size() != 1 && k.density.size() != static_cast<std::size_t>(bars))
        return bad("density needs one value, or one value for each of the " + std::to_string(bars) + " regenerated bars");
    for (int d : k.density)
        if (d < 0) return bad("density values must be 0 or more");
    if (k.busyness && !(*k.busyness >= 0.0 && *k.busyness <= 1.0)) return bad("busyness must be between 0 and 1");
    return okStatus();
}

// Range, busyness, density, polyphony on the fresh candidates (spec FR-002..FR-006). Kept notes count toward
// polyphony only. The order of the remaining candidates is preserved.
void applyInfillControls(std::vector<Note>& cand, const std::vector<Note>& kept, const InfillControls& k, bool pitched,
                         const TimeMap& tm, int startBar, RegenReport& rep) {
    if (pitched && k.low) {
        std::vector<Note> out;
        for (auto n : cand) {
            if (n.pitch < *k.low || n.pitch > *k.high) {
                int best = -1, bestShift = 0;
                for (int s = -10; s <= 10; ++s) {  // fewest octaves; on a tie the lower pitch
                    const int p = n.pitch + 12 * s;
                    if (p < *k.low || p > *k.high) continue;
                    if (best < 0 || std::abs(s) < std::abs(bestShift) || (std::abs(s) == std::abs(bestShift) && p < best)) {
                        best = p;
                        bestShift = s;
                    }
                }
                if (best < 0) { ++rep.controlsLeftOutRange; continue; }
                n.pitch = best;
                ++rep.controlsFolded;
            }
            out.push_back(n);
        }
        cand = std::move(out);
    }
    const Tick six = std::max<Tick>(1, static_cast<Tick>(tm.ppq()) / 4);
    const auto slotOf = [&](const Note& n) { return static_cast<int>(tm.tickToBar(n.start).tickInBar / six); };
    std::vector<bool> keep(cand.size(), true);
    std::map<int, std::vector<std::size_t>> byBar;
    for (std::size_t i = 0; i < cand.size(); ++i) byBar[tm.tickToBar(cand[i].start).bar].push_back(i);
    for (auto& [bar, idx] : byBar) {
        if (k.busyness) {
            const int slots = std::max(1, static_cast<int>(tm.ticksPerBar(bar) / six));
            const int allowed = static_cast<int>(std::floor(*k.busyness * slots + 1e-9));
            std::map<int, Tick> positions;  // slot -> its first onset
            for (std::size_t i : idx) {
                const int s = slotOf(cand[i]);
                auto it = positions.find(s);
                if (it == positions.end() || cand[i].start < it->second) positions[s] = cand[i].start;
            }
            std::vector<std::pair<int, Tick>> ranked(positions.begin(), positions.end());
            std::stable_sort(ranked.begin(), ranked.end(), [&](const auto& x, const auto& y) {
                const int sx = positionStrength(tm, x.second), sy = positionStrength(tm, y.second);
                return sx != sy ? sx > sy : x.first < y.first;
            });
            std::set<int> allowedSlots;
            for (std::size_t r = 0; r < ranked.size() && static_cast<int>(r) < allowed; ++r) allowedSlots.insert(ranked[r].first);
            for (std::size_t i : idx)
                if (keep[i] && !allowedSlots.count(slotOf(cand[i]))) { keep[i] = false; ++rep.controlsLeftOutBusyness; }
        }
        if (!k.density.empty()) {
            const std::size_t at = k.density.size() == 1 ? 0 : static_cast<std::size_t>(std::max(0, bar - startBar));
            const int limit = at < k.density.size() ? k.density[at] : k.density.back();
            std::vector<std::size_t> live;
            for (std::size_t i : idx)
                if (keep[i]) live.push_back(i);
            std::stable_sort(live.begin(), live.end(), [&](std::size_t x, std::size_t y) {
                const int sx = positionStrength(tm, cand[x].start), sy = positionStrength(tm, cand[y].start);
                if (sx != sy) return sx > sy;
                if (cand[x].start != cand[y].start) return cand[x].start < cand[y].start;
                return cand[x].pitch < cand[y].pitch;
            });
            for (std::size_t r = static_cast<std::size_t>(limit); r < live.size(); ++r) {
                keep[live[r]] = false;
                ++rep.controlsLeftOutDensity;
            }
        }
    }
    if (k.polyphony) {
        std::vector<std::size_t> order;
        for (std::size_t i = 0; i < cand.size(); ++i)
            if (keep[i]) order.push_back(i);
        std::stable_sort(order.begin(), order.end(), [&](std::size_t x, std::size_t y) {
            return cand[x].start != cand[y].start ? cand[x].start < cand[y].start : cand[x].pitch < cand[y].pitch;
        });
        std::vector<std::size_t> accepted;
        for (std::size_t i : order) {
            const Note& n = cand[i];
            int sounding = 0;
            for (const auto& o : kept)
                if (o.start <= n.start && o.end() > n.start) ++sounding;
            for (std::size_t j : accepted)
                if (cand[j].start <= n.start && cand[j].end() > n.start) ++sounding;
            if (sounding >= *k.polyphony) { keep[i] = false; ++rep.controlsLeftOutPolyphony; continue; }
            accepted.push_back(i);
        }
    }
    std::vector<Note> out;
    for (std::size_t i = 0; i < cand.size(); ++i)
        if (keep[i]) out.push_back(cand[i]);
    cand = std::move(out);
}

// The lowest and highest pitch for the new notes of a track. MG-3538: low parts stay low. MG-4148: steered notes stay in the
// range by which the proposal is judged (noteRangeInSong), within the usual range of the role where both share an octave.
struct NewNoteRange { int low, high; };
NewNoteRange newNoteRange(const Composition& c, const Track& t, bool steered) {
    const auto& usual = theory::roleRangeInSong(c, t.role, t.program);
    const auto instrument = steered ? theory::noteRangeInSong(c, t.role, t.program) : std::nullopt;
    if (!instrument) return {usual.low, usual.high};
    const int low = std::max(instrument->low, usual.low), high = std::min(instrument->high, usual.high);
    return high - low >= 12 ? NewNoteRange{low, high} : NewNoteRange{instrument->low, instrument->high};
}

}  // namespace

Result<RegenReport> regenerateRegion(Composition& c, const RegenSpec& spec) {
    return regenerateRegion(c, spec, gen::GeneratorRegistry::builtin());
}

Result<RegenReport> regenerateRegion(Composition& c, const RegenSpec& spec, const gen::GeneratorRegistry& reg) {
    using R = Result<RegenReport>;
    if (spec.startBar < 0 || spec.endBar <= spec.startBar) return R::fail("regen.bad_region", "region must satisfy 0 <= start < end");
    if (spec.tracks.empty()) return R::fail("regen.no_tracks", "select at least one track");
    const bool hasRegister = spec.registerLow.has_value() || spec.registerHigh.has_value();
    if ((spec.motif || hasRegister) && !spec.contextAware)  // MG-1062: context-only options
        return R::fail("regen.context_required", "the motif option and a hard register need the context arm");
    if (spec.contextSection && !spec.contextAware)  // MG-2208
        return R::fail("regen.context_required", "a chosen context section needs the context arm");
    if (spec.songMotif && !spec.listen)  // MG-3560
        return R::fail("regen.listen_required", "the song's motif option needs the listening option");
    if (hasRegister && (!spec.registerLow || !spec.registerHigh || *spec.registerLow < 0 || *spec.registerHigh > 127 ||
                        *spec.registerLow > *spec.registerHigh))
        return R::fail("regen.bad_register", "a hard register needs 0 <= low <= high <= 127");
    if (spec.controls)  // MG-1496
        if (auto st = checkInfillControls(*spec.controls, spec.endBar - spec.startBar); !st) return st.error();
    RegenReport rep;
    std::vector<StableId> tracks;  // each one once, in the order of the request
    for (StableId id : spec.tracks)
        if (!contains(tracks, id)) tracks.push_back(id);
    const std::string others = tracks.size() > 1 ? "; leave this track out to regenerate the others" : "";
    for (StableId id : tracks) {
        const Track* t = findTrackC(c, id);
        if (!t) return R::fail("regen.no_track", "unknown track");
        if (t->locked) return R::fail("regen.locked", "track '" + t->name + "' is locked" + others);
    }
    auto prot = protectionOf(c);
    if (!prot) return prot.error();
    for (StableId id : tracks) {
        auto rs = resolveStoredStrategy(*findTrackC(c, id), spec.strategy, reg);
        if (!rs) return rs.error();
        rep.strategies.emplace_back(id, rs.value());
    }
    Tick a = c.timeMap.barToTick(spec.startBar), b = c.timeMap.barToTick(spec.endBar);
    for (StableId id : tracks)
        if (const std::string locks = locksCovering(c, prot.value(), id, a, b); !locks.empty())
            return R::fail("regen.locked", "track '" + findTrackC(c, id)->name + "', bars " + std::to_string(spec.startBar + 1) + "-" + std::to_string(spec.endBar) +
                                               ": all of it is locked by " + locks + "; nothing was regenerated" + others);
    rep.scope.tracks = tracks;
    std::sort(rep.scope.tracks.begin(), rep.scope.tracks.end());
    rep.scope.begin = a;
    rep.scope.end = b;
    ContextWindows windows;  // MG-2208: the chosen section on its side
    if (spec.contextSection) {
        const int n = *spec.contextSection;
        const std::string name = "context section " + std::to_string(n);
        if (n < 1 || n > static_cast<int>(c.sections.size()) || c.sections[static_cast<std::size_t>(n - 1)].bars <= 0)
            return R::fail("regen.context_section", name + " is not a section of this song (it has " + std::to_string(c.sections.size()) + ")");
        const Section& s = c.sections[static_cast<std::size_t>(n - 1)];
        const std::string what = name + " (" + s.label + ", bars " + std::to_string(s.startBar + 1) + "-" + std::to_string(s.startBar + s.bars) + ")";
        const Tick sb = c.timeMap.barToTick(s.startBar), se = c.timeMap.barToTick(s.startBar + s.bars);
        if (se <= a) windows.before = std::make_pair(sb, se);
        else if (sb >= b) windows.after = std::make_pair(sb, se);
        else
            return R::fail("regen.context_section", what + " overlaps the regenerated bars " + std::to_string(spec.startBar + 1) + "-" +
                                                        std::to_string(spec.endBar) + "; choose a section before or after them");
        rep.contextSection = n;
        rep.contextWindowBegin = sb;
        rep.contextWindowEnd = se;
    }
    const gen::Context ctx = gen::contextFromComposition(c, spec.startBar);  // MG-1663: the key of these bars
    RandomStream root(spec.seed);
    Composition next = c;  // FR-005: built on a copy, assigned only after the post-check
    const gen::PadBassGuard guard = gen::padBassGuardFor(&c, spec.guardPadBass, spec.oneNoteRiff);  // MG-1544
    if (spec.guardPadBass) gen::storePadBassGuard(next, guard);
    RegenFormPosition form;  // MG-2719: read only with spec.formAware
    if (spec.formAware) {
        form = regenFormPosition(c, spec.startBar, spec.endBar);
        rep.formSection = form.section;
        rep.formNext = form.next;
        rep.formBoundary = form.reason;
    }
    const OwnedBars bars = ownedBars(c, a, b);  // MG-5404
    for (std::size_t k = 0; k < tracks.size(); ++k) {
        StableId id = tracks[k];
        Track& t = *next.findTrack(id);
        const auto replaceable = [&](const Note& n) { return bars.contains(n) && !n.locked && !prot.value().protects(id, n); };
        RegenTrackReport entry{id, t.name};
        // Amendment 001 (CX014-0085): notes that start before the scope and still sound inside it are kept unchanged; list them.
        // MG-5404: an early first note of the scope is replaced like the others; it is listed when a lock keeps it.
        for (const auto& n : t.notes)
            if (n.start < a && n.end() > a && !replaceable(n)) entry.crossingKept.push_back(n.id);
        std::sort(entry.crossingKept.begin(), entry.crossingKept.end());
        const int removedBefore = rep.notesRemoved, addedBefore = rep.notesAdded, leftOutBefore = rep.leftOutProtected;
        const std::string& strategy = rep.strategies[k].second.id;
        const NewNoteRange inst = newNoteRange(c, t, spec.steering.any());
        int lo = 127, hi = 0;
        for (auto& n : t.notes) { lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); }
        gen::StrategyInput in;
        in.ctx = ctx;
        in.role = t.role;
        in.startBar = spec.startBar;
        in.bars = spec.endBar - spec.startBar;
        in.low = lo <= hi ? std::max(inst.low, lo - 2) : inst.low;
        if (spec.steering.any() && in.low > inst.high) in.low = std::max(inst.low, inst.high - 12);  // MG-4148: all notes there lie above it
        in.high = lo <= hi ? std::min(inst.high, std::max(hi + 2, in.low + 12)) : inst.high;
        if (t.role == TrackRole::Drums || t.role == TrackRole::Percussion) { in.low = 27; in.high = 87; }
        if (spec.formAware) in.form = form.cue;  // MG-2719: the position-in-form cue (no cadence cue)
        auto fresh = reg.run(strategy, in, root.substream("regen:" + std::to_string(id)));
        if (!fresh) return fresh.error();
        std::vector<Note> kept, replaced;
        for (const auto& n : t.notes) {
            if (replaceable(n)) { ++rep.notesRemoved; replaced.push_back(n); continue; }
            kept.push_back(n);
        }
        std::vector<Note> candidates;
        for (auto n : fresh.value()) {
            if (n.start < a || n.start >= b) continue;
            Note probe = n;
            probe.duration = std::min(n.duration, b - n.start);
            if (prot.value().protects(id, probe)) { ++rep.leftOutProtected; continue; }
            candidates.push_back(n);
        }
        if (spec.contextAware) {  // MG-1061: the context step on the basic fresh notes, then the same protection
            const RegionContext region = buildRegionContext(c, rep.scope, id, windows);
            const int ctxLow = hasRegister ? std::max(in.low, *spec.registerLow) : in.low;
            const int ctxHigh = hasRegister ? std::min(in.high, *spec.registerHigh) : in.high;
            const ContextApplication app = applyContext(candidates, region, ctxLow, ctxHigh, kept);
            rep.delayed += app.delayed;
            rep.dropped += app.dropped;
            rep.targetSkipped += app.targetSkipped;
            if (app.unavailable) rep.contextUnavailable = true;
            else rep.contextApplied = true;
            if (spec.motif || hasRegister) {  // MG-1062: motif step and hard register (refusal leaves `c` unchanged)
                MotifRequest mreq;
                mreq.motif = spec.motif;
                mreq.registerLow = spec.registerLow;
                mreq.registerHigh = spec.registerHigh;
                auto mo = applyMotifAndRegister(candidates, motifHook(c, region), region, mreq, c.timeMap);
                if (!mo) return mo.error();
                rep.motifPlaced += mo.value().placed;
                if (!mo.value().unavailable.empty()) rep.motifUnavailable = mo.value().unavailable;
                if (mo.value().octaveShift != 0) rep.motifOctaveShift = mo.value().octaveShift;
                rep.registerFolded += mo.value().folded;
                rep.leftOutRegister += mo.value().leftOut;
                rep.finalBeatRetargeted += mo.value().retargeted;
            }
        }
        const bool pitched = t.role != TrackRole::Drums && t.role != TrackRole::Percussion;
        if (spec.listen && pitched) {  // MG-3560: the song's motif, then fit the other tracks (motif notes already fit)
            auto listened = listenedTracks(c, id);  // the tracks made in this request are not listened to
            std::erase_if(listened, [&](const Track* o) { return contains(tracks, o->id); });
            std::vector<bool> motifMask;
            if (spec.songMotif) {
                const auto placed = placeSongMotif(candidates, motifMask, songMotif(c, id), c, a, b, in.low, in.high, listened);
                rep.songMotifPlaced += placed.placed;
                rep.songMotifLeftOut += placed.leftOut;
            }
            const auto fit = fitToOtherTracks(candidates, listened, in.low, in.high, motifMask);
            rep.listenMoved += fit.moved;
            rep.listenLeftOut += fit.leftOut;
            std::stable_sort(candidates.begin(), candidates.end(), [](const Note& x, const Note& y) { return x.start < y.start; });
        }
        if (spec.steering.any()) {  // MG-2582: count only the notes that fit beside the kept ones
            candidates = resolveFreshNotes(kept, std::move(candidates), a, b, rep);
            applySteering(candidates, replaced, spec.steering, {&c, pitched, a, b, inst.low, inst.high, kept});
        }
        if (spec.formAware) {  // MG-2719: the MG-766 step on the fresh notes when the span ends on a named boundary
            std::stable_sort(candidates.begin(), candidates.end(), [](const Note& x, const Note& y) { return std::tie(x.start, x.pitch) < std::tie(y.start, y.pitch); });
            shapeRegenBoundary(candidates, form, ctx, a, b, t.role, in.low, in.high);
        }
        if (spec.contextAware || spec.listen || spec.steering.any() || spec.formAware) {  // the same protection after the steps that move notes
            std::erase_if(candidates, [&](const Note& n) {
                Note probe = n;
                probe.duration = std::min(n.duration, b - n.start);
                if (!prot.value().protects(id, probe)) return false;
                ++rep.leftOutProtected;
                return true;
            });
        }
        if (spec.controls)  // MG-1496: range, busyness, density, polyphony on the fresh notes
            applyInfillControls(candidates, kept, *spec.controls, pitched, c.timeMap, spec.startBar, rep);
        fitBesideKept(candidates, kept, bars);  // MG-5404
        std::vector<Note> written = resolveFreshNotes(kept, std::move(candidates), a, b, rep);
        std::vector<gen::PadBassRepair> repairs;
        if (guard.covers(t.role)) {  // MG-1544: the last step that may change a pitch; the kept notes are read, never changed
            int low = in.low, high = in.high;
            if (hasRegister) { low = std::max(low, *spec.registerLow); high = std::min(high, *spec.registerHigh); }
            if (spec.controls && spec.controls->low && spec.controls->high) { low = std::max(low, *spec.controls->low); high = std::min(high, *spec.controls->high); }
            written = gen::guardPadBassTrack(std::move(written), kept, ctx, {t.name, t.role, low, high, {{"region", strategy, in.startBar, in.bars}}}, reg, repairs);
        }
        for (auto n : written) {
            n.id = next.allocateId();
            kept.push_back(n);
            ++rep.notesAdded;
        }
        t.notes = std::move(kept);
        t.sortEvents();
        entry.removed = rep.notesRemoved - removedBefore;
        entry.added = rep.notesAdded - addedBefore;
        entry.leftOutForLocks = rep.leftOutProtected - leftOutBefore;
        const std::string where = t.name + " bars " + std::to_string(spec.startBar + 1) + "-" + std::to_string(spec.endBar);  // from 1, as a person counts
        rep.log.push_back((entry.changed() ? "regenerated " + where + " with " + rep.strategies[k].second.text()
                                           : "unchanged " + where + ": no note was removed or written") +
                          (entry.leftOutForLocks > 0 ? "; " + std::to_string(entry.leftOutForLocks) + " new notes were left out because of locks" : ""));
        if (spec.formAware) rep.log.back() += "; " + regenFormText(form);  // MG-2719: the report keeps one line for each track
        for (auto& repair : repairs) {
            rep.log.back() += "; " + gen::padBassRepairText(repair);  // the report holds one line for each track
            rep.padBassRepairs.push_back(std::move(repair));
        }
        // MG-2232: the bars in which this engine could write, with a locked bar between them left out.
        if (entry.added > 0 || entry.removed > 0)
            for (int bar = spec.startBar; bar < spec.endBar; ++bar)
                if (locksCovering(c, prot.value(), id, c.timeMap.barToTick(bar), c.timeMap.barToTick(bar + 1)).empty()) noteEngineBars(next, id, bar + 1, bar + 1, strategy);
        rep.tracks.push_back(std::move(entry));
    }
    if (auto st = checkScopedResult(c, next, rep.scope); !st) return st.error();
    if (auto st = checkRegenReport(c, next, rep); !st) return st.error();  // MG-3472
    rep.eventHash = canonicalEventHash(next, rep.scope.tracks);
    // Commit into the caller's track storage so pointers and references to its tracks stay valid (as before MG-1059).
    std::vector<Track> storage = std::move(c.tracks);
    for (std::size_t i = 0; i < storage.size(); ++i) storage[i] = std::move(next.tracks[i]);
    next.tracks = std::move(storage);
    c = std::move(next);
    return rep;
}

Result<ScopedProposal> makeScopedProposal(const Composition& base, std::string baseToken, Composition result,
                                          RegenScope scope, std::vector<StableId> extraProtected, int earlyNotes) {
    if (auto st = checkScopedResult(base, result, scope, extraProtected, earlyNotes); !st) return st.error();
    ScopedProposal p;
    p.earlyNotes = earlyNotes;
    p.baseToken = std::move(baseToken);
    p.base = base;
    p.report.scope = scope;
    p.report.eventHash = canonicalEventHash(result, scope.tracks);
    p.scope = std::move(scope);
    p.result = std::move(result);
    p.extraProtected = std::move(extraProtected);
    return p;
}

Result<ScopedProposal> proposeRegeneration(const Composition& base, std::string baseToken, const RegenSpec& spec) {
    Composition work = base;
    auto rep = regenerateRegion(work, spec);
    if (!rep) return rep.error();
    ScopedProposal p;
    p.baseToken = std::move(baseToken);
    p.base = base;
    p.scope = rep.value().scope;
    p.report = std::move(rep.value());
    p.result = std::move(work);
    p.earlyNotes = kEarlyNotesRule;
    return p;
}

std::size_t inScopeDifference(const ScopedProposal& a, const ScopedProposal& b) {
    if (!(a.scope == b.scope) || canonicalEventHash(a.base) != canonicalEventHash(b.base)) return 0;
    auto rows = [&](const ScopedProposal& p) {
        std::vector<std::array<long long, 5>> r;
        const OwnedBars bars = ownedBars(p.base, p.scope.begin, p.scope.end, p.earlyNotes);
        for (const auto& t : p.result.tracks) {
            if (!contains(p.scope.tracks, t.id)) continue;
            for (const auto& n : t.notes)
                if (bars.contains(n))
                    r.push_back({static_cast<long long>(t.id), static_cast<long long>(n.start), static_cast<long long>(n.duration), n.pitch, n.velocity});
        }
        std::sort(r.begin(), r.end());
        return r;
    };
    auto x = rows(a), y = rows(b);
    std::vector<std::array<long long, 5>> d;
    std::set_symmetric_difference(x.begin(), x.end(), y.begin(), y.end(), std::back_inserter(d));
    return d.size();
}

// ---------------- MG-1060 proposal set ----------------

const char* proposalStateName(ProposalState s) {
    switch (s) {
        case ProposalState::Pending: return "pending";
        case ProposalState::Rejected: return "rejected";
        case ProposalState::Accepted: return "accepted";
        case ProposalState::Stale: return "stale";
    }
    return "pending";
}

ProposalId ProposalSet::add(ScopedProposal proposal, std::uint64_t seed) {
    members_.push_back(Member{std::move(proposal), seed, ProposalState::Pending});
    return static_cast<ProposalId>(members_.size());
}

const ScopedProposal* ProposalSet::get(ProposalId id) const {
    return id >= 1 && id <= members_.size() ? &members_[id - 1].proposal : nullptr;
}

std::optional<ProposalState> ProposalSet::state(ProposalId id) const {
    if (id < 1 || id > members_.size()) return std::nullopt;
    return members_[id - 1].state;
}

std::optional<std::uint64_t> ProposalSet::seed(ProposalId id) const {
    if (id < 1 || id > members_.size()) return std::nullopt;
    return members_[id - 1].seed;
}

Status ProposalSet::reject(ProposalId id) {
    if (id < 1 || id > members_.size()) return Status::fail("regen.proposal_unknown", "no proposal " + std::to_string(id));
    auto& m = members_[id - 1];
    if (m.state != ProposalState::Pending)
        return Status::fail("regen.proposal_state", "proposal " + std::to_string(id) + " is " + proposalStateName(m.state) + ", not pending");
    m.state = ProposalState::Rejected;
    return okStatus();
}

std::size_t ProposalSet::rejectAll() {
    std::size_t n = 0;
    for (auto& m : members_)
        if (m.state == ProposalState::Pending) { m.state = ProposalState::Rejected; ++n; }
    return n;
}

Status ProposalSet::markAccepted(ProposalId id) {
    if (id < 1 || id > members_.size()) return Status::fail("regen.proposal_unknown", "no proposal " + std::to_string(id));
    if (members_[id - 1].state != ProposalState::Pending)
        return Status::fail("regen.proposal_state", "proposal " + std::to_string(id) + " is " + proposalStateName(members_[id - 1].state) + ", not pending");
    for (auto& m : members_)
        if (m.state == ProposalState::Pending) m.state = ProposalState::Stale;
    members_[id - 1].state = ProposalState::Accepted;
    return okStatus();
}

}  // namespace mg::edit
