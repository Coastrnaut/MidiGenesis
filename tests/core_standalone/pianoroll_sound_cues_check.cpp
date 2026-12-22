// MG-2218 (CAP-0577 AC-1): the layered roll's place under the listening position is locked, a note or a rest, and each
// kind has a sound of its own. Planted song: a note on beat 1, nothing on beat 2, a locked note on beat 3, a locked region
// in bar 2, a locked section in bar 3 and a locked second track. Also: the steps with and without snapping, both ends of
// the song, a lock that does not protect notes, and a stored lock list that cannot be read. Qt-free.
#include "mg_test_main.h"
#include <cmath>
#include <cstdio>
#include <string>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/pianoroll/sound_cues.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::roll;

constexpr Tick kBeat = 480, kBar = 4 * kBeat;

// Number of separate tones: stretches of sound with at least 20 ms of silence between them.
int tones(const audio::Buffer& b) {
    int n = 0;
    std::size_t silent = 100000;
    for (std::size_t f = 0; f < b.frames(); ++f) {
        if (std::fabs(b.samples[2 * f]) < 1e-6f) { ++silent; continue; }
        if (silent > std::size_t(0.02 * b.sampleRate)) ++n;
        silent = 0;
    }
    return n;
}
}  // namespace

MG_TEST_MAIN(pianoroll_sound_cues_check) {
    Composition c;
    Track lead;
    lead.id = c.allocateId();
    lead.notes.push_back({c.allocateId(), 0, kBeat, 60, 90});
    lead.notes.push_back({c.allocateId(), 0, kBeat, 67, 90});
    Note held{c.allocateId(), 2 * kBeat, kBeat, 64, 90};
    held.locked = true;
    lead.notes.push_back(held);
    Track bass = lead;
    bass.id = c.allocateId();
    bass.locked = true;
    for (Note& n : bass.notes) n.id = c.allocateId();
    c.tracks = {lead, bass};
    Section free, fixed;
    free.label = "verse";
    free.bars = 2;
    fixed.label = "chorus";
    fixed.startBar = 2;
    fixed.bars = 1;
    fixed.locked = true;
    c.sections = {free, fixed};
    RegionLock l;
    l.id = "rl1";
    l.start = kBar;
    l.end = kBar + kBeat;
    l.tracks = {lead.id};
    l.reason = "keep the pickup";
    RegionLock chordsOnly = l;
    chordsOnly.id = "rl2";
    chordsOnly.start = kBar + kBeat;
    chordsOnly.end = kBar + 2 * kBeat;
    chordsOnly.kinds = kRegionChords;
    CHECK(setRegionLocks(c, {l, chordsOnly}).ok());

    const auto kindAt = [&](StableId track, Tick t) { return placeAt(c, track, t, t + kBeat)->kind; };
    CHECK(kindAt(lead.id, 0) == PlaceKind::Note);
    CHECK(kindAt(lead.id, kBeat) == PlaceKind::Rest);
    CHECK(kindAt(lead.id, 2 * kBeat) == PlaceKind::Locked);          // a locked note
    CHECK(kindAt(lead.id, kBar) == PlaceKind::Locked);               // a locked region without a note
    CHECK(kindAt(lead.id, kBar + kBeat) == PlaceKind::Rest);         // this lock protects chords, not notes
    CHECK(kindAt(lead.id, 2 * kBar) == PlaceKind::Locked);           // a locked section
    CHECK(kindAt(bass.id, 0) == PlaceKind::Locked);                  // a locked track
    CHECK(!placeAt(c, 9999, 0, kBeat));
    const Place first = *placeAt(c, lead.id, 0, kBeat);
    CHECK(first.pitch == 67 && placeText(c, first) == "Bar 1 beat 1: note G4 (67).");
    CHECK(placeText(c, *placeAt(c, lead.id, kBeat, 2 * kBeat)) == "Bar 1 beat 2: rest.");
    CHECK(placeText(c, *placeAt(c, lead.id, 2 * kBeat, 3 * kBeat)) == "Bar 1 beat 3: locked, note E4 (64).");
    CHECK(placeText(c, *placeAt(c, lead.id, kBar, kBar + kBeat)) == "Bar 2 beat 1: locked.");

    // Steps: a beat without snapping, a grid step with it; nothing before the start or after the last section.
    const SnapSettings off{false, noteDivision(16)}, sixteenth{true, noteDivision(16)};
    CHECK(songEndTick(c) == 3 * kBar);
    CHECK(listenStep(c, off, 0, 1) == kBeat);
    CHECK(listenStep(c, sixteenth, 0, 1) == kBeat / 4);
    CHECK(listenStep(c, off, kBeat, -1) == Tick(0));
    CHECK(!listenStep(c, off, 0, -1));
    CHECK(!listenStep(c, off, 3 * kBar - kBeat, 1));
    int steps = 0;
    for (std::optional<Tick> t = 0; t; t = listenStep(c, off, *t, 1)) ++steps;
    CHECK(steps == 12);

    // Three sounds that differ in tones or length, none too long, silent at both ends.
    const audio::Buffer note = cueSound(PlaceKind::Note), rest = cueSound(PlaceKind::Rest), locked = cueSound(PlaceKind::Locked);
    for (const audio::Buffer* b : {&note, &rest, &locked}) {
        CHECK(b->channels == 2 && b->frames() > 0 && b->seconds() <= kMaxCueSeconds);
        CHECK(b->samples.front() == 0.0f && b->samples.back() == 0.0f);
    }
    CHECK(tones(note) == 1 && tones(rest) == 1 && tones(locked) == 2);
    CHECK(rest.seconds() > 1.5 * note.seconds());
    CHECK(note.samples != rest.samples && note.samples != locked.samples && rest.samples != locked.samples);

    c.metadata[kRegionLocksKey] = "{broken";
    CHECK(kindAt(lead.id, kBeat) == PlaceKind::Locked);
    std::puts("pianoroll_sound_cues_check: OK");
    return 0;
}
