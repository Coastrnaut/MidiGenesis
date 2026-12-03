// Qt-free MG-498 before/after note diff check (mg_core only; every preset including core-only).
// 1. Independent exact-note fixture: a hand-built two-track song (4/4 then 3/4 from bar 3) and a hand-edited copy with
//    one added note, one removed note, a pitch+velocity change, a start move across the meter change, a note moved to
//    the other track, a length change on a locked note and untouched notes. The expected change list (kind, note ID,
//    exact changed fields, bar and beat, cue, label) is written out literally here, not computed by the code under test.
// 2. Stored candidates on the shared mode fixture: the base -> candidate diff agrees with the candidate record's own
//    counts; two candidates of the same base compare exactly; candidates of different bases are refused; nothing is
//    written. Scripted fixtures only.
#include "mg_test_main.h"
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/orchestration/candidate_note_diff.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;
using RK = mg::roll::ChangeKind;

namespace {

constexpr Tick Q = 480;  // quarter
Note note(StableId id, Tick start, Tick dur, int pitch, int vel = 90, bool locked = false) {
    Note n;
    n.id = id;
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.velocity = vel;
    n.locked = locked;
    return n;
}

Composition fixtureBase() {
    Composition c;
    c.title = "Diff fixture";
    c.timeMap.setMeter(2, 3, 4);  // bars 1-2 in 4/4 (1920 ticks), from bar 3 in 3/4 (1440 ticks)
    Track bass;
    bass.id = 1;
    bass.name = "Bass";
    bass.notes = {note(10, 0, Q, 40), note(11, Q, Q, 43), note(12, 2 * Q, Q, 45), note(13, 4 * Q, Q, 47), note(14, 8 * Q, Q, 48, 90, true)};
    Track lead;
    lead.id = 2;
    lead.name = "Lead";
    lead.notes = {note(20, 0, 2 * Q, 72), note(21, 2 * Q, 2 * Q, 74), note(22, 4 * Q, Q, 76)};
    c.tracks = {bass, lead};
    return c;
}

struct Expected {
    RK kind;
    StableId id;
    std::vector<NoteField> fields;
    int bar, beat;
    const char* cue;
    const char* label;
};

}  // namespace

