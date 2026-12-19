// MG-2166 proposal guard (CAP-0532). Usage: proposal_guard_check <dependency|range|duplicate>.
//   dependency  backlog.cap_0532.ac01_check_semantic_conflict_dependency: concurrent proposals on one base are deferred
//               only for a read dependency (or write overlap / shared note) on an earlier kept one (MG-365 mergeWithReads);
//   range       backlog.cap_0532.ac02_refuse_pitch_outside_instrument_rang: a proposed pitch outside the catalogued range
//               of the track's own program is refused ingest.instrument_range, the message naming the range;
//   duplicate   backlog.cap_0532.ac03_refuse_proposal_duplicate_note_field: a note written on top of an identical note
//               is refused ingest.duplicate_note at the preview (checkNotePatch) and at apply (mergeWithReads, and the
//               recheck a rebase runs on a newer version); a note id twice stays ingest.duplicate; a repeated field in
//               one note object stays json.duplicate_key.
// Qt-free, offline.
#include "mg_test_main.h"

#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/conflict_resolution.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/workspace/envelope.h"

using namespace mg;
using namespace mg::orch;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {

constexpr Tick kBar = 1920;

Composition song() {
    Composition c;
    c.title = "Guard";
    struct Spec { const char* name; TrackRole role; int program; int pitch; };
    for (const Spec& s : {Spec{"Bass", TrackRole::Bass, 33, 40}, Spec{"Keys", TrackRole::Piano, 0, 60},
                          Spec{"Drums", TrackRole::Drums, 0, 36}, Spec{"Odd", TrackRole::Bass, 87, 40}}) {
        Track t;
        t.id = c.allocateId();
        t.name = s.name;
        t.role = s.role;
        t.program = s.program;
        if (s.role == TrackRole::Drums) t.channel = kPercussionChannel;
        for (int b = 0; b < 8; ++b) {
            Note n;
            n.id = c.allocateId();
            n.start = b * kBar;
            n.duration = 480;
            n.pitch = s.pitch;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}
StableId idAt(const Composition& c, const char* track, int bar) {
    for (const auto& t : c.tracks)
        if (t.name == track)
            for (const auto& n : t.notes)
                if (n.start == (bar - 1) * kBar) return n.id;
    return 0;
}
bool hasIssue(const IngestResult& r, const std::string& code, const std::string& text = {}) {
    for (const auto& i : r.issues)
        if (i.code == code && (text.empty() || i.message.find(text) != std::string::npos)) return true;
    return false;
}
bool hasReason(const std::vector<ConflictReason>& rs, const std::string& kind) {
    for (const auto& r : rs)
        if (r.kind == kind) return true;
    return false;
}
NotePatch addOne(const char* track, int pitch, Tick start) {
    NotePatch p;
    p.add = {NoteAdd{track, pitch, start, 240, 90}};
    return p;
}

int dependency() {
    const Composition c = song();
    const auto base = ws::envelopeFromScore(c).take();
    const IngestScope any = IngestScope::song("x");
    ConcurrentProposal a{"a", {}, ReadSet{}};  // changes the Bass in bar 2
    a.patch.modify = {NoteModify{idAt(c, "Bass", 2), 43, std::nullopt, std::nullopt, std::nullopt}};
    ReadSet readsBass;
    readsBass.region = ReadRegion::bars(2, 2);
    readsBass.notes = true;
    readsBass.noteTracks = {"Bass"};
    ConcurrentProposal b{"b", {}, readsBass};  // reads the Bass in bar 2, writes the Keys there: depends on a
    b.patch.modify = {NoteModify{idAt(c, "Keys", 2), 64, std::nullopt, std::nullopt, std::nullopt}};
    ReadSet readsKeys;
    readsKeys.region = ReadRegion::bars(2, 2);
    readsKeys.notes = true;
    readsKeys.noteTracks = {"Keys"};
    ConcurrentProposal cc{"c", {}, readsKeys};  // same bar, another track, reads nothing a changed: independent
    cc.patch.add = {NoteAdd{"Keys", 67, kBar + 960, 240, 90}};
    ConcurrentProposal d{"d", {}, ReadSet{}};  // other bars: independent
    d.patch.modify = {NoteModify{idAt(c, "Keys", 5), 62, std::nullopt, std::nullopt, std::nullopt}};
    const auto out = mergeWithReads(base, {a, b, cc, d}, any);
    CHECK(out.size() == 4);
    CHECK(out[0].kept);
    CHECK(!out[1].kept && out[1].conflictsWith == "a" && hasReason(out[1].reasons, "read"));
    CHECK(out[2].kept && out[2].reasons.empty());
    CHECK(out[3].kept && out[3].reasons.empty());
    // Without b's reads (the dependency step skipped), b would be kept: the read set is what refuses it.
    ConcurrentProposal blind = b;
    blind.reads = ReadSet{};
    const auto noReads = mergeWithReads(base, {a, blind}, any);
    CHECK(noReads[1].kept);
    std::printf("dependency: 1 of 4 deferred (read dependency on a); 3 independent kept\n");
    return 0;
}

int range() {
    const Composition c = song();
    const IngestScope any = IngestScope::song("x");
    // electric_bass (program 33) sounds E1..G4 (28..67).
    auto low = checkNotePatch(c, any, addOne("Bass", 20, 0));
    CHECK(!low.ok() && hasIssue(low, "ingest.instrument_range", "electric_bass"));
    CHECK(hasIssue(low, "ingest.instrument_range", "E1..G4 (28..67)"));
    CHECK(hasIssue(low, "ingest.instrument_range", "pitch 20"));
    std::printf("refusal: %s\n", low.issues.front().message.c_str());
    CHECK(checkNotePatch(c, any, addOne("Bass", 28, 0)).outcome == IngestOutcome::Accepted);
    CHECK(checkNotePatch(c, any, addOne("Bass", 67, 0)).outcome == IngestOutcome::Accepted);
    CHECK(hasIssue(checkNotePatch(c, any, addOne("Bass", 68, 0)), "ingest.instrument_range", "electric_bass"));
    NotePatch up;
    up.modify = {NoteModify{idAt(c, "Bass", 3), 70, std::nullopt, std::nullopt, std::nullopt}};
    CHECK(hasIssue(checkNotePatch(c, any, up), "ingest.instrument_range", "pitch 70"));
    // A velocity-only change of a note already outside the range is not the proposal's pitch.
    Composition outside = c;
    for (auto& t : outside.tracks)
        if (t.name == "Bass") t.notes[3].pitch = 20;
    NotePatch vel;
    vel.modify = {NoteModify{idAt(outside, "Bass", 4), std::nullopt, std::nullopt, std::nullopt, 70}};
    CHECK(checkNotePatch(outside, any, vel).outcome == IngestOutcome::Accepted);
    // Drums and an uncatalogued program are not range-checked.
    CHECK(checkNotePatch(c, any, addOne("Drums", 20, 0)).outcome == IngestOutcome::Accepted);
    CHECK(checkNotePatch(c, any, addOne("Odd", 20, 0)).outcome == IngestOutcome::Accepted);
    std::printf("range: below, above and moved pitches refused with the range named; ends, velocity-only, drums and uncatalogued accepted\n");
    return 0;
}

int duplicate() {
    const Composition c = song();
    const IngestScope any = IngestScope::song("x");
    // Preview: a note added on top of an identical note (Keys bar 1: start 0, pitch 60).
    auto onTop = checkNotePatch(c, any, addOne("Keys", 60, 0));
    CHECK(!onTop.ok() && hasIssue(onTop, "ingest.duplicate_note", "Keys"));
    std::printf("refusal: %s\n", onTop.issues.front().message.c_str());
    NotePatch twice;
    twice.add = {NoteAdd{"Keys", 72, 480, 240, 90}, NoteAdd{"Keys", 72, 480, 120, 80}};
    CHECK(hasIssue(checkNotePatch(c, any, twice), "ingest.duplicate_note"));
    NotePatch moveOnto;  // the bar-2 note moved to the bar-1 note's place
    moveOnto.modify = {NoteModify{idAt(c, "Keys", 2), std::nullopt, 0, std::nullopt, std::nullopt}};
    CHECK(hasIssue(checkNotePatch(c, any, moveOnto), "ingest.duplicate_note"));
    NotePatch idTwice;
    idTwice.modify = {NoteModify{idAt(c, "Keys", 3), 62, std::nullopt, std::nullopt, std::nullopt},
                      NoteModify{idAt(c, "Keys", 3), 64, std::nullopt, std::nullopt, std::nullopt}};
    CHECK(hasIssue(checkNotePatch(c, any, idTwice), "ingest.duplicate"));
    const auto repeated = Json::parse(R"({"add":[{"track":"Keys","pitch":60,"pitch":61,"start":0,"duration":240,"velocity":90}],"modify":[],"remove":[]})");
    CHECK(!repeated.ok() && repeated.error().code == "json.duplicate_key");
    // Replacing a note by an identical new one is not a duplicate; base duplicates the patch does not touch are not either.
    NotePatch replace = addOne("Keys", 60, 0);
    replace.remove = {idAt(c, "Keys", 1)};
    CHECK(checkNotePatch(c, any, replace).outcome == IngestOutcome::Accepted);
    Composition baseDup = c;
    for (auto& t : baseDup.tracks)
        if (t.name == "Keys") {
            Note n = t.notes[0];
            n.id = baseDup.allocateId();
            t.notes.push_back(n);
            t.sortEvents();
        }
    CHECK(checkNotePatch(baseDup, any, addOne("Keys", 65, 3 * kBar)).outcome == IngestOutcome::Accepted);
    // Apply (merge): the duplicate proposal is never kept.
    const auto base = ws::envelopeFromScore(c).take();
    ConcurrentProposal good{"good", addOne("Keys", 65, 3 * kBar), ReadSet{}};
    ConcurrentProposal dup{"dup", addOne("Keys", 60, 0), ReadSet{}};
    const auto merged = mergeWithReads(base, {good, dup}, any);
    CHECK(merged[0].kept && !merged[1].kept);
    bool coded = false;
    for (const auto& i : merged[1].invalid) coded = coded || i.code == "ingest.duplicate_note";
    CHECK(coded);
    // Apply (rebase recheck): clean on its base, a duplicate on a newer version that gained the same note.
    const NotePatch later = addOne("Keys", 71, 6 * kBar);
    CHECK(checkNotePatch(c, any, later).outcome == IngestOutcome::Accepted);
    Composition newer = c;
    for (auto& t : newer.tracks)
        if (t.name == "Keys") {
            Note n;
            n.id = newer.allocateId();
            n.start = 6 * kBar;
            n.duration = 480;
            n.pitch = 71;
            t.notes.push_back(n);
            t.sortEvents();
        }
    CHECK(hasIssue(checkNotePatch(newer, any, later), "ingest.duplicate_note"));
    std::printf("duplicate: refused at preview, merge and the rebase recheck; id twice and a repeated field refused\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(proposal_guard_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (mode == "dependency") rc = dependency();
    else if (mode == "range") rc = range();
    else if (mode == "duplicate") rc = duplicate();
    else std::fprintf(stderr, "usage: proposal_guard_check <dependency|range|duplicate>\n");
    if (rc == 0) std::printf("proposal_guard_check %s: OK\n", mode.c_str());
    return rc;
}
