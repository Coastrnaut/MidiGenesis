// MG-1559 (backlog.cap_0192.ac06_time_and_edit_locks): time locks and edit locks on piano roll regions.
// Every edit goes through the piano roll's Qt-free edit path (roll::applyEdit) and is judged by the shared lock check
// (orch::lockViolations, the rule of every versioned path and of the Song Workspace Service); refusals are worded by
// describeLockViolations. The edit path asks that check itself (pianoroll.region_locked) and leaves the song alone.
// Time lock: moves (inside, out of and into the range), resizes, additions and deletions are refused, velocity and
// pitch changes accepted. Edit lock: the reverse (moves and resizes accepted, also out of and into
// the range; velocity, pitch, articulation, additions and deletions refused). Each refusal names the lock id, its kind
// and its reason. Full locks keep their stored form (no "aspect" key) and wording; bad kinds are refused.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/arrange/region_locks.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/pianoroll/edit.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;

namespace {

constexpr Tick B = 1920;  // 4/4, 480 ppq

struct Fixture {
    Composition song;
    StableId lead = 0, bass = 0;
    StableId inside = 0, inside2 = 0, outside = 0, bassInside = 0;
};

// Lead and bass, one note per bar on bars 1..8; the lock covers bars 1-2 of the lead only.
Fixture fixture(const std::string& aspect) {
    Fixture f;
    Composition& c = f.song;
    for (int t = 0; t < 2; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = t == 0 ? "lead" : "bass";
        tr.channel = t;
        for (int bar = 0; bar < 8; ++bar) {
            Note n;
            n.id = c.allocateId();
            n.start = bar * B;
            n.duration = 960;
            n.pitch = (t == 0 ? 60 : 36) + bar;
            n.velocity = 80;
            tr.notes.push_back(n);
        }
        c.tracks.push_back(tr);
    }
    f.lead = c.tracks[0].id;
    f.bass = c.tracks[1].id;
    f.inside = c.tracks[0].notes[0].id;
    f.inside2 = c.tracks[0].notes[1].id;
    f.outside = c.tracks[0].notes[5].id;
    f.bassInside = c.tracks[1].notes[0].id;
    RegionLock l;
    l.id = "rl1";
    l.start = 0;
    l.end = 2 * B;
    l.tracks = {f.lead};
    l.kinds = aspect == "all" ? std::uint8_t(kRegionAllKinds) : std::uint8_t(kRegionNotes);
    l.reason = "approved take";
    l.aspect = aspect;
    if (!setRegionLocks(c, {l}).ok()) std::fprintf(stderr, "fixture lock refused\n");
    return f;
}

roll::EditScope scopeOf(StableId track) {
    roll::EditScope s;
    s.tracks = {track};
    return s;
}

// Applies `e` in the roll's edit path; returns its refusal, which names the locks ("" = accepted, also by the shared check).
std::string judge(const Fixture& f, roll::NoteEdit e, StableId track) {
    const roll::EditScope s = scopeOf(track);
    e.scopeToken = s.token();
    Composition after = f.song;
    if (auto st = roll::applyEdit(after, e, s); !st.ok()) {
        if (toJson(after).dump() != toJson(f.song).dump()) return "EDIT FAILED: refused, but the song changed";
        return st.error().code == "pianoroll.region_locked" ? st.error().message : "EDIT FAILED: " + st.error().code;
    }
    const auto v = orch::lockViolations(f.song, after);
    return v.empty() ? std::string() : describeLockViolations(f.song, v);
}

roll::NoteEdit move(StableId note, StableId track, Tick dt, int dp = 0) {
    roll::NoteEdit e;
    e.kind = roll::EditKind::Move;
    e.targets = {{note, track}};
    e.deltaTick = dt;
    e.deltaPitch = dp;
    return e;
}
roll::NoteEdit resize(StableId note, StableId track, Tick dd) {
    roll::NoteEdit e;
    e.kind = roll::EditKind::Resize;
    e.targets = {{note, track}};
    e.deltaDuration = dd;
    return e;
}
roll::NoteEdit velocity(StableId note, StableId track, int v) {
    roll::NoteEdit e;
    e.kind = roll::EditKind::VelocityValues;
    e.targets = {{note, track}};
    e.velocities = {{note, v}};
    return e;
}
roll::NoteEdit remove(StableId note, StableId track) {
    roll::NoteEdit e;
    e.kind = roll::EditKind::Delete;
    e.targets = {{note, track}};
    return e;
}
roll::NoteEdit create(StableId track, Tick at) {
    roll::NoteEdit e;
    e.kind = roll::EditKind::Create;
    e.creations = {{track, at, 240, 72, 90}};
    return e;
}
roll::NoteEdit articulate(StableId note, StableId track) {
    roll::NoteEdit e;
    e.kind = roll::EditKind::ArticulationSet;
    e.targets = {{note, track}};
    e.articulation = Articulation::Staccato;
    return e;
}

bool refused(const std::string& r, const std::string& kind) {
    const std::string want = kind.empty() ? "region:rl1 (reason: approved take)" : "region:rl1 (" + kind + "; reason: approved take)";
    if (r.find(want) == std::string::npos) {
        std::fprintf(stderr, "  expected a refusal naming '%s', got '%s'\n", want.c_str(), r.c_str());
        return false;
    }
    return true;
}
bool accepted(const std::string& r) {
    if (!r.empty()) std::fprintf(stderr, "  expected acceptance, got '%s'\n", r.c_str());
    return r.empty();
}

int checkTimeLock() {
    const Fixture f = fixture("time");
    const std::string k = "time lock";
    CHECK(accepted(judge(f, velocity(f.inside, f.lead, 110), f.lead)));         // velocity inside: accepted
    CHECK(accepted(judge(f, move(f.inside, f.lead, 0, 2), f.lead)));            // pitch only: accepted
    CHECK(accepted(judge(f, articulate(f.inside, f.lead), f.lead)));            // other attributes: accepted
    CHECK(refused(judge(f, move(f.inside, f.lead, 120), f.lead), k));           // move within the region
    CHECK(refused(judge(f, move(f.inside, f.lead, 4 * B), f.lead), k));         // AC-7: move out of the region
    CHECK(refused(judge(f, move(f.outside, f.lead, -5 * B), f.lead), k));       // move into the region
    CHECK(refused(judge(f, resize(f.inside2, f.lead, 240), f.lead), k));        // length
    CHECK(refused(judge(f, remove(f.inside, f.lead), f.lead), k));              // deletion
    CHECK(refused(judge(f, create(f.lead, B / 2), f.lead), k));                 // addition
    CHECK(accepted(judge(f, move(f.outside, f.lead, B), f.lead)));              // outside the range
    CHECK(accepted(judge(f, move(f.bassInside, f.bass, 120), f.bass)));         // track not covered
    return 0;
}

int checkEditLock() {
    const Fixture f = fixture("edit");
    const std::string k = "edit lock";
    CHECK(accepted(judge(f, move(f.inside, f.lead, 120), f.lead)));            // move within: accepted
    CHECK(accepted(judge(f, move(f.inside, f.lead, 4 * B), f.lead)));          // move out: accepted
    CHECK(accepted(judge(f, move(f.outside, f.lead, -5 * B), f.lead)));        // move in: accepted
    CHECK(accepted(judge(f, resize(f.inside2, f.lead, 240), f.lead)));         // length: accepted
    CHECK(refused(judge(f, velocity(f.inside, f.lead, 110), f.lead), k));       // velocity: refused
    CHECK(refused(judge(f, move(f.inside, f.lead, 0, 2), f.lead), k));          // pitch: refused
    CHECK(refused(judge(f, move(f.inside, f.lead, 4 * B, 1), f.lead), k));      // moved out with a new pitch
    CHECK(refused(judge(f, articulate(f.inside, f.lead), f.lead), k));          // articulation
    CHECK(refused(judge(f, remove(f.inside, f.lead), f.lead), k));              // deletion
    CHECK(refused(judge(f, create(f.lead, B / 2), f.lead), k));                 // addition
    CHECK(accepted(judge(f, velocity(f.outside, f.lead, 30), f.lead)));         // outside the range
    CHECK(accepted(judge(f, velocity(f.bassInside, f.bass, 30), f.bass)));      // track not covered
    return 0;
}

int checkFullLockUnchanged() {
    const Fixture f = fixture("all");
    CHECK(refused(judge(f, velocity(f.inside, f.lead, 110), f.lead), ""));      // MG-443 wording, no kind
    CHECK(refused(judge(f, move(f.inside, f.lead, 120), f.lead), ""));
    const std::string stored = f.song.metadata.at(kRegionLocksKey);
    CHECK(stored.find("aspect") == std::string::npos);                          // seven-field MG-443 form
    auto back = regionLocksOf(f.song);
    CHECK(back.ok() && back->size() == 1 && back->front().aspect == "all");
    const Fixture t = fixture("time");
    CHECK(t.song.metadata.at(kRegionLocksKey).find("\"aspect\":\"time\"") != std::string::npos);
    auto tb = regionLocksOf(t.song);
    CHECK(tb.ok() && tb->front().aspect == "time" && regionAspectText(tb->front()) == "time lock");
    return 0;
}

int checkValidation() {
    RegionLock l;
    l.id = "rl1";
    l.start = 0;
    l.end = B;
    l.reason = "r";
    l.aspect = "time";  // kinds default: all kinds
    CHECK(validateRegionLock(l).error().code == "region.bad_aspect");
    l.kinds = kRegionNotes;
    CHECK(validateRegionLock(l).ok());
    l.aspect = "pitch";
    CHECK(validateRegionLock(l).error().code == "region.bad_aspect");
    // A stored full lock must not carry "aspect": "all" (one canonical form); unknown aspect values are malformed.
    Composition c;
    c.metadata[kRegionLocksKey] =
        R"([{"aspect":"all","end":1920,"id":"rl1","kinds":["notes"],"reason":"r","scope":"range","start":0,"tracks":[]}])";
    CHECK(regionLocksOf(c).error().code == "region.malformed");
    // The person's request (panel/arrange): a time lock on chords is refused; on a bar range it protects notes only.
    Composition s = fixture("all").song;
    s.metadata.erase(kRegionLocksKey);
    arrange::RegionLockRequest r;
    r.scope = arrange::RegionScope::Chord;
    r.startBar = 0;
    r.endBar = 2;
    r.reason = "groove";
    r.aspect = "time";
    CHECK(arrange::regionLockFor(s, r).error().code == "region.bad_aspect");
    r.scope = arrange::RegionScope::Range;
    auto made = arrange::regionLockFor(s, r);
    CHECK(made.ok() && made->kinds == kRegionNotes && made->aspect == "time");
    CHECK(arrange::regionLockText(s, made.value()).find("time lock: protects note start and length") != std::string::npos);
    return 0;
}

}  // namespace

MG_TEST_MAIN(region_lock_aspects_check) {
    if (checkTimeLock() || checkEditLock() || checkFullLockUnchanged() || checkValidation()) return 1;
    std::puts("region_lock_aspects_check: OK");
    return 0;
}
