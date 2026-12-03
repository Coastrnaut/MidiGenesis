// Qt-free MIDI recording check (MG-522): take capture, placement on the tempo map, quantize preview oracle and the
// additive, lock-checked applyTake. Links only mg_core and runs in every preset.
#include "mg_test_main.h"
#include <cstdio>
#include <cstdlib>
#include <string>

#include "midigenesis/midi/recording.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::midi;

namespace {
live::ShortMessage on(int pitch, int vel, std::int64_t ms, int ch = 0) { return *live::decodeShort(live::packShort(0x90 | ch, pitch, vel), ms); }
live::ShortMessage off(int pitch, std::int64_t ms, int ch = 0) { return *live::decodeShort(live::packShort(0x80 | ch, pitch, 0), ms); }
Composition song() {
    Composition c;
    c.timeMap.setTempo(0, 120);
    Track t;
    t.id = c.allocateId();
    t.name = "Piano";
    t.notes.push_back({c.allocateId(), 0, 480, 48, 80});
    Note locked{c.allocateId(), 480, 480, 50, 80};
    locked.locked = true;
    t.notes.push_back(locked);
    t.notes.push_back({c.allocateId(), 960, 480, 52, 80});
    c.tracks.push_back(t);
    Track other = t;
    other.id = c.allocateId();
    other.name = "Other";
    for (auto& n : other.notes) n.id = c.allocateId();
    c.tracks.push_back(other);
    return c;
}
}  // namespace

MG_TEST_MAIN(midi_recording_core_check) {
    // Capture: origin 10'000 ms; a stray note-off from before the take is ignored; a held note closes at stop.
    recording::TakeCapture cap;
    cap.start(10'000);
    cap.feed(off(40, 10'010));
    cap.feed(on(60, 100, 10'000));
    cap.feed(on(64, 90, 10'500));
    cap.feed(off(60, 10'400));
    cap.feed(on(67, 80, 11'000));
    cap.feed(off(64, 10'900));
    CHECK(cap.openNotes() == 1);
    auto take = cap.finish(11'250);
    CHECK(!cap.active());
    CHECK(take.size() == 3);
    CHECK(take[0].pitch == 60 && take[0].onMs == 0 && take[0].offMs == 400 && take[0].velocity == 100);
    CHECK(take[1].pitch == 64 && take[1].onMs == 500 && take[1].offMs == 900);
    CHECK(take[2].pitch == 67 && take[2].onMs == 1000 && take[2].offMs == 1250);  // closed at stop
    // Messages before the origin count as at the origin; feeding after finish is ignored.
    cap.feed(on(70, 90, 20'000));
    CHECK(cap.openNotes() == 0);

    // Placement at 120 BPM (480 ppq): 500 ms = 480 ticks.
    TimeMap map(480);
    map.setTempo(0, 120);
    auto notes = recording::takeToNotes(take, map, 0);
    CHECK(notes.size() == 3);
    CHECK(notes[0].start == 0 && notes[0].duration == 384);
    CHECK(notes[1].start == 480 && notes[1].duration == 384);
    CHECK(notes[2].start == 960 && notes[2].duration == 240);
    // From a start tick of one bar (1920): everything shifts by 1920.
    auto later = recording::takeToNotes(take, map, 1920);
    CHECK(later[1].start == 2400);
    // Across a tempo change (120 -> 60 at tick 960): 1000 ms -> 960, 1500 ms -> 960 + 240 (within 1 tick, SC-004).
    TimeMap slow(480);
    slow.setTempo(0, 120);
    slow.setTempo(960, 60);
    auto across = recording::takeToNotes({{60, 90, 0, 1000, 1500}}, slow, 0);
    CHECK(std::llabs(across[0].start - 960) <= 1);
    CHECK(std::llabs(across[0].start + across[0].duration - 1200) <= 1);

    // Quantize preview oracle (grid 240): 10/470/1000 -> 0/480/960 at 100%, 5/475/980 at 50%; input untouched.
    std::vector<Note> raw{{0, 10, 100, 60, 90}, {0, 470, 100, 62, 90}, {0, 1000, 100, 64, 90}};
    const auto rawCopy = raw;
    auto q100 = recording::quantizePreview(raw, 240, 100);
    CHECK(q100[0].start == 0 && q100[1].start == 480 && q100[2].start == 960);
    auto q50 = recording::quantizePreview(raw, 240, 50);
    CHECK(q50[0].start == 5 && q50[1].start == 475 && q50[2].start == 980);
    CHECK(q50[1].duration == 100 && q50[1].pitch == 62);
    CHECK(raw == rawCopy);
    CHECK(recording::quantizePreview(raw, 0, 100) == raw);
    CHECK(recording::quantizePreview(raw, 240, 0) == raw);

    // applyTake refusals leave the composition unchanged.
    Composition c = song();
    const std::string before = toJson(c).dump();
    CHECK(recording::applyTake(c, 999999, notes).error().code == "record.no_track");
    CHECK(recording::applyTake(c, c.tracks[0].id, {}).error().code == "record.empty");
    CHECK(recording::applyTake(c, c.tracks[0].id, {{0, 0, 10, 200, 90}}).error().code == "record.range");
    Composition lockedTrack = c;
    lockedTrack.tracks[0].locked = true;
    const std::string lockedBefore = toJson(lockedTrack).dump();
    CHECK(recording::applyTake(lockedTrack, lockedTrack.tracks[0].id, notes).error().code == "edit.locked");
    CHECK(toJson(lockedTrack).dump() == lockedBefore);
    CHECK(toJson(c).dump() == before);

    // A kept take only adds notes: existing notes (one locked) keep order and bytes; the other track is untouched.
    const auto existing = c.tracks[0].notes;
    const Track otherTrack = c.tracks[1];
    CHECK(recording::applyTake(c, c.tracks[0].id, notes).ok());
    CHECK(c.tracks[0].notes.size() == existing.size() + notes.size());
    std::size_t k = 0;
    for (const auto& n : c.tracks[0].notes)
        if (k < existing.size() && n == existing[k]) ++k;
    CHECK(k == existing.size());  // existing notes appear unchanged and in their original order
    CHECK(c.tracks[1] == otherTrack);
    for (std::size_t i = 1; i < c.tracks[0].notes.size(); ++i) CHECK(c.tracks[0].notes[i - 1].start <= c.tracks[0].notes[i].start);
    for (const auto& n : c.tracks[0].notes) CHECK(n.id != 0);
    std::printf("midi_recording_check: OK\n");
    return 0;
}
