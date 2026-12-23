// MG-2169 Qt-free check backlog.cap_0534.ac02_stale_candidate_check: a whole-song proposal made on an older version fits the
// newer song only when nothing around its changed notes changed and the merged song has no clash of its own.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/theory/checkers.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/stale_edit.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define REFUSED(s, c, text) do { const auto& s_ = (s); if (s_.ok() || s_.error().code != (c) || s_.error().message.find(text) == std::string::npos) { \
    std::fprintf(stderr, "expected %s (%s), got %s (%s:%d)\n", c, text, s_.ok() ? "ok" : (s_.error().code + ": " + s_.error().message).c_str(), \
                 __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
using mg::Composition;
using mg::StableId;
using mg::TrackRole;

StableId addTrack(Composition& c, const std::string& name, TrackRole role, const std::vector<int>& pitchPerBar) {
    mg::Track t;
    t.id = c.allocateId();
    t.name = name;
    t.role = role;
    t.channel = static_cast<int>(c.tracks.size());
    for (std::size_t b = 0; b < pitchPerBar.size(); ++b)
        t.notes.push_back(mg::Note{c.allocateId(), c.timeMap.barToTick(static_cast<int>(b)), 960, pitchPerBar[b], 90});
    c.tracks.push_back(t);
    return t.id;
}

mg::ChordEvent chord(const Composition& c, int bar, const std::string& symbol, int root) {
    mg::ChordEvent e;
    e.start = c.timeMap.barToTick(bar);
    e.duration = c.timeMap.ticksPerBar(bar);
    e.symbol = symbol;
    e.root = root;
    e.pitchClasses = {root % 12, (root + 4) % 12, (root + 7) % 12};
    return e;
}

// Four bars of C with a lead and a bass.
Composition song() {
    Composition c;
    c.title = "Older proposal";
    c.timeMap = mg::TimeMap(480);
    for (int b = 0; b < 4; ++b) c.chords.push_back(chord(c, b, "C", 0));
    addTrack(c, "Lead", TrackRole::Lead, {72, 74, 76, 77});
    addTrack(c, "Bass", TrackRole::Bass, {48, 48, 48, 48});
    return c;
}

// The check on the merge the product makes; a merge that conflicts never reaches it.
mg::Status check(const Composition& base, const Composition& candidate, const Composition& head) {
    const auto from = envelopeFromScore(base).value();
    auto merged = mergeEnvelopes(&from, envelopeFromScore(head).value(), envelopeFromScore(candidate).value(), MergeScope{});
    if (!merged.ok()) return merged.error();
    if (!merged->clean()) return mg::Error{"test.conflict", merged->conflicts.front().identity};
    return checkStaleCandidate(base, candidate, head, merged->proposed.score);
}

int notesOnly() {
    const Composition base = song();
    Composition candidate = base;
    candidate.tracks[0].notes[1].pitch = 79;  // the lead in bar 2
    Composition head = base;
    CHECK(check(base, candidate, head).ok());
    head.tracks[0].notes[3].pitch = 79;  // the same track, bar 4
    head.tracks[1].notes[1].velocity = 70;  // another track, bar 2
    head.chords[3] = chord(head, 3, "F", 5);
    head.tracks[0].name = "Melody";
    CHECK(check(base, candidate, head).ok());

    head = base;
    head.chords[1] = chord(head, 1, "F", 5);
    REFUSED(check(base, candidate, head), "ws.proposal.context_stale", "chords bars 2");
    head = base;
    head.key.tonic = (head.key.tonic + 2) % 12;
    REFUSED(check(base, candidate, head), "ws.proposal.context_stale", "key bars");
    head = base;
    head.timeMap.setMeter(1, 3, 4);
    REFUSED(check(base, candidate, head), "ws.proposal.context_stale", "meter");
    head = base;
    head.timeMap.setTempo(head.timeMap.barToTick(1) + 480, 90);  // inside the bar of the changed note
    CHECK(check(base, candidate, head).ok());  // MG-4156: a tempo change moves no note and never makes the proposal stale
    head = base;
    head.timeMap.setTempo(head.timeMap.barToTick(3), 90);  // after the proposal
    CHECK(check(base, candidate, head).ok());
    head = base;
    head.sections.push_back({"verse", "verse", 1, 2, 0.5, 0.5, false});
    REFUSED(check(base, candidate, head), "ws.proposal.context_stale", "sections bars 2");
    head = base;
    head.tracks[0].notes.push_back(mg::Note{head.allocateId(), head.timeMap.barToTick(1) + 480, 240, 76, 90});  // beside the changed note
    head.tracks[0].sortEvents();
    REFUSED(check(base, candidate, head), "ws.proposal.context_stale", "track \"Lead\" bars 2");
    return 0;
}

int moreThanNotes() {
    const Composition base = song();
    Composition candidate = base;
    candidate.chords[1] = chord(candidate, 1, "G", 7);
    candidate.tracks[0].notes[1].pitch = 79;
    Composition head = base;
    head.title = "Renamed";
    CHECK(check(base, candidate, head).ok());
    head.tracks[1].notes[3].velocity = 70;  // far from the changed chord, but the whole song was read
    REFUSED(check(base, candidate, head), "ws.proposal.context_stale", "track \"Bass\" bars 4");
    // What is not music does not count.
    candidate = base;
    candidate.tracks[0].notes[1].pitch = 79;
    candidate.metadata["tool"] = "x";
    CHECK(check(base, candidate, head).ok());
    return 0;
}

int addedTracks() {
    const Composition base = song();
    Composition candidate = base;
    candidate.nextId += 100;  // apart from the ids of the newer edit, which would be a conflict
    addTrack(candidate, "Pad", TrackRole::Pad, {60, 60, 60, 60});
    Composition head = base;
    addTrack(head, "Bell", TrackRole::Other, {96});
    CHECK(check(base, candidate, head).ok());
    head = base;
    addTrack(head, "My pad", TrackRole::Pad, {60});
    REFUSED(check(base, candidate, head), "ws.proposal.context_stale", "My pad");
    return 0;
}

int clash() {
    const Composition base = song();
    Composition candidate = base;
    candidate.tracks[1].notes[2].pitch = 52;  // the bass in bar 3 goes up
    Composition head = base;
    addTrack(head, "Low", TrackRole::Other, {60, 60, 50, 60});  // above the old bass in bar 3, below the new one
    REFUSED(check(base, candidate, head), "ws.proposal.semantic", "Low");
    // A clash the proposal already had when it was made does not count.
    Composition older = base;
    addTrack(older, "Low", TrackRole::Other, {60, 60, 50, 60});
    Composition made = older;
    made.tracks[1].notes[2].pitch = 52;
    Composition later = older;
    later.tracks[0].notes[0].pitch = 76;
    CHECK(check(older, made, later).ok());
    // Nor does a clash that only the newer song has: the person made it, not the proposal.
    Composition clashing = base, harmless = base;
    addTrack(clashing, "Low", TrackRole::Other, {60, 60, 40, 60});  // below the bass in bar 3
    harmless.tracks[0].notes[0].pitch = 76;
    const auto clashes = [](const Composition& c) { return mg::theory::checkVoiceLeadingMetric(c).findings.size(); };
    CHECK(clashes(clashing) > clashes(base));
    CHECK(check(base, harmless, clashing).ok());
    return 0;
}
}  // namespace

MG_TEST_MAIN(stale_candidate_check) {
    if (notesOnly() || moreThanNotes() || addedTracks() || clash()) return 1;
    std::puts("stale_candidate_check: OK");
    return 0;
}
