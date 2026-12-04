// MG-655 (R6-029) Qt-free check core.r6_section_lock_notes: a locked section protects the notes sounding in its bars on
// every versioned path. Commit path (the person's whole-score edits and agent proposals on a draft branch) refuses with
// ws.service.locked naming the section and the note ids and stores nothing; the selective merge path turns incoming
// changes of such notes into `locked` conflicts, never applies them and lists them in the dropped-note report.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <string>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/workspace/scope_check.h"
#include "midigenesis/workspace/selective_merge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))
#define HAS(r, text) ([&](const auto& res_) { return !res_.ok() && res_.error().message.find(text) != std::string::npos; }(r))

namespace {
using namespace mg::ws;
using mg::Composition;
using mg::StableId;

// Two tracks, one note per bar (bars 0..7, 4/4, PPQ 480), plus a Lead note sounding into the chorus from bar 1 and a Bass
// note ending exactly at the chorus start. Sections: verse bars 0-1, chorus bars 2-3 (0-based; bars 3-4 to the person).
Composition song() {
    Composition c;
    c.title = "Locks";
    const mg::Tick bar = c.timeMap.barToTick(1);
    for (int k = 0; k < 2; ++k) {
        mg::Track t;
        t.id = c.allocateId();
        t.name = k == 0 ? "Bass" : "Lead";
        t.channel = k;
        for (int i = 0; i < 8; ++i) {
            mg::Note n;
            n.id = c.allocateId();
            n.start = i * bar + (k == 0 ? 0 : bar / 4);
            n.duration = bar / 2;
            n.pitch = 40 + 24 * k + i;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    mg::Note into;  // Lead: starts in bar 1, sounds into the chorus
    into.id = c.allocateId();
    into.start = 2 * bar - bar / 4;
    into.duration = bar / 2;
    into.pitch = 100;
    c.tracks[1].notes.push_back(into);
    mg::Note before;  // Bass: ends exactly at the chorus start
    before.id = c.allocateId();
    before.start = 2 * bar - bar / 2;
    before.duration = bar / 2;
    before.pitch = 30;
    c.tracks[0].notes.push_back(before);
    for (auto& t : c.tracks)
        std::sort(t.notes.begin(), t.notes.end(), [](const mg::Note& a, const mg::Note& b) { return a.start < b.start; });
    c.sections.push_back(mg::Section{"verse", "verse", 0, 2, 0.5, 0.5, false});
    c.sections.push_back(mg::Section{"chorus", "chorus", 2, 2, 0.8, 0.5, false});
    return c;
}

mg::Note* byId(Composition& c, StableId id) {
    for (auto& t : c.tracks)
        for (auto& n : t.notes)
            if (n.id == id) return &n;
    return nullptr;
}
// The id of the note of track `k` starting in bar `b` (one per bar).
StableId noteAt(const Composition& c, int k, int b) {
    const mg::Tick bar = c.timeMap.barToTick(1);
    for (const auto& n : c.tracks[static_cast<std::size_t>(k)].notes)
        if (n.start >= b * bar && n.start < (b + 1) * bar && n.duration == bar / 2 && n.pitch == 40 + 24 * k + b) return n.id;
    return 0;
}
bool erase(Composition& c, StableId id) {
    for (auto& t : c.tracks) {
        auto it = std::find_if(t.notes.begin(), t.notes.end(), [&](const mg::Note& n) { return n.id == id; });
        if (it != t.notes.end()) {
            t.notes.erase(it);
            return true;
        }
    }
    return false;
}
StableId add(Composition& c, int k, mg::Tick start, int pitch) {
    mg::Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = 120;
    n.pitch = pitch;
    auto& notes = c.tracks[static_cast<std::size_t>(k)].notes;
    notes.push_back(n);
    std::sort(notes.begin(), notes.end(), [](const mg::Note& a, const mg::Note& b) { return a.start < b.start; });
    return n.id;
}
Composition locked(Composition c, bool on = true) {
    c.sections[1].locked = on;
    return c;
}

// US1: whole-score commits by the person and agent proposals.
int checkCommitPath() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "locks").take();
    auto main = DocumentBridge::attach(svc).take();
    CHECK(main.edit(song(), "seed").ok());
    CHECK(main.edit(locked(main.score()), "lock chorus").ok());
    const Composition base = main.score();
    const std::string token = main.token();
    const std::string hash = main.head().revision.envelopeHash;
    const mg::Tick bar = base.timeMap.barToTick(1);
    const StableId chorusLead = noteAt(base, 1, 2), chorusBass = noteAt(base, 0, 3), verseLead = noteAt(base, 1, 0),
                   lateBass = noteAt(base, 0, 5);
    CHECK(chorusLead && chorusBass && verseLead && lateBass);
    StableId into = 0, ending = 0;
    for (const auto& t : base.tracks)
        for (const auto& n : t.notes) {
            if (n.pitch == 100) into = n.id;
            if (n.pitch == 30) ending = n.id;
        }
    CHECK(into && ending);
    // The grain: sounding into the section counts, ending exactly at its start does not.
    const auto spans = mg::lockedSectionRegions(base);
    CHECK(spans.size() == 1 && spans[0].start == 2 * bar && spans[0].end == 4 * bar && spans[0].reason == "chorus");
    CHECK(noteInLockedSection(spans, *byId(const_cast<Composition&>(base), into)));
    CHECK(!noteInLockedSection(spans, *byId(const_cast<Composition&>(base), ending)));

    auto refusedUnchanged = [&]() { return main.token() == token && svc.snapshot("main").take().revision.envelopeHash == hash; };
    // 1. Pitch change of a chorus note on an unlocked track: refused, naming the section and the note.
    Composition e = base;
    byId(e, chorusLead)->pitch += 1;
    auto r = main.edit(e, "change chorus note");
    CHECK(CODE(r, "ws.service.locked") && HAS(r, "section:chorus") && HAS(r, std::to_string(chorusLead)));
    CHECK(refusedUnchanged());
    // 2. Addition and deletion inside the chorus.
    e = base;
    const StableId added = add(e, 0, 3 * bar + 240, 50);
    r = main.edit(e, "add chorus note");
    CHECK(CODE(r, "ws.service.locked") && HAS(r, std::to_string(added)));
    e = base;
    CHECK(erase(e, chorusBass));
    r = main.edit(e, "delete chorus note");
    CHECK(CODE(r, "ws.service.locked") && HAS(r, std::to_string(chorusBass)));
    // A move out of the section is a change of a protected note too.
    e = base;
    byId(e, chorusLead)->start = 6 * bar;
    CHECK(CODE(main.edit(e, "move out"), "ws.service.locked"));
    // 3. A note sounding into the section from before it is protected.
    e = base;
    byId(e, into)->velocity = 20;
    r = main.edit(e, "change sounding-in note");
    CHECK(CODE(r, "ws.service.locked") && HAS(r, std::to_string(into)));
    CHECK(refusedUnchanged());
    // 4. Agent proposal on the draft branch.
    CHECK(svc.createBranch("draft2", BranchKind::Draft, "main", Actor::user()).ok());
    auto d2 = svc.snapshot("draft2").take();
    ChangeRequest q;
    q.branch = "draft2";
    q.baseToken = d2.token.str();
    q.kind = ChangeKind::AgentPatch;
    q.reason = "agent edit";
    Composition ag = d2.envelope.score;
    byId(ag, chorusBass)->pitch -= 2;
    q.proposed = envelopeFromScore(ag).take();
    auto ar = svc.commit(q, Actor::agent("bass"));
    CHECK(CODE(ar, "ws.service.locked") && HAS(ar, "section:chorus") && HAS(ar, std::to_string(chorusBass)));
    CHECK(svc.snapshot("draft2").take().token.str() == q.baseToken);
    ag = d2.envelope.score;
    add(ag, 1, 2 * bar + 60, 90);
    q.proposed = envelopeFromScore(ag).take();
    CHECK(CODE(svc.commit(q, Actor::agent("bass")), "ws.service.locked"));
    ag = d2.envelope.score;
    byId(ag, lateBass)->pitch -= 2;  // outside: accepted
    q.proposed = envelopeFromScore(ag).take();
    CHECK(svc.commit(q, Actor::agent("bass")).ok());
    // 5. Changes outside the section commit, including the note ending exactly at its start.
    e = base;
    byId(e, ending)->pitch += 1;
    byId(e, verseLead)->pitch += 1;
    byId(e, lateBass)->pitch += 1;
    CHECK(main.edit(e, "outside").ok());
    // 6. Only the person unlocks; then the chorus note may change.
    CHECK(main.edit(locked(main.score(), false), "unlock chorus").ok());
    e = main.score();
    byId(e, chorusLead)->pitch += 1;
    CHECK(main.edit(e, "edit after unlock").ok());
    return 0;
}

// US2: selective merge drops and reports incoming changes of locked-section notes.
int checkMergePath() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "merge-locks").take();
    auto main = DocumentBridge::attach(svc).take();
    CHECK(main.edit(song(), "seed").ok());
    const Composition seed = main.score();
    const mg::Tick bar = seed.timeMap.barToTick(1);
    const StableId chorusLead = noteAt(seed, 1, 2), chorusBass = noteAt(seed, 0, 3), verseBass = noteAt(seed, 0, 1),
                   lateLead = noteAt(seed, 1, 6);
    CHECK(svc.createBranch("alt", BranchKind::Alternative, "main", Actor::user()).ok());
    auto alt = DocumentBridge::attach(svc, "alt").take();
    Composition a = alt.score();
    byId(a, chorusLead)->pitch += 3;  // inside the (later locked) chorus
    byId(a, verseBass)->pitch += 3;   // verse
    const StableId newChorus = add(a, 0, 2 * bar + 480, 52);
    CHECK(erase(a, chorusBass));
    CHECK(alt.edit(a, "alt edits").ok());
    CHECK(main.edit(locked(main.score()), "lock chorus").ok());
    const Composition current = main.score();

    auto staged = stageMerge(svc, "main", "alt", {});
    CHECK(staged.ok());
    // Verse change taken; chorus edit, addition and deletion are locked conflicts and dropped.
    CHECK(byId(staged->proposed.score, verseBass)->pitch == byId(a, verseBass)->pitch);
    CHECK(byId(staged->proposed.score, chorusLead)->pitch == byId(const_cast<Composition&>(current), chorusLead)->pitch);
    CHECK(byId(staged->proposed.score, chorusBass) != nullptr);
    CHECK(byId(staged->proposed.score, newChorus) == nullptr);
    std::vector<StableId> want{chorusLead, chorusBass, newChorus};
    std::sort(want.begin(), want.end());
    CHECK(staged->droppedNotes == want);
    std::size_t lockedConflicts = 0;
    for (const auto& c : staged->conflicts)
        if (c.kind == MergeItemKind::Note && c.reason == "locked") ++lockedConflicts;
    CHECK(lockedConflicts == 3);
    // No note sounding in the locked section differs from the target version.
    CHECK(lockedSectionNoteChanges(current, staged->proposed.score).empty());
    CHECK(CODE(commitMerge(main, staged.value(), "x"), "ws.merge.conflicts"));

    // A merge with changes outside the section only stages clean and commits; nothing dropped.
    CHECK(svc.createBranch("alt2", BranchKind::Alternative, "main", Actor::user()).ok());
    auto alt2 = DocumentBridge::attach(svc, "alt2").take();
    Composition b = alt2.score();
    byId(b, lateLead)->pitch -= 5;
    CHECK(alt2.edit(b, "alt2 late lead").ok());
    auto clean = stageMerge(svc, "main", "alt2", {});
    CHECK(clean.ok() && clean->clean() && clean->droppedNotes.empty());
    CHECK(commitMerge(main, clean.value(), "merge alt2").ok());
    CHECK(byId(const_cast<Composition&>(main.score()), lateLead)->pitch == byId(b, lateLead)->pitch);

    // Pure merges with random-ish incoming edits never change a locked-section note.
    const RevisionEnvelope be = envelopeFromScore(seed).take(), ce = envelopeFromScore(current).take();
    for (int k = 0; k < 2; ++k)
        for (int barIx = 0; barIx < 8; ++barIx) {
            Composition inc = seed;
            byId(inc, noteAt(seed, k, barIx))->pitch += 1;
            auto m = mergeEnvelopes(&be, ce, envelopeFromScore(inc).take(), {});
            CHECK(m.ok());
            CHECK(lockedSectionNoteChanges(current, m->proposed.score).empty());
            const bool inChorus = barIx == 2 || barIx == 3;
            CHECK(m->droppedNotes.size() == (inChorus ? 1u : 0u));
        }
    return 0;
}

}  // namespace

MG_TEST_MAIN(r6_section_lock_notes_check) {
    if (checkCommitPath()) return 1;
    if (checkMergePath()) return 1;
    std::printf("r6_section_lock_notes_check: OK\n");
    return 0;
}
