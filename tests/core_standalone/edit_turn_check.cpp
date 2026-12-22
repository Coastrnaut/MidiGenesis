// MG-3350 (DRAFT-03f): each edit turn is judged on the property it requested; note change is shown, never decides.
//   ac01  "raise the bass in bars 5-8": met when the bass pitches rise; identical notes: not met, notes changed no,
//         changed region none (planted: a reporter that calls any turn with changed notes met, or "edit applied")
//   ac02  "tempo 100 to 120 from bar 9" with identical note tuples: met, notes changed no, region none (planted: "no
//         progress" because the notes are identical)
//   ac03  raise-bass request where only the drums changed: not met, notes changed yes; loop, structure, timing, unknowns
// Qt-free, read-only. Prints "edit_turn_check <case>: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/edit_turn.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

constexpr Tick kBar = 1920;

// 16 bars at 100 BPM: a bass note and a kick on every bar.
Composition song() {
    Composition c;
    c.timeMap.setTempo(0, 100);
    Section s;
    s.label = "all";
    s.type = "verse";
    s.startBar = 0;
    s.bars = 16;
    c.sections.push_back(s);
    Track bass;
    bass.id = c.allocateId();
    bass.name = "Bass";
    bass.role = TrackRole::Bass;
    Track drums;
    drums.id = c.allocateId();
    drums.name = "Drums";
    drums.role = TrackRole::Drums;
    drums.channel = kPercussionChannel;
    for (int bar = 0; bar < 16; ++bar) {
        Note n;
        n.id = c.allocateId();
        n.start = bar * kBar;
        n.duration = kBar / 2;
        n.pitch = 40;
        n.velocity = 90;
        bass.notes.push_back(n);
        n.id = c.allocateId();
        n.pitch = 36;
        drums.notes.push_back(n);
    }
    c.tracks = {bass, drums};
    return c;
}

TurnRequest raiseBass() { return {TurnProperty::Pitch, TrackRole::Bass, 5, 8, +1, 0}; }

// Planted reporters the draft rejects.
TurnStatus noteChangeReporter(const TurnResult& r) { return r.notesChanged ? TurnStatus::Met : TurnStatus::NotMet; }

int pitchRequest() {
    const Composition before = song();
    Composition after = before;
    for (auto& n : after.tracks[0].notes)
        if (n.start >= 4 * kBar && n.start < 8 * kBar) n.pitch += 5;
    const auto met = turnStatus(before, after, raiseBass());
    CHECK(met.status == TurnStatus::Met && met.notesChanged && met.changedFromBar == 5 && met.changedToBar == 8);
    CHECK(met.text() == "met: bass mean pitch in bars 5-8 rose from 40.0 to 45.0; notes changed: yes; changed region: bars 5-8");
    // Identical notes (only plan lines would differ): not met, and the no-change case is said.
    const auto same = turnStatus(before, before, raiseBass());
    CHECK(same.status == TurnStatus::NotMet && !same.notesChanged && same.changedFromBar == 0 && same.changedToBar == 0);
    CHECK(same.text() == "not met: bass mean pitch in bars 5-8 stayed at 40.0; notes changed: no; changed region: none");
    CHECK(same.text().find("edit applied") == std::string::npos);
    // Down is met only by a fall.
    TurnRequest down = raiseBass();
    down.direction = -1;
    CHECK(turnStatus(before, after, down).status == TurnStatus::NotMet);
    // Dynamics: louder in bars 1-2.
    Composition louder = before;
    for (auto& n : louder.tracks[0].notes)
        if (n.start < 2 * kBar) n.velocity = 110;
    CHECK(turnStatus(before, louder, {TurnProperty::Dynamics, TrackRole::Bass, 1, 2, +1, 0}).status == TurnStatus::Met);
    CHECK(turnStatus(before, louder, {TurnProperty::Dynamics, TrackRole::Bass, 3, 4, +1, 0}).status == TurnStatus::NotMet);
    return 0;
}

int tempoOnly() {
    Composition before = song();
    Composition after = before;
    after.timeMap.setTempo(8 * kBar, 120);
    const auto r = turnStatus(before, after, {TurnProperty::Tempo, TrackRole::Bass, 9, 9, 1, 120});
    CHECK(r.status == TurnStatus::Met && !r.notesChanged && r.changedFromBar == 0);
    CHECK(r.text() == "met: tempo 120 BPM from bar 9 (was 100); notes changed: no; changed region: none");
    CHECK(noteChangeReporter(r) != r.status);  // planted: "no progress" because the note tuples are identical
    CHECK(turnStatus(before, before, {TurnProperty::Tempo, TrackRole::Bass, 9, 9, 1, 120}).status == TurnStatus::NotMet);
    return 0;
}

int otherNotes() {
    const Composition before = song();
    Composition after = before;
    for (auto& n : after.tracks[1].notes)
        if (n.start >= 4 * kBar && n.start < 6 * kBar) n.pitch = 38;
    const auto r = turnStatus(before, after, raiseBass());
    CHECK(r.status == TurnStatus::NotMet && r.notesChanged && r.changedFromBar == 5 && r.changedToBar == 6);
    CHECK(noteChangeReporter(r) != r.status);  // planted: met because notes changed
    // A loop of three turns: each against the song before it.
    Composition s1 = before;
    for (auto& n : s1.tracks[0].notes)
        if (n.start >= 4 * kBar && n.start < 8 * kBar) n.pitch += 2;
    Composition s2 = s1;
    s2.timeMap.setTempo(8 * kBar, 120);
    Composition s3 = s2;
    const auto loop = editLoopStatus({before, s1, s2, s3}, {raiseBass(), {TurnProperty::Tempo, TrackRole::Bass, 9, 9, 1, 120},
                                                            {TurnProperty::Timing, TrackRole::Bass, 1, 16, 1, 0}});
    CHECK(loop.size() == 3 && loop[0].status == TurnStatus::Met && loop[1].status == TurnStatus::Met && !loop[1].notesChanged);
    CHECK(loop[2].status == TurnStatus::Unknown && loop[2].evidence == "timing is not measured");
    CHECK(editLoopStatus({before}, {raiseBass()}).empty());
    // Structure: the bar count asked for.
    CHECK(turnStatus(before, before, {TurnProperty::Structure, TrackRole::Bass, 1, 1, 1, 16}).status == TurnStatus::Met);
    CHECK(turnStatus(before, before, {TurnProperty::Structure, TrackRole::Bass, 1, 1, 1, 24}).status == TurnStatus::NotMet);
    // Unknown with reasons: a missing part, no notes in the bars.
    const auto lead = turnStatus(before, after, {TurnProperty::Pitch, TrackRole::Lead, 1, 4, 1, 0});
    CHECK(lead.status == TurnStatus::Unknown && lead.evidence == "no lead part before the turn");
    const auto empty = turnStatus(before, after, {TurnProperty::Pitch, TrackRole::Bass, 40, 41, 1, 0});
    CHECK(empty.status == TurnStatus::Unknown && empty.evidence.find("no bass notes in bars 40-41") == 0);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(edit_turn_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (which == "ac01") rc = pitchRequest();
    else if (which == "ac02") rc = tempoOnly();
    else if (which == "ac03") rc = otherNotes();
    else std::fprintf(stderr, "usage: edit_turn_check ac01|ac02|ac03\n");
    if (rc == 0) std::printf("edit_turn_check %s: OK\n", which.c_str());
    return rc;
}