MG_TEST_MAIN(note_diff_check) {
    // ---------------- 1. independent exact-note fixture ----------------
    const Composition before = fixtureBase();
    Composition after = before;
    auto& bass = after.tracks[0].notes;
    auto& lead = after.tracks[1].notes;
    bass.erase(bass.begin() + 1);                 // remove note 11 (bar 1 beat 2)
    bass[1].pitch = 46;                           // note 12: pitch 45 -> 46 ...
    bass[1].velocity = 70;                        // ... and velocity 90 -> 70
    bass[2].start = 4 * Q + 4 * Q + Q;            // note 13: bar 2 beat 1 -> bar 3 beat 2 (3/4 from tick 3840)
    bass[3].duration = 2 * Q;                     // note 14 (locked): length 480 -> 960
    Note moved = lead[2];                         // note 22 moves from Lead to Bass
    lead.erase(lead.begin() + 2);
    bass.push_back(moved);
    lead.push_back(note(30, 9 * Q, Q, 79, 100));  // new note 30 at tick 4320 = bar 3 beat 2 (same tick as note 13, Lead after Bass)
    // Note 10, 20, 21 untouched.

    // Literal expectations (FR-009 order: start tick of the shown side, track order, pitch, note ID).
    const std::vector<Expected> expected = {
        {RK::Removed, 11, {}, 1, 2, "x", "Removed"},
        {RK::Changed, 12, {NoteField::Pitch, NoteField::Velocity}, 1, 3, "~", "Changed: pitch, velocity"},
        {RK::Changed, 22, {NoteField::Track}, 2, 1, "~", "Changed: track"},
        {RK::Changed, 14, {NoteField::Duration}, 3, 1, "L~", "Changed: duration"},
        {RK::Changed, 13, {NoteField::Start}, 3, 2, "~", "Changed: start"},
        {RK::Added, 30, {}, 3, 2, "+", "Added"},
    };
    auto d = diffNotes(before, after, "fixture before", "fixture after");
    CHECK(d.ok());
    const NoteDiff& nd = d.value();
    CHECK(nd.added == 1 && nd.removed == 1 && nd.changed == 4 && nd.locked == 1);
    CHECK(nd.unchanged == 3);  // notes 10, 20, 21
    CHECK(nd.changes.size() == expected.size());
    for (std::size_t i = 0; i < expected.size(); ++i) {
        const auto& c = nd.changes[i];
        const auto& e = expected[i];
        if (c.note != e.id || c.kind != e.kind) std::fprintf(stderr, "row %zu: note %llu\n", i, static_cast<unsigned long long>(c.note));
        CHECK(c.kind == e.kind && c.note == e.id);
        CHECK(c.fields == e.fields);
        CHECK(c.bar == e.bar && c.beat == e.beat);
        CHECK(c.cue == e.cue && c.label == e.label);
        CHECK(c.before.has_value() == (e.kind != RK::Added) && c.after.has_value() == (e.kind != RK::Removed));
    }
    CHECK(nd.changes[1].text.find("pitch A2 -> Bb2") != std::string::npos && nd.changes[1].text.find("velocity 90 -> 70") != std::string::npos);
    CHECK(nd.changes[2].text.find("track Lead -> Bass") != std::string::npos);
    CHECK(nd.changes[3].text.find("locked: cannot be applied") != std::string::npos && nd.changes[3].locked);
    CHECK(nd.changes[4].text.find("bar 2 beat 1 (tick 1920) -> bar 3 beat 2 (tick 4320)") != std::string::npos);
    CHECK(nd.changes[0].text.find("Removed: Bass note 11, G2") != std::string::npos);
    CHECK(nd.changes[5].text.find("Added: Lead note 30, G5") != std::string::npos);
    CHECK(nd.summary() == "1 added, 1 removed, 4 changed, 3 unchanged, 1 locked");
    CHECK(nd.text().find("Legend: + added") != std::string::npos);
    // Identity: no changes; swapping sides swaps added/removed.
    auto same = diffNotes(before, before).take();
    CHECK(same.changes.empty() && same.unchanged == 8 && same.summary() == "0 added, 0 removed, 0 changed, 8 unchanged");
    auto back = diffNotes(after, before).take();
    CHECK(back.added == 1 && back.removed == 1 && back.changed == 4);
    // A note outside the roll domain is an error, not a silent omission.
    Composition bad = before;
    bad.tracks[0].notes.push_back(note(99, 0, Q, 200));
    CHECK(!diffNotes(before, bad).ok());

    // ---------------- 2. stored candidates ----------------
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "diff", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    orch::SessionService sessions(store, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    auto base = song.snapshot("main").take();
    const auto& seed = base.envelope.score.tracks[0].notes;
    NotePatch p;
    p.add = {NoteAdd{"Bass", 50, mgtest::kModeBar / 2, mgtest::kModeBar / 4, 96}};
    p.remove = {seed[1].id};
    p.modify = {NoteModify{seed[2].id, 55, std::nullopt, std::nullopt, 64}};
    auto checked = checkNotePatch(base.envelope.score, IngestScope::bars("bass_specialist", 1, 4, {"Bass"}), p);
    CHECK(checked.outcome == IngestOutcome::Accepted);
    const auto task = mgtest::taskId(sessions, sid, "bass@s01");
    auto cA = storeIngestedCandidate(song, ids, task, CandidateProvenance{"bass_specialist", "offline", "scripted-fixture", true}, base, checked,
                                     ws::UtcTime{1700000000000})
                  .take();
    auto cB = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
    const std::size_t events0 = store.read().value()->events(100000).value().size();
    auto vs = candidateNoteDiff(song, cA.recordHash);
    CHECK(vs.ok());
    CHECK(vs.value().diff.added == cA.record.evaluation.added && vs.value().diff.removed == cA.record.evaluation.removed &&
          vs.value().diff.changed == cA.record.evaluation.modified);
    CHECK(vs.value().diff.added == 1 && vs.value().diff.removed == 1 && vs.value().diff.changed == 1);
    CHECK(vs.value().diff.unchanged == 18);
    CHECK(vs.value().baseCandidate.empty() && vs.value().baseRevision == cA.record.baseRevision);
    bool sawRemoved = false, sawChanged = false;
    for (const auto& c : vs.value().diff.changes) {
        if (c.kind == RK::Removed) sawRemoved = c.note == seed[1].id && c.bar == 2;
        if (c.kind == RK::Changed) sawChanged = c.note == seed[2].id && (c.fields == std::vector<NoteField>{NoteField::Pitch, NoteField::Velocity});
    }
    CHECK(sawRemoved && sawChanged);
    // Two candidates of the same base: A as before, B as after.
    auto pair = candidateNoteDiff(song, cB.recordHash, cA.recordHash);
    CHECK(pair.ok() && pair.value().baseCandidate == cA.recordHash);
    {
        // Independent oracle over the two candidate songs: notes keyed by stable ID, compared field by field.
        std::map<StableId, std::pair<StableId, Note>> a, b;
        for (const auto& t : pair.value().before.tracks)
            for (const auto& n : t.notes) a[n.id] = {t.id, n};
        for (const auto& t : pair.value().after.tracks)
            for (const auto& n : t.notes) b[n.id] = {t.id, n};
        std::size_t add = 0, rem = 0, chg = 0, kept = 0;
        for (const auto& [id, v] : a) {
            auto it = b.find(id);
            if (it == b.end()) ++rem;
            else if (it->second.first != v.first || it->second.second.start != v.second.start || it->second.second.pitch != v.second.pitch ||
                     it->second.second.duration != v.second.duration || it->second.second.velocity != v.second.velocity) ++chg;
            else ++kept;
        }
        for (const auto& [id, v] : b) add += a.count(id) ? 0 : 1;
        CHECK(pair.value().diff.added == add && pair.value().diff.removed == rem && pair.value().diff.changed == chg &&
              pair.value().diff.unchanged == kept);
        CHECK(add + rem + chg > 0);
    }
    // Different bases are refused.
    CHECK(person.edit([] { auto c = mgtest::modeSong(); c.tracks[0].notes[5].velocity = 33; return c; }(), "edit").ok());
    auto cC = mgtest::produceCandidate(song, sessions, sid, "bass@s02", "main", 47).take();
    auto mixed = candidateNoteDiff(song, cC.recordHash, cA.recordHash);
    CHECK(!mixed.ok() && mixed.error().code == "orch.diff.base");
    CHECK(!candidateNoteDiff(song, "missing").ok());
    // Reading wrote nothing beyond the two edits above (one revision for the manual edit, one candidate).
    const std::size_t events1 = store.read().value()->events(100000).value().size();
    for (int i = 0; i < 3; ++i) CHECK(candidateNoteDiff(song, cA.recordHash).ok());
    CHECK(store.read().value()->events(100000).value().size() == events1);
    CHECK(events1 > events0);
    std::printf("note_diff_check: fixture %s; candidate %s\n", nd.summary().c_str(), vs.value().diff.summary().c_str());
    std::printf("note_diff_check: OK\n");
    return 0;
}
