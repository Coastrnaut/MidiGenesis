// MG-1636 backlog.cap_0229.ac01_overdub_latency_compensated (CAP-0229 AC1; fail text "overdub notes land late by the
// latency, or need several undos"). Qt-free; links only mg_core. Parts:
//   1. US1: four notes that arrive 40 ms after each click at 120 BPM land on the beats with a recording offset of 40 ms;
//      with offset 0 they are late by 40 ms and equal today's placement; -1 and 501 ms are refused (record.offset_range);
//      a note earlier than the offset starts at the take origin; after a count-in (MG-1573 Drop) the offset moves the kept
//      notes exactly as without one.
//   2. US2 (classic song, no workspace): replace over bar 2 removes exactly the notes that start in bar 2, keeps a note
//      sounding into it, leaves the other track unchanged and reports added and removed; overdub equals applyTake;
//      a locked note in the span, a locked track and a region lock over bar 2 are refused with edit.locked, nothing
//      changed; a replace whose span holds no note removes 0.
//   3. US2 (workspace song): the replace keep is one version and one undo step; one undo gives the song before the take.
#include "mg_test_main.h"
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/midi/recording.h"
#include "midigenesis/workspace/document_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::midi;
using recording::CapturedNote;
using recording::TakeMode;

namespace {
constexpr Tick kBar = 1920;  // 4/4 at 480 ticks per beat; 120 BPM: one beat = 500 ms

Composition song() {
    Composition c;
    c.title = "overdub";
    c.timeMap.setTempo(0, 120);
    Track t;
    t.id = c.allocateId();
    t.name = "Keys";
    t.notes.push_back({c.allocateId(), 0, 2400, 48, 80});      // bar 1, sounds into bar 2: kept by replace
    t.notes.push_back({c.allocateId(), kBar, 480, 50, 80});    // bar 2: replaced
    t.notes.push_back({c.allocateId(), kBar + 960, 480, 52, 80});  // bar 2: replaced
    t.notes.push_back({c.allocateId(), 2 * kBar, 480, 55, 80});    // bar 3: kept
    c.tracks.push_back(t);
    Track other;
    other.id = c.allocateId();
    other.name = "Other";
    other.notes.push_back({c.allocateId(), kBar, 960, 60, 90});
    c.tracks.push_back(other);
    return c;
}

// Four notes that arrive 40 ms after each click of bar 2, 200 ms long.
std::vector<CapturedNote> lateTake() {
    std::vector<CapturedNote> v;
    for (int k = 0; k < 4; ++k) v.push_back({62 + k, 90, 0, 40 + 500 * k, 240 + 500 * k});
    return v;
}

bool sameNotes(const Track& a, const Track& b) { return a.notes == b.notes; }

int part1() {
    const Composition c = song();
    const auto take = lateTake();
    auto on = recording::compensate(take, 40);
    CHECK(on.ok());
    const auto placed = recording::takeToNotes(on.value(), c.timeMap, kBar);
    CHECK(placed.size() == 4);
    for (int k = 0; k < 4; ++k) CHECK(std::llabs(placed[k].start - (kBar + 480 * k)) <= 1);  // SC-001: on the beat
    // Offset 0: equal take, placed exactly as before this feature, late by 40 ms (38.4 ticks).
    auto zero = recording::compensate(take, 0);
    CHECK(zero.ok() && zero.value() == take);
    const auto before = recording::takeToNotes(take, c.timeMap, kBar);
    const auto late = recording::takeToNotes(zero.value(), c.timeMap, kBar);
    CHECK(late == before);  // SC-004 / FR-003
    for (int k = 0; k < 4; ++k) CHECK(std::llabs(late[k].start - (kBar + 480 * k) - 38) <= 1);
    // Out of range is refused, never clamped.
    for (int bad : {-1, 501}) {
        auto r = recording::compensate(take, bad);
        CHECK(!r.ok() && r.error().code == "record.offset_range");
    }
    CHECK(recording::compensate(take, 500).ok());
    // A note earlier than the offset starts at the take origin; its length stays at least 1 ms.
    auto early = recording::compensate({{60, 90, 0, 10, 30}}, 40);
    CHECK(early.ok() && early.value()[0].onMs == 0 && early.value()[0].offMs == 1);
    // Count-in (MG-1573 Drop): the note begun before the origin is dropped from the raw times; the offset then moves the
    // kept note exactly as without a count-in.
    recording::TakeCapture cap;
    cap.start(10'000, recording::BeforeOrigin::Drop);
    cap.feed(*live::decodeShort(live::packShort(0x90, 59, 90), 9'990));
    cap.feed(*live::decodeShort(live::packShort(0x80, 59, 0), 10'100));
    cap.feed(*live::decodeShort(live::packShort(0x90, 62, 90), 10'040));
    cap.feed(*live::decodeShort(live::packShort(0x80, 62, 0), 10'240));
    const auto counted = cap.finish(10'500);
    CHECK(counted.size() == 1 && counted[0].pitch == 62 && counted[0].onMs == 40);
    auto countedOn = recording::compensate(counted, 40);
    auto plainOn = recording::compensate({take[0]}, 40);
    CHECK(countedOn.ok() && plainOn.ok() && countedOn.value() == plainOn.value());
    std::printf("part 1: 4 of 4 notes on the beat with 40 ms, 4 of 4 late by 40 ms with 0\n");
    return 0;
}

int part2() {
    const auto take = recording::takeToNotes(recording::compensate(lateTake(), 40).take(), song().timeMap, kBar);
    // Replace over bar 2.
    Composition c = song();
    const StableId keys = c.tracks[0].id;
    auto kept = recording::applyTakeMode(c, keys, take, TakeMode::Replace, kBar, 2 * kBar);
    CHECK(kept.ok() && kept.value().added == 4 && kept.value().removed == 2);
    const Composition before = song();
    CHECK(sameNotes(c.tracks[1], before.tracks[1]));  // SC-003: the other track is unchanged
    CHECK(c.tracks[0].notes.size() == 6);
    int outside = 0;
    for (const Note& n : c.tracks[0].notes) {
        if (n.id == before.tracks[0].notes[0].id) { CHECK(n == before.tracks[0].notes[0]); ++outside; }
        if (n.id == before.tracks[0].notes[3].id) { CHECK(n == before.tracks[0].notes[3]); ++outside; }
        CHECK(n.id != before.tracks[0].notes[1].id && n.id != before.tracks[0].notes[2].id);
    }
    CHECK(outside == 2);
    // Overdub: every existing note stays; the same song as applyTake.
    Composition over = song(), plain = song();
    auto added = recording::applyTakeMode(over, keys, take, TakeMode::Overdub, kBar, 2 * kBar);
    CHECK(added.ok() && added.value().added == 4 && added.value().removed == 0);
    CHECK(recording::applyTake(plain, keys, take).ok());
    CHECK(over.tracks[0].notes == plain.tracks[0].notes && over.tracks[1].notes == plain.tracks[1].notes);
    // A replace whose span holds no note: removed 0, still one mutation.
    Composition empty = song();
    const auto far = recording::takeToNotes(recording::compensate(lateTake(), 40).take(), song().timeMap, 4 * kBar);
    auto none = recording::applyTakeMode(empty, keys, far, TakeMode::Replace, 4 * kBar, 5 * kBar);
    CHECK(none.ok() && none.value().removed == 0 && empty.tracks[0].notes.size() == 8);
    // Refusals leave the song unchanged.
    const auto refusedUnchanged = [&](Composition& s, TakeMode mode) {
        const Composition copy = s;
        auto r = recording::applyTakeMode(s, keys, take, mode, kBar, 2 * kBar);
        return !r.ok() && r.error().code == "edit.locked" && s.tracks[0].notes == copy.tracks[0].notes &&
               s.tracks[1].notes == copy.tracks[1].notes && s.metadata == copy.metadata;
    };
    Composition lockedNote = song();
    lockedNote.tracks[0].notes[1].locked = true;
    CHECK(refusedUnchanged(lockedNote, TakeMode::Replace));
    Composition lockedTrack = song();
    lockedTrack.tracks[0].locked = true;
    CHECK(refusedUnchanged(lockedTrack, TakeMode::Overdub));
    Composition region = song();  // classic song (no workspace): the check is made on the take itself
    RegionLock lock;
    lock.id = "rl1";
    lock.start = kBar;
    lock.end = 2 * kBar;
    lock.reason = "the chorus hook";
    CHECK(setRegionLocks(region, {lock}).ok());
    CHECK(refusedUnchanged(region, TakeMode::Replace));
    CHECK(refusedUnchanged(region, TakeMode::Overdub));
    // Other refusals.
    Composition s = song();
    auto span = recording::applyTakeMode(s, keys, take, TakeMode::Replace, 2 * kBar, kBar);
    CHECK(!span.ok() && span.error().code == "record.span");
    auto emptyTake = recording::applyTakeMode(s, keys, {}, TakeMode::Overdub, kBar, 2 * kBar);
    CHECK(!emptyTake.ok() && emptyTake.error().code == "record.empty");
    auto gone = recording::applyTakeMode(s, 999999, take, TakeMode::Overdub, kBar, 2 * kBar);
    CHECK(!gone.ok() && gone.error().code == "record.no_track");
    std::printf("part 2: replace removed 2 and added 4, overdub added 4, 4 locked refusals unchanged\n");
    return 0;
}

int part3() {
    ws::MemoryWorkspaceStore store;
    auto created = ws::WorkspaceService::create(store, "Overdub");
    CHECK(created.ok());
    auto& service = created.value();
    auto person = ws::DocumentBridge::attach(service).take();
    CHECK(person.edit(song(), "seed").ok());
    const auto seeded = service.snapshot("main").take();
    const std::size_t depth = service.undoState("main").take().undoDepth;
    const std::size_t versions = service.history("main", 1000).take().size();
    Composition next = seeded.envelope.score;
    const auto take = recording::takeToNotes(recording::compensate(lateTake(), 40).take(), next.timeMap, kBar);
    auto kept = recording::applyTakeMode(next, next.tracks[0].id, take, TakeMode::Replace, kBar, 2 * kBar);
    CHECK(kept.ok());
    CHECK(person.edit(next, "keep take (replace)").ok());
    CHECK(service.undoState("main").take().undoDepth == depth + 1);  // SC-002: one change
    CHECK(service.history("main", 1000).take().size() == versions + 1);
    CHECK(person.undo().ok());
    const auto undone = service.snapshot("main").take();
    CHECK(undone.revision.scoreHash == seeded.revision.scoreHash);
    CHECK(edit::canonicalEventHash(undone.envelope.score) == edit::canonicalEventHash(seeded.envelope.score));
    CHECK(undone.envelope.score.tracks[0].notes == seeded.envelope.score.tracks[0].notes);
    std::printf("part 3: one version, one undo step, one undo restores the track\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN(overdub_latency_check) {
    if (part1() || part2() || part3()) return 1;
    std::printf("overdub_latency_check: OK\n");
    return 0;
}
