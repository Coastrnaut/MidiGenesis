// Qt-free selective merge check (MG-384): links only mg_core and runs in every preset including core-only.
// Covers the three-way rule table per item kind (incoming-only taken, current-only kept, identical kept, both changed /
// delete-modify -> conflict with the current value kept), scope by tracks and region, chords/sections/constraints only
// when asked, plans never merged, locks (note, track, chord, region) never changed and reported, ID collisions after
// the fork renumbered, no-ancestor and nothing-to-merge refusals, commit as one merge version with two parents (history
// intact, graph check clean), refusal while conflicts remain, stale and cross-branch refusals with nothing written, and
// 300 seeded random fork/edit scenarios against an independent oracle written here. MG-3557: a removed track is one question, with notes
// that moved between tracks, locked music and merges of some bars (amendment 001), locked controllers and
// typed values (amendment 002).
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <map>
#include <random>
#include <set>
#include <string>

#include "midigenesis/core/engine_record.h"
#include "midigenesis/core/preview_sound.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/merge_numbers.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/selective_merge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;
using mg::Composition;
using mg::StableId;

Composition song(int tracks = 2, int notes = 8) {
    Composition c;
    c.title = "Merge";
    for (int k = 0; k < tracks; ++k) {
        mg::Track t;
        t.id = c.allocateId();
        t.name = k == 0 ? "Bass" : "Lead" + std::to_string(k);
        t.channel = k;
        for (int i = 0; i < notes; ++i) {
            mg::Note n;
            n.id = c.allocateId();
            n.start = i * 960;
            n.duration = 240;
            n.pitch = 40 + 12 * k + i % 7;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    for (int b = 0; b < 4; ++b) {
        mg::ChordEvent ch;
        ch.start = b * 1920;
        ch.duration = 1920;
        ch.symbol = "C";
        ch.pitchClasses = {0, 4, 7};
        c.chords.push_back(ch);
    }
    return c;
}
RevisionEnvelope env(const Composition& c) { return envelopeFromScore(c).take(); }
mg::Note& note(Composition& c, int t, int i) { return c.tracks[static_cast<std::size_t>(t)].notes[static_cast<std::size_t>(i)]; }
const mg::Note& note(const Composition& c, int t, int i) { return c.tracks[static_cast<std::size_t>(t)].notes[static_cast<std::size_t>(i)]; }
const mg::Note* findNote(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.id == id) return &n;
    return nullptr;
}

int checkRuleTable() {
    const Composition base = song();
    Composition cur = base, inc = base;
    note(inc, 0, 1).pitch = 30;   // incoming only -> taken
    note(cur, 1, 1).pitch = 90;   // current only -> kept
    note(cur, 0, 2).pitch = 33;   // identical on both -> kept
    note(inc, 0, 2).pitch = 33;
    note(cur, 0, 3).pitch = 34;   // both changed differently -> conflict
    note(inc, 0, 3).pitch = 35;
    const StableId deleted = note(cur, 0, 4).id;  // deleted on current, changed on incoming -> conflict
    cur.tracks[0].notes.erase(cur.tracks[0].notes.begin() + 4);
    note(inc, 0, 4).pitch = 36;
    auto m = mergeEnvelopes(nullptr, env(cur), env(inc), {});
    CHECK(CODE(m, "ws.merge.no_ancestor"));
    const RevisionEnvelope b = env(base);
    auto s = mergeEnvelopes(&b, env(cur), env(inc), {});
    CHECK(s.ok());
    const Composition& r = s->proposed.score;
    CHECK(findNote(r, note(base, 0, 1).id)->pitch == 30);
    CHECK(findNote(r, note(base, 1, 1).id)->pitch == 90);
    CHECK(findNote(r, note(base, 0, 2).id)->pitch == 33);
    CHECK(findNote(r, note(base, 0, 3).id)->pitch == 34);  // conflict: current kept
    CHECK(findNote(r, deleted) == nullptr);                // conflict: current (deleted) kept
    CHECK(s->conflicts.size() == 2);
    CHECK(s->conflicts[0].kind == MergeItemKind::Note && s->conflicts[0].reason == "both_changed");
    CHECK(s->conflicts[0].current.note->pitch == 34 && s->conflicts[0].incoming.note->pitch == 35 && s->conflicts[0].base.note->pitch != 34);
    CHECK(s->conflicts[1].reason == "delete_modify" && !s->conflicts[1].current.present());
    CHECK(s->applied == std::vector<std::string>{"note:" + std::to_string(note(base, 0, 1).id)});
    // Determinism.
    auto again = mergeEnvelopes(&b, env(cur), env(inc), {});
    CHECK(again->conflicts == s->conflicts && again->applied == s->applied);
    return 0;
}

int checkScopeAndKinds() {
    const Composition base = song();
    Composition cur = base, inc = base;
    note(inc, 0, 0).pitch = 30;   // bass, bar 1
    note(inc, 0, 6).pitch = 31;   // bass, later
    note(inc, 1, 0).pitch = 90;   // lead
    inc.chords[1].symbol = "Am";
    inc.chords[1].root = 9;
    inc.sections.push_back(mg::Section{"chorus", "chorus", 2, 2, 0.5, 0.5, false});
    mg::orch::IntentConstraint k{"mood", mg::orch::ConstraintKind::Mood, "dark", false, "user", ""};
    const RevisionEnvelope b = env(base);
    const RevisionEnvelope ie = envelopeFromScore(inc, {k}).take();
    MergeScope bassOnly;
    bassOnly.tracks = {base.tracks[0].id};
    auto s = mergeEnvelopes(&b, env(cur), ie, bassOnly);
    CHECK(s.ok() && s->clean());
    CHECK(findNote(s->proposed.score, note(base, 0, 0).id)->pitch == 30 && findNote(s->proposed.score, note(base, 0, 6).id)->pitch == 31);
    CHECK(findNote(s->proposed.score, note(base, 1, 0).id)->pitch == note(base, 1, 0).pitch);  // lead not in scope
    CHECK(s->proposed.score.chords[1].symbol == "C" && s->proposed.score.sections.empty() && s->proposed.constraints.empty());
    MergeScope region;
    region.begin = 0;
    region.end = 1920;
    region.chords = region.sections = region.constraints = true;
    auto r = mergeEnvelopes(&b, env(cur), ie, region);
    CHECK(r.ok() && r->clean());
    CHECK(findNote(r->proposed.score, note(base, 0, 0).id)->pitch == 30);
    CHECK(findNote(r->proposed.score, note(base, 0, 6).id)->pitch == note(base, 0, 6).pitch);  // outside the region
    CHECK(findNote(r->proposed.score, note(base, 1, 0).id)->pitch == 90);
    CHECK(r->proposed.score.chords[1].symbol == "C");  // chord at 1920 outside [0, 1920)
    CHECK(r->proposed.constraints.size() == 1);
    MergeScope all;
    all.chords = all.sections = true;
    auto w = mergeEnvelopes(&b, env(cur), ie, all);
    CHECK(w.ok() && w->proposed.score.chords[1].symbol == "Am" && w->proposed.score.sections.size() == 1);
    MergeScope bad;
    bad.begin = 10;
    CHECK(CODE(mergeEnvelopes(&b, env(cur), ie, bad), "ws.merge.scope"));
    return 0;
}

int checkLocksPlanAndIds() {
    const Composition base = song();
    Composition cur = base, inc = base;
    note(cur, 0, 1).locked = true;   // locked note changed on incoming
    note(inc, 0, 1).pitch = 30;
    cur.tracks[1].locked = true;      // locked track: incoming note change inside it
    note(inc, 1, 2).pitch = 91;
    cur.chords[0].locked = true;
    inc.chords[0].symbol = "F";
    mg::RegionLock rl;
    rl.id = "rl1";
    rl.start = 5000;
    rl.end = 6000;
    rl.tracks = {base.tracks[0].id};
    rl.reason = "approved";
    CHECK(mg::setRegionLocks(cur, {rl}).ok());
    mg::Note fresh;  // incoming adds into the locked region
    fresh.id = inc.allocateId();
    fresh.start = 5200;
    fresh.duration = 100;
    fresh.pitch = 50;
    inc.tracks[0].notes.push_back(fresh);
    std::sort(inc.tracks[0].notes.begin(), inc.tracks[0].notes.end(), [](const mg::Note& x, const mg::Note& y) { return x.start < y.start; });
    const RevisionEnvelope b = env(base);
    MergeScope sc;
    sc.chords = true;
    auto s = mergeEnvelopes(&b, env(cur), env(inc), sc);
    CHECK(s.ok());
    std::size_t locked = 0;
    for (const auto& c : s->conflicts) locked += c.reason == "locked" ? 1 : 0;
    CHECK(locked == 4);
    CHECK(mg::orch::lockViolations(cur, s->proposed.score).empty());
    // Independently created notes with the same id after the fork: incoming renumbered.
    Composition c2 = base, i2 = base;
    mg::Note a1;
    a1.id = c2.allocateId();
    a1.start = 100;
    a1.duration = 50;
    a1.pitch = 61;
    c2.tracks[0].notes.insert(c2.tracks[0].notes.begin() + 1, a1);
    mg::Note a2 = a1;
    a2.id = i2.allocateId();
    a2.pitch = 62;
    i2.tracks[0].notes.insert(i2.tracks[0].notes.begin() + 1, a2);
    CHECK(a1.id == a2.id);
    auto r = mergeEnvelopes(&b, env(c2), env(i2), {});
    CHECK(r.ok() && r->clean() && r->renumbered.size() == 1 && r->renumbered[0].first == a1.id);
    CHECK(findNote(r->proposed.score, a1.id)->pitch == 61 && findNote(r->proposed.score, r->renumbered[0].second)->pitch == 62);
    CHECK(r->proposed.score.nextId > r->renumbered[0].second);
    return 0;
}

// Plans are never merged: an incoming plan change is a plan conflict and the target keeps its plan (FR-006).
int checkPlanNeverMerged() {
    const char* planA =
        "MGL 1\nCOMPOSITION \"Merge plan\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\n"
        "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n";
    const char* planB =
        "MGL 1\nCOMPOSITION \"Merge plan\"\nPPQ 96\nTEMPO 120\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\n"
        "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n";
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "plan").take();
    auto main = DocumentBridge::attach(svc).take();
    CHECK(compilePlan(main, {planA, 3, main.token(), "plan A"}).ok());
    CHECK(svc.createBranch("alt", BranchKind::Alternative, "main", Actor::user()).ok());
    auto alt = DocumentBridge::attach(svc, "alt").take();
    CHECK(compilePlan(alt, {planB, 3, alt.token(), "plan B"}).ok());
    auto staged = stageMerge(svc, "main", "alt", {});
    CHECK(staged.ok());
    bool planConflict = false;
    for (const auto& c : staged->conflicts) planConflict = planConflict || (c.kind == MergeItemKind::Plan && c.reason == "plan_not_merged");
    CHECK(planConflict);
    CHECK(staged->proposed.plan.has_value());
    CHECK(envelopeHash(staged->current) == envelopeHash(main.head().envelope));
    CHECK(CODE(commitMerge(main, staged.value(), "x"), "ws.merge.conflicts"));
    return 0;
}

int checkCommitPath() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "merge").take();
    auto main = DocumentBridge::attach(svc).take();
    CHECK(main.edit(song(), "seed").ok());
    CHECK(svc.createBranch("alt", BranchKind::Alternative, "main", Actor::user()).ok());
    auto alt = DocumentBridge::attach(svc, "alt").take();
    Composition a = alt.score();
    a.tracks[0].notes[2].pitch = 29;
    CHECK(alt.edit(a, "alt bass").ok());
    Composition m = main.score();
    m.tracks[1].notes[3].pitch = 95;
    CHECK(main.edit(m, "main lead").ok());
    const std::string altHead = alt.head().revision.id.str();
    auto versionsOf = [&] { return svc.graph().take().size(); };
    const std::size_t before = versionsOf();
    auto staged = stageMerge(svc, "main", "alt", {});
    CHECK(staged.ok() && staged->clean());
    CHECK(staged->currentToken == main.token());
    CHECK(versionsOf() == before);  // staging writes nothing
    CHECK(CODE(commitMerge(alt, staged.value(), "wrong branch"), "ws.bridge.branch"));
    auto done = commitMerge(main, staged.value(), "merge bass from alt");
    CHECK(done.ok());
    CHECK(versionsOf() == before + 1);
    const auto meta = svc.revisionMetadata(done->revision.str()).take();
    CHECK(meta.operation == "merge" && meta.mergeParents.size() == 1 && meta.mergeParents[0].str() == altHead);
    CHECK(main.score().tracks[0].notes[2].pitch == 29 && main.score().tracks[1].notes[3].pitch == 95);
    CHECK(svc.snapshot("alt").take().revision.id.str() == altHead);  // incoming unchanged
    CHECK(svc.verifyGraph(true).take().ok());
    CHECK(CODE(stageMerge(svc, "main", "alt", {}), "ws.merge.nothing"));  // already contained
    // Conflicts block the commit; stale commits are refused.
    Composition a2 = alt.score();
    a2.tracks[1].notes[3].pitch = 20;
    CHECK(alt.edit(a2, "alt lead").ok());
    Composition m2 = main.score();
    m2.tracks[1].notes[3].pitch = 21;
    CHECK(main.edit(m2, "main lead again").ok());
    auto conflicted = stageMerge(svc, "main", "alt", {});
    CHECK(conflicted.ok() && conflicted->conflicts.size() == 1);
    const std::size_t v2 = versionsOf();
    CHECK(CODE(commitMerge(main, conflicted.value(), "x"), "ws.merge.conflicts"));
    CHECK(versionsOf() == v2);
    MergeScope bassOnly;
    bassOnly.tracks = {main.score().tracks[0].id};
    Composition a3 = alt.score();
    a3.tracks[0].notes[5].pitch = 28;
    CHECK(alt.edit(a3, "alt bass 2").ok());
    auto bass = stageMerge(svc, "main", "alt", bassOnly);
    CHECK(bass.ok() && bass->clean());
    Composition m3 = main.score();
    m3.tracks[0].notes[7].pitch = 27;
    CHECK(main.edit(m3, "moved on").ok());
    CHECK(CODE(commitMerge(main, bass.value(), "stale"), "ws.service.stale"));
    CHECK(CODE(stageMerge(svc, "main", "nothing", {}), "ws.merge.unknown"));

    // SC-003: a staged merge that was altered after the review so that it moves a locked note is refused by the service.
    MemoryWorkspaceStore lockedStore;
    auto lockedSvc = WorkspaceService::create(lockedStore, "tampered").take();
    auto person = DocumentBridge::attach(lockedSvc).take();
    CHECK(person.edit(song(), "seed").ok());
    Composition withLock = person.score();
    note(withLock, 1, 0).locked = true;
    CHECK(person.edit(withLock, "lock a note").ok());
    CHECK(lockedSvc.createBranch("alt", BranchKind::Alternative, "main", Actor::user()).ok());
    auto other = DocumentBridge::attach(lockedSvc, "alt").take();
    Composition otherSong = other.score();
    otherSong.tracks[0].notes[2].pitch = 29;
    CHECK(other.edit(otherSong, "alt bass").ok());
    const auto reviewed = stageMerge(lockedSvc, "main", "alt", {});
    CHECK(reviewed.ok() && reviewed->clean());
    StagedMerge tampered = reviewed.value();
    note(tampered.proposed.score, 1, 0).pitch += 1;
    const std::size_t stored = lockedSvc.graph().take().size();
    // The altered note no longer fits its chord (MG-745), so the person approves that finding; the lock still refuses.
    MergeCommitOptions approved;
    approved.acceptSemantic = true;
    CHECK(CODE(commitMerge(person, tampered, "tampered", approved), "ws.service.locked"));
    CHECK(lockedSvc.graph().take().size() == stored);
    CHECK(commitMerge(person, reviewed.value(), "as reviewed").ok());  // only the altered note was in the way
    return 0;
}

// ---- independent oracle over random fork/edit scenarios (note level, whole song) ----
int checkOracle() {
    std::mt19937 rng(384);
    for (int round = 0; round < 300; ++round) {
        const Composition base = song(2, 12);
        Composition cur = base, inc = base;
        auto edit = [&](Composition& c) {
            const int n = 1 + static_cast<int>(rng() % 6);
            for (int e = 0; e < n; ++e) {
                auto& t = c.tracks[rng() % c.tracks.size()];
                if (t.notes.empty()) continue;
                const std::size_t k = rng() % t.notes.size();
                switch (rng() % 3) {
                    case 0: t.notes.erase(t.notes.begin() + static_cast<long>(k)); break;
                    case 1: t.notes[k].pitch = static_cast<int>(30 + rng() % 4); break;
                    default: t.notes[k].velocity = static_cast<int>(60 + rng() % 3); break;
                }
            }
        };
        edit(cur);
        edit(inc);
        const RevisionEnvelope b = env(base);
        auto s = mergeEnvelopes(&b, env(cur), env(inc), {});
        CHECK(s.ok());
        std::set<std::string> conflictIds;
        for (const auto& c : s->conflicts) conflictIds.insert(c.identity);
        for (const auto& t : base.tracks)
            for (const auto& n0 : t.notes) {
                const mg::Note* c = findNote(cur, n0.id);
                const mg::Note* i = findNote(inc, n0.id);
                const mg::Note* r = findNote(s->proposed.score, n0.id);
                const bool cChanged = !c || !(*c == n0);
                const bool iChanged = !i || !(*i == n0);
                const bool same = (!c && !i) || (c && i && *c == *i);
                const bool conflict = cChanged && iChanged && !same;
                CHECK(conflictIds.count(std::to_string(n0.id)) == (conflict ? 1u : 0u));
                if (conflict || !iChanged) {
                    CHECK((c == nullptr) == (r == nullptr));
                    if (c) CHECK(*c == *r);
                } else {  // incoming changed, current unchanged or identical
                    CHECK((i == nullptr) == (r == nullptr));
                    if (i) CHECK(*i == *r);
                }
            }
    }
    return 0;
}

bool onlyHeard(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        if (t.id == id) return mg::hasOnlyPreviewSound(c, t);
    return false;
}

// MG-3552: whether MIDI files name the sound of a track follows the version that changed it.
int checkSoundsForListening() {
    Composition base = song(5);
    for (int k : {0, 1, 2, 3}) mg::markPreviewSound(base, base.tracks[static_cast<std::size_t>(k)]);
    base.tracks[3].locked = true;
    Composition cur = base, inc = base;
    note(cur, 0, 0).pitch = 41;                                             // the current version changed something else
    for (int k : {0, 1, 3}) mg::forgetPreviewSound(inc, inc.tracks[static_cast<std::size_t>(k)]);  // the same sound, now chosen
    mg::markPreviewSound(inc, inc.tracks[4]);                               // "none" chosen
    mg::chooseSound(cur, cur.tracks[2], 40);                                // chosen in the current version only
    mg::Track added = song(1).tracks[0];                                    // a new part of the other version, only heard
    added.id = inc.allocateId();
    for (mg::Note& n : added.notes) n.id = inc.allocateId();
    added.program = 34;
    inc.tracks.push_back(added);
    mg::markPreviewSound(inc, added);

    const RevisionEnvelope b = env(base);
    const auto all = mergeEnvelopes(&b, env(cur), env(inc), {});
    CHECK(all.ok() && all->conflicts.empty());
    const Composition& r = all->proposed.score;
    CHECK(!onlyHeard(r, base.tracks[0].id) && !onlyHeard(r, base.tracks[1].id));
    CHECK(!onlyHeard(r, base.tracks[2].id) && r.tracks[2].id == base.tracks[2].id && r.tracks[2].program == 40);
    CHECK(onlyHeard(r, base.tracks[3].id));  // locked
    CHECK(onlyHeard(r, base.tracks[4].id) && onlyHeard(r, added.id));
    CHECK(std::count(all->applied.begin(), all->applied.end(), "track:" + std::to_string(added.id)) == 1);
    CHECK(std::count(all->applied.begin(), all->applied.end(), "track:" + std::to_string(base.tracks[1].id)) == 1);

    MergeScope first;
    first.tracks = {base.tracks[0].id};
    const auto one = mergeEnvelopes(&b, env(cur), env(inc), first);
    CHECK(one.ok());
    CHECK(!onlyHeard(one->proposed.score, base.tracks[0].id));
    CHECK(onlyHeard(one->proposed.score, base.tracks[1].id));  // not in scope
    return 0;
}

RevisionEnvelope planned(const Composition& c) {
    const char* plan =
        "MGL 1\nCOMPOSITION \"Merge engines\"\nPPQ 480\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\n"
        "TRACK Bass { ENGINE bass_root_fifth; ROLE bass; REGISTER E1..G3 }\n";
    RevisionEnvelope e = env(c);
    e.plan = *mg::mgl::parseText(plan).document;
    e.planState = PlanState::Detached;
    e.detachReason = "test";
    return e;
}

// The same answer to every open conflict.
mg::Result<StagedMerge> answered(const StagedMerge& staged, ConflictChoice choice) {
    std::vector<ConflictResolution> answers;
    for (const ConflictRow& row : conflictRows(staged)) answers.push_back({row.key, choice, std::nullopt});
    return resolveConflicts(staged, answers);
}

// MG-3552: the mark follows the answer of the person to a conflict about the track.
int checkSoundsAfterAnswers() {
    Composition base = song(2);
    for (const mg::Track& t : base.tracks) mg::markPreviewSound(base, t);
    const StableId first = base.tracks[0].id, second = base.tracks[1].id;
    const RevisionEnvelope b = env(base);

    Composition renamed = base, chosen = base;  // one version renames the track, the other one chooses a sound
    renamed.tracks[0].name = "Low part";
    mg::chooseSound(chosen, chosen.tracks[0], 40);
    const auto both = mergeEnvelopes(&b, env(renamed), env(chosen), {});
    CHECK(both.ok() && both->conflicts.size() == 1 && onlyHeard(both->proposed.score, first));
    const auto keep = answered(both.value(), ConflictChoice::KeepCurrent), take = answered(both.value(), ConflictChoice::TakeIncoming);
    const auto before = answered(both.value(), ConflictChoice::TakeBase);
    CHECK(keep.ok() && take.ok() && before.ok());
    CHECK(onlyHeard(keep->proposed.score, first) && onlyHeard(before->proposed.score, first));
    CHECK(!onlyHeard(take->proposed.score, first) && take->proposed.score.tracks[0].program == 40);
    CHECK(take->proposed.score.metadata.count(mg::previewSoundKey(first)) == 0);

    MergeValue typed;  // a name typed by hand starts from the current version
    typed.track = renamed.tracks[0];
    typed.track->notes.clear();
    typed.track->name = "By hand";
    const auto byHand = resolveConflicts(both.value(), {{conflictRows(both.value()).front().key, ConflictChoice::Manual, typed}});
    CHECK(byHand.ok() && byHand->proposed.score.tracks[0].name == "By hand" && onlyHeard(byHand->proposed.score, first));

    // Removed here, given another sound for listening there: the track comes back with the mark, or stays away without one.
    Composition without = base, heard = base;
    without.tracks.pop_back();
    mg::forgetPreviewSound(without, base.tracks[1]);
    heard.tracks[1].program = 50;
    mg::markPreviewSound(heard, heard.tracks[1]);
    const auto gone = mergeEnvelopes(&b, env(without), env(heard), {});
    CHECK(gone.ok() && gone->conflicts.size() == 1);
    const auto back = answered(gone.value(), ConflictChoice::TakeIncoming), away = answered(gone.value(), ConflictChoice::KeepCurrent);
    CHECK(back.ok() && away.ok());
    CHECK(onlyHeard(back->proposed.score, second));
    CHECK(away->proposed.score.tracks.size() == 1 && away->proposed.score.metadata.count(mg::previewSoundKey(second)) == 0);

    // Renamed here, removed there, and the removal is accepted: mark and record go with the track.
    Composition other = base, removed = base;
    other.tracks[1].name = "High part";
    other.metadata[mg::engineRecordKey(second)] = "1-4=contour_arch";
    removed.tracks.pop_back();
    const auto accepted = mergeEnvelopes(&b, env(other), env(removed), {});
    CHECK(accepted.ok() && accepted->conflicts.size() == 1);
    const auto out = answered(accepted.value(), ConflictChoice::TakeIncoming);
    CHECK(out.ok() && out->proposed.score.tracks.size() == 1);
    CHECK(out->proposed.score.metadata.count(mg::previewSoundKey(second)) == 0 && out->proposed.score.metadata.count(mg::engineRecordKey(second)) == 0);
    return 0;
}

// MG-2232: the engine of a bar follows the notes that the person kept in it; a locked bar keeps its engine.
int checkEnginesAfterAnswers() {
    const Composition base = song(1);
    const std::string key = mg::engineRecordKey(base.tracks[0].id);
    const RevisionEnvelope b = planned(base);
    Composition cur = base, inc = base;
    note(cur, 0, 0).pitch = 50;  // both wrote bar 1 again, only the other version bar 2
    cur.metadata[key] = "plan;1-1=bass_walking";
    note(inc, 0, 0).pitch = 55;
    note(inc, 0, 2).pitch = 56;
    inc.metadata[key] = "plan;1-2=bass_pedal";
    const auto both = mergeEnvelopes(&b, planned(cur), planned(inc), {});
    CHECK(both.ok() && both->conflicts.size() == 1);
    const auto keep = answered(both.value(), ConflictChoice::KeepCurrent), take = answered(both.value(), ConflictChoice::TakeIncoming);
    const auto before = answered(both.value(), ConflictChoice::TakeBase);
    CHECK(keep.ok() && take.ok() && before.ok());
    CHECK(keep->proposed.score.metadata.at(key) == "1-1=bass_walking;2-2=bass_pedal;3-4=bass_root_fifth");
    CHECK(take->proposed.score.metadata.at(key) == "1-2=bass_pedal;3-4=bass_root_fifth");
    CHECK(before->proposed.score.metadata.at(key) == "1-1=bass_root_fifth;2-2=bass_pedal;3-4=bass_root_fifth");

    // The other version wrote the same notes of bar 2 with another engine: it counts, but not when a note of the bar is locked.
    Composition same = base;
    same.metadata[key] = "plan;2-2=bass_pedal";
    const auto open = mergeEnvelopes(&b, planned(base), planned(same), {});
    CHECK(open.ok() && open->proposed.score.metadata.at(key) == "1-1=bass_root_fifth;2-2=bass_pedal;3-4=bass_root_fifth");
    Composition locked = base;
    note(locked, 0, 2).locked = true;
    const auto held = mergeEnvelopes(&b, planned(locked), planned(same), {});
    CHECK(held.ok() && held->proposed.score.metadata.count(key) == 0);
    Composition section = base;  // the same with a locked section, and with a lock for the notes of these bars
    section.sections.push_back(mg::Section{"verse", "verse", 1, 1, 0.5, 0.5, true});
    const auto inSection = mergeEnvelopes(&b, planned(section), planned(same), {});
    CHECK(inSection.ok() && inSection->proposed.score.metadata.count(key) == 0);
    Composition region = base;
    mg::RegionLock lock;
    lock.id = "rl2";  // a region lock: an rl id and a reason
    lock.reason = "bar 2 is done";
    lock.start = 1920;
    lock.end = 2 * 1920;
    lock.kinds = mg::kRegionNotes;
    CHECK(mg::setRegionLocks(region, {lock}).ok());
    const auto inRegion = mergeEnvelopes(&b, planned(region), planned(same), {});
    CHECK(inRegion.ok() && inRegion->proposed.score.metadata.count(key) == 0);

    // One note changed by hand here, the whole bar written again there: more notes of the bar are from the other version.
    Composition edited = base, written = base;
    note(edited, 0, 0).pitch = 50;
    note(written, 0, 0).pitch = 55;
    for (mg::Tick start : {480, 1440}) {
        mg::Note n = note(base, 0, 0);
        n.id = written.allocateId();
        n.start = start;
        written.tracks[0].notes.push_back(n);
    }
    written.tracks[0].sortEvents();
    written.metadata[key] = "plan;1-1=bass_pedal";
    const auto mixed = mergeEnvelopes(&b, planned(edited), planned(written), {});
    CHECK(mixed.ok() && mixed->conflicts.size() == 1);
    const auto kept = answered(mixed.value(), ConflictChoice::KeepCurrent);
    CHECK(kept.ok() && note(kept->proposed.score, 0, 0).pitch == 50 && kept->proposed.score.metadata.at(key) == "1-1=bass_pedal;2-4=bass_root_fifth");

    // Renamed there without the plan: nobody knows its engines, so the record of the current version stays.
    Composition renamed = same, recorded = base;
    renamed.tracks[0].name = "Low part";
    recorded.metadata[key] = "plan;1-1=bass_walking";
    const auto unknown = mergeEnvelopes(&b, planned(recorded), planned(renamed), {});
    CHECK(unknown.ok() && unknown->proposed.score.tracks[0].name == "Low part" && unknown->proposed.score.metadata.at(key) == "plan;1-1=bass_walking");
    return 0;
}

const mg::Track* trackIn(const StagedMerge& staged, StableId id) {
    for (const mg::Track& t : staged.proposed.score.tracks)
        if (t.id == id) return &t;
    return nullptr;
}

StagedMerge mergeOf(const Composition& base, const Composition& cur, const Composition& inc, const MergeScope& scope = {}) {
    const RevisionEnvelope b = env(base);
    return mergeEnvelopes(&b, env(cur), env(inc), scope).take();
}

Composition withoutTrack(Composition c, int k) {
    c.tracks.erase(c.tracks.begin() + k);
    return c;
}

// MG-3557: a track that one version removed and the other one changed gives one question, and none about its notes.
int checkOneQuestionPerTrack() {
    const Composition base = song(2), gone = withoutTrack(base, 1);
    const std::string key = "track:" + std::to_string(base.tracks[1].id);
    std::vector<Composition> changed(5, base);
    changed[0].tracks[1].name = "High part";
    changed[1].tracks[1].controls.push_back({480, mg::ControlType::PitchBend, 0, 900});
    note(changed[2], 1, 3).pitch = 80;
    mg::Note added = note(base, 1, 0);
    added.id = changed[3].allocateId();
    added.start = 480;
    changed[3].tracks[1].notes.insert(changed[3].tracks[1].notes.begin() + 1, added);
    changed[4].tracks[1].notes.pop_back();
    const std::vector<std::string> count = {"8 notes", "8 notes", "8 notes", "9 notes", "7 notes"};
    for (std::size_t k = 0; k < changed.size(); ++k) {
        const StagedMerge mine = mergeOf(base, changed[k], gone), theirs = mergeOf(base, gone, changed[k]);
        const auto keeps = conflictRows(mine), brings = conflictRows(theirs);
        CHECK(keeps.size() == 1 && brings.size() == 1);
        CHECK(keeps[0].key == key && keeps[0].reason == "delete_modify" && keeps[0].options.size() == 4);
        CHECK(brings[0].key == key && brings[0].reason == "delete_modify" && brings[0].options.size() == 4);
        CHECK(keeps[0].baseText.ends_with(", 8 notes") && keeps[0].currentText.ends_with(", " + count[k]) && keeps[0].incomingText == "(absent)");
        CHECK(brings[0].baseText.ends_with(", 8 notes") && brings[0].currentText == "(absent)" && brings[0].incomingText.ends_with(", " + count[k]));
        CHECK(*trackIn(mine, base.tracks[1].id) == changed[k].tracks[1] && !trackIn(theirs, base.tracks[1].id));  // so far as it was here
    }
    // No question when the other version left the track as it was.
    const StagedMerge removed = mergeOf(base, base, gone), stays = mergeOf(base, gone, base);
    CHECK(removed.clean() && !trackIn(removed, base.tracks[1].id) && removed.applied.size() == 9);  // the track and its 8 notes
    CHECK(stays.clean() && !trackIn(stays, base.tracks[1].id) && stays.applied.empty());
    // Bar 1 only, and the other version changed a note in bar 2: nothing to ask. A removal takes every bar, so there it counts.
    MergeScope bar;
    bar.begin = 0;
    bar.end = 1920;
    CHECK(mergeOf(base, gone, changed[2], bar).clean());
    CHECK(mergeOf(base, changed[2], gone, bar).conflicts.size() == 1);
    return 0;
}

// MG-3557: the current version renamed or changed the track, the other one removed it.
int checkKeepingATrack() {
    Composition base = song(2);
    base.tracks[1].program = 40;
    base.tracks[1].controls.push_back({480, mg::ControlType::PitchBend, 0, 900});
    const StableId id = base.tracks[1].id;
    const Composition gone = withoutTrack(base, 1);
    Composition renamed = base, edited = base;
    renamed.tracks[1].name = "High part";
    mg::markPreviewSound(renamed, renamed.tracks[1]);
    renamed.metadata[mg::engineRecordKey(id)] = "1-4=contour_arch";
    note(edited, 1, 3).pitch = 80;
    for (const Composition& mine : {renamed, edited}) {
        const StagedMerge staged = mergeOf(base, mine, gone);
        const auto keep = answered(staged, ConflictChoice::KeepCurrent), take = answered(staged, ConflictChoice::TakeIncoming);
        const auto before = answered(staged, ConflictChoice::TakeBase);
        CHECK(keep.ok() && take.ok() && before.ok());
        CHECK(*trackIn(keep.value(), id) == mine.tracks[1] && keep->proposed.score.metadata == mine.metadata);
        CHECK(take->proposed.score.tracks == gone.tracks && take->renumbered.empty());
        CHECK(take->proposed.score.metadata.count(mg::previewSoundKey(id)) == 0 && take->proposed.score.metadata.count(mg::engineRecordKey(id)) == 0);
        CHECK(*trackIn(before.value(), id) == base.tracks[1]);
        CHECK(!onlyHeard(before->proposed.score, id) && before->proposed.score.metadata.count(mg::engineRecordKey(id)) == 0);
        CHECK(before->proposed.score.tracks[1].id == id);  // in its old place
        MergeValue typed;
        typed.track = mine.tracks[1];
        typed.track->notes.clear();
        typed.track->name = "By hand";
        const std::string key = conflictRows(staged).front().key;
        const auto byHand = resolveConflicts(staged, {{key, ConflictChoice::Manual, typed}});
        CHECK(byHand.ok() && trackIn(byHand.value(), id)->name == "By hand" && trackIn(byHand.value(), id)->notes == mine.tracks[1].notes);
        const auto emptied = resolveConflicts(staged, {{key, ConflictChoice::Manual, MergeValue{}}});
        CHECK(emptied.ok() && !trackIn(emptied.value(), id));
    }

    // The other version moved one note of the track to the bass before it removed the track.
    Composition moved = gone;
    const mg::Note travelling = note(base, 1, 2);
    moved.tracks[0].notes.push_back(travelling);
    moved.tracks[0].sortEvents();
    const StagedMerge staged = mergeOf(base, renamed, moved);
    CHECK(staged.conflicts.size() == 1);
    const auto keep = answered(staged, ConflictChoice::KeepCurrent), take = answered(staged, ConflictChoice::TakeIncoming);
    CHECK(keep.ok() && take.ok());
    CHECK(trackIn(keep.value(), id)->notes == base.tracks[1].notes && keep->proposed.score.tracks[0].notes == base.tracks[0].notes);
    CHECK(take->proposed.score.tracks.size() == 1 && take->proposed.score.tracks[0].notes.size() == 9);
    CHECK(findNote(take->proposed.score, travelling.id) && *findNote(take->proposed.score, travelling.id) == travelling);

    // The same, but the person removed the bass, and keeps it removed: the note has no track to go to.
    const auto both = mergeOf(base, withoutTrack(renamed, 0), moved);
    CHECK(both.conflicts.size() == 2);
    std::vector<ConflictResolution> answers;
    for (const ConflictRow& row : conflictRows(both))
        answers.push_back({row.key, row.key == "track:" + std::to_string(id) ? ConflictChoice::TakeIncoming : ConflictChoice::KeepCurrent, std::nullopt});
    const auto none = resolveConflicts(both, answers);
    CHECK(none.ok() && none->proposed.score.tracks.empty());
    const auto all = answered(both, ConflictChoice::TakeIncoming);  // and with the bass it comes along
    CHECK(all.ok() && all->proposed.score.tracks.size() == 1 && all->proposed.score.tracks[0].notes.size() == 9);

    // A note of the bass that the current version moved into the track goes back when the track goes or is as before the split.
    Composition gathered = base;
    const mg::Note visitor = note(base, 0, 1);
    gathered.tracks[0].notes.erase(gathered.tracks[0].notes.begin() + 1);
    gathered.tracks[1].notes.push_back(visitor);
    gathered.tracks[1].sortEvents();
    const StagedMerge guests = mergeOf(base, gathered, gone);
    for (const ConflictChoice choice : {ConflictChoice::TakeIncoming, ConflictChoice::TakeBase}) {
        const auto done = answered(guests, choice);
        CHECK(done.ok() && done->proposed.score.tracks[0].notes == base.tracks[0].notes);
    }

    // Moved out before: the person renamed the track and moved one of its notes to the bass. There it stays with every answer.
    Composition emptier = renamed;
    emptier.tracks[0].notes.push_back(note(base, 1, 2));
    emptier.tracks[0].sortEvents();
    emptier.tracks[1].notes.erase(emptier.tracks[1].notes.begin() + 2);
    const StagedMerge out = mergeOf(base, emptier, gone);
    CHECK(out.conflicts.size() == 1);
    const auto outKeep = answered(out, ConflictChoice::KeepCurrent), outTake = answered(out, ConflictChoice::TakeIncoming);
    const auto outBase = answered(out, ConflictChoice::TakeBase);
    CHECK(outKeep.ok() && outTake.ok() && outBase.ok());
    CHECK(outKeep->proposed.score.tracks == emptier.tracks);
    CHECK(outTake->proposed.score.tracks.size() == 1 && outTake->proposed.score.tracks[0] == emptier.tracks[0]);
    CHECK(outBase->proposed.score.tracks[0] == emptier.tracks[0] && trackIn(outBase.value(), id)->notes.size() == 8);
    CHECK(outBase->renumbered.size() == 1 && outBase->renumbered[0].first == note(base, 1, 2).id);
    const std::string copyText = newNumbersText(outBase.value());  // MG-5351: a copy that an answer brought
    const std::string copyPair = ": " + std::to_string(outBase->renumbered[0].first) + " is now " + std::to_string(outBase->renumbered[0].second);
    CHECK(copyText.rfind("1 note in track " + std::to_string(id) + " (", 0) == 0 && copyText.size() > copyPair.size() &&
          copyText.substr(copyText.size() - copyPair.size()) == copyPair);

    // A locked note: the person can only keep the track.
    Composition locked = base;
    note(locked, 1, 0).locked = true;
    const StagedMerge held = mergeOf(base, locked, gone);
    const auto rows = conflictRows(held);
    CHECK(rows.size() == 1 && rows[0].reason == "locked" && rows[0].options == std::vector<ConflictChoice>{ConflictChoice::KeepCurrent});
    CHECK(CODE(answered(held, ConflictChoice::TakeIncoming), "ws.merge.resolution"));
    const auto safe = answered(held, ConflictChoice::KeepCurrent);
    CHECK(safe.ok() && *trackIn(safe.value(), id) == locked.tracks[1]);
    return 0;
}

// MG-3557: the current version removed the track, the other one renamed or changed it.
int checkBringingATrackBack() {
    Composition base = song(2);
    const StableId id = base.tracks[1].id;
    const Composition gone = withoutTrack(base, 1);
    Composition renamed = base, edited = base;
    renamed.tracks[1].name = "High part";
    renamed.tracks[1].program = 40;
    renamed.tracks[1].controls.push_back({480, mg::ControlType::PitchBend, 0, 900});
    mg::markPreviewSound(renamed, renamed.tracks[1]);
    renamed.metadata[mg::engineRecordKey(id)] = "1-4=contour_arch";
    note(edited, 1, 3).pitch = 80;
    mg::Note added = note(base, 1, 0);
    added.id = edited.allocateId();
    added.start = 480;
    edited.tracks[1].notes.insert(edited.tracks[1].notes.begin() + 1, added);
    for (const Composition& theirs : {renamed, edited}) {
        const StagedMerge staged = mergeOf(base, gone, theirs);
        const auto keep = answered(staged, ConflictChoice::KeepCurrent), take = answered(staged, ConflictChoice::TakeIncoming);
        const auto before = answered(staged, ConflictChoice::TakeBase);
        CHECK(keep.ok() && take.ok() && before.ok());
        CHECK(keep->proposed.score.tracks == gone.tracks && keep->proposed.score.metadata == gone.metadata);
        CHECK(*trackIn(take.value(), id) == theirs.tracks[1] && take->renumbered.empty());  // notes, bends, program and name
        CHECK(*trackIn(before.value(), id) == base.tracks[1]);
        MergeValue typed;
        typed.track = theirs.tracks[1];
        typed.track->notes.clear();
        typed.track->name = "By hand";
        const auto byHand = resolveConflicts(staged, {{conflictRows(staged).front().key, ConflictChoice::Manual, typed}});
        CHECK(byHand.ok() && trackIn(byHand.value(), id)->name == "By hand" && trackIn(byHand.value(), id)->notes == theirs.tracks[1].notes);
        CHECK(onlyHeard(byHand->proposed.score, id) == onlyHeard(theirs, id));
    }
    const auto marked = answered(mergeOf(base, gone, renamed), ConflictChoice::TakeIncoming);
    CHECK(onlyHeard(marked->proposed.score, id) && marked->proposed.score.metadata.at(mg::engineRecordKey(id)) == "1-4=contour_arch");
    // With plans: what the record says is kept, also when the plan here names another engine for the track.
    const RevisionEnvelope b = planned(base);
    Composition recorded = renamed;
    recorded.metadata[mg::engineRecordKey(id)] = "1-2=contour_arch;3-4=chord_pad";
    const auto withPlans = mergeEnvelopes(&b, planned(gone), planned(recorded), {});
    CHECK(withPlans.ok() && withPlans->conflicts.size() == 1);
    const auto engines = answered(withPlans.value(), ConflictChoice::TakeIncoming);
    CHECK(engines.ok() && engines->proposed.score.metadata.at(mg::engineRecordKey(id)) == "1-2=contour_arch;3-4=chord_pad");

    // Both versions added a note after the split, so two notes have the same number. Both stay, one gets a new number.
    Composition mine = gone;
    mg::Note here = note(base, 0, 0);
    here.id = mine.allocateId();
    here.start = 480;
    here.pitch = 45;
    mine.tracks[0].notes.insert(mine.tracks[0].notes.begin() + 1, here);
    CHECK(here.id == added.id);
    const StagedMerge twice = mergeOf(base, mine, edited);
    const auto back = answered(twice, ConflictChoice::TakeIncoming);
    CHECK(back.ok() && back->renumbered.size() == 1 && back->renumbered[0].first == added.id);
    CHECK(back->proposed.score.tracks[0].notes == mine.tracks[0].notes && trackIn(back.value(), id)->notes.size() == 9);
    const mg::Note* again = findNote(back->proposed.score, back->renumbered[0].second);
    CHECK(again && again->start == added.start && again->pitch == added.pitch && again->id != added.id);

    // The person had moved a note of the track to the bass: it stays there, and the track is complete.
    Composition kept = gone;
    kept.tracks[0].notes.push_back(note(base, 1, 2));
    kept.tracks[0].sortEvents();
    const auto copied = answered(mergeOf(base, kept, renamed), ConflictChoice::TakeIncoming);
    CHECK(copied.ok() && copied->proposed.score.tracks[0].notes == kept.tracks[0].notes && copied->renumbered.size() == 1);
    CHECK(trackIn(copied.value(), id)->notes.size() == 8);

    // The other version had moved a note of the bass into the track: it moves, and is not there twice.
    Composition gathered = renamed;
    const mg::Note visitor = note(base, 0, 1);
    gathered.tracks[0].notes.erase(gathered.tracks[0].notes.begin() + 1);
    gathered.tracks[1].notes.push_back(visitor);
    gathered.tracks[1].sortEvents();
    const StagedMerge guests = mergeOf(base, gone, gathered);
    const auto came = answered(guests, ConflictChoice::TakeIncoming), stayed = answered(guests, ConflictChoice::KeepCurrent);
    CHECK(came.ok() && came->renumbered.empty() && came->proposed.score.tracks == gathered.tracks);
    CHECK(stayed.ok() && stayed->proposed.score.tracks == gone.tracks);

    // Moved out before: the other version renamed the track and moved one of its notes to the bass. It is there with every answer.
    Composition emptier = renamed;
    emptier.tracks[0].notes.push_back(note(base, 1, 2));
    emptier.tracks[0].sortEvents();
    emptier.tracks[1].notes.erase(emptier.tracks[1].notes.begin() + 2);
    const StagedMerge out = mergeOf(base, gone, emptier);
    CHECK(out.conflicts.size() == 1);
    const auto outKeep = answered(out, ConflictChoice::KeepCurrent), outTake = answered(out, ConflictChoice::TakeIncoming);
    const auto outBase = answered(out, ConflictChoice::TakeBase);
    CHECK(outKeep.ok() && outTake.ok() && outBase.ok());
    CHECK(outKeep->proposed.score.tracks.size() == 1 && outKeep->proposed.score.tracks[0] == emptier.tracks[0]);
    CHECK(outTake->proposed.score.tracks == emptier.tracks && outTake->renumbered.empty());
    CHECK(outBase->proposed.score.tracks[0] == emptier.tracks[0] && trackIn(outBase.value(), id)->notes.size() == 8);
    CHECK(outBase->renumbered.size() == 1);
    return 0;
}

// ---- MG-3557 amendment 001: notes that were moved between tracks ----

// Note `k` of track `from` goes to track `to`, with its number.
Composition movedNote(Composition c, int from, int k, int to) {
    auto& notes = c.tracks[static_cast<std::size_t>(from)].notes;
    const mg::Note n = notes[static_cast<std::size_t>(k)];
    notes.erase(notes.begin() + k);
    c.tracks[static_cast<std::size_t>(to)].notes.push_back(n);
    c.tracks[static_cast<std::size_t>(to)].sortEvents();
    return c;
}

Composition withoutNote(Composition c, int track, int k) {
    auto& notes = c.tracks[static_cast<std::size_t>(track)].notes;
    notes.erase(notes.begin() + k);
    return c;
}

bool eachNumberOnce(const Composition& c) {
    std::set<StableId> seen;
    for (const mg::Track& t : c.tracks)
        for (const mg::Note& n : t.notes)
            if (!seen.insert(n.id).second) return false;
    return true;
}

// The same note, whatever its number is.
bool holds(const mg::Track* track, mg::Note wanted) {
    if (!track) return false;
    for (const mg::Note& n : track->notes) {
        wanted.id = n.id;
        if (n == wanted) return true;
    }
    return false;
}

std::string trackKey(StableId id) { return "track:" + std::to_string(id); }
std::string noteKey(StableId id) { return "note:" + std::to_string(id); }

// Case A: the current version moved a note from the removed track to one track, the other version moved it to another one or deleted
// it. "Take base" everywhere gives it once, in its old track.
int checkMovedNoteAndBase() {
    const Composition base = song(3);
    const StableId id = base.tracks[1].id;
    const mg::Note x = note(base, 1, 2);
    const Composition here = movedNote(base, 1, 2, 0);
    for (const Composition& there : {movedNote(base, 1, 2, 2), withoutNote(base, 1, 2)})
        for (const bool mineRemoved : {true, false}) {
            const bool deleted = !findNote(there, x.id);
            if (deleted && !mineRemoved) continue;  // then it went with its track, and nobody can tell that it was deleted before
            const StagedMerge staged = mineRemoved ? mergeOf(base, withoutTrack(here, 1), there) : mergeOf(base, here, withoutTrack(there, 1));
            CHECK(staged.conflicts.size() == 2);
            const auto all = answered(staged, ConflictChoice::TakeBase);
            CHECK(all.ok() && eachNumberOnce(all->proposed.score));
            CHECK(all->proposed.score.tracks.size() == 3 && all->renumbered.empty());
            for (const mg::Track& t : base.tracks) CHECK(trackIn(all.value(), t.id)->notes == t.notes);
            CHECK(holds(trackIn(all.value(), id), x));
        }
    return 0;
}

// Case B: the answer about the note says "not there", the answer about the track brings it back.
int checkNoteAnswerBeforeTrack() {
    Composition base = song(3);
    base.tracks[2].locked = true;
    const StableId id = base.tracks[1].id, x = note(base, 1, 2).id;
    const StagedMerge toLocked = mergeOf(base, withoutTrack(base, 1), movedNote(base, 1, 2, 2));
    CHECK(toLocked.conflicts.size() == 2);
    const auto one = resolveConflicts(toLocked, {{trackKey(id), ConflictChoice::TakeBase, std::nullopt}, {noteKey(x), ConflictChoice::KeepCurrent, std::nullopt}});
    CHECK(one.ok() && *trackIn(one.value(), id) == base.tracks[1] && trackIn(one.value(), base.tracks[2].id)->notes == base.tracks[2].notes);

    const Composition open = song(3);
    const StagedMerge deleted = mergeOf(open, withoutNote(open, 1, 2), withoutTrack(movedNote(open, 1, 2, 2), 1));
    CHECK(deleted.conflicts.size() == 2);
    const auto two = resolveConflicts(deleted, {{trackKey(id), ConflictChoice::TakeBase, std::nullopt}, {noteKey(x), ConflictChoice::KeepCurrent, std::nullopt}});
    CHECK(two.ok() && *trackIn(two.value(), id) == open.tracks[1] && eachNumberOnce(two->proposed.score));
    const auto apart = resolveConflicts(deleted, {{trackKey(id), ConflictChoice::KeepCurrent, std::nullopt}, {noteKey(x), ConflictChoice::TakeIncoming, std::nullopt}});
    CHECK(apart.ok() && trackIn(apart.value(), id)->notes.size() == 7 && trackIn(apart.value(), open.tracks[2].id)->notes.size() == 9);
    return 0;
}

// Case C: one track stays, the other one comes back, and both have the note. Tried with the kept track before and after the other one.
int checkTrackKeepsItsNotes() {
    const Composition base = song(3);
    for (const auto& [kept, back] : {std::pair<int, int>{1, 2}, {2, 1}}) {
        const StableId stays = base.tracks[static_cast<std::size_t>(kept)].id, comes = base.tracks[static_cast<std::size_t>(back)].id;
        const mg::Note x = note(base, kept, 2);
        Composition mine = base;
        mine.tracks[static_cast<std::size_t>(kept)].name = "Mine";
        const StagedMerge staged = mergeOf(base, withoutTrack(mine, back), withoutTrack(movedNote(base, kept, 2, back), kept));
        CHECK(staged.conflicts.size() == 2);
        const auto both = resolveConflicts(staged, {{trackKey(stays), ConflictChoice::KeepCurrent, std::nullopt}, {trackKey(comes), ConflictChoice::TakeIncoming, std::nullopt}});
        CHECK(both.ok() && eachNumberOnce(both->proposed.score));
        CHECK(*trackIn(both.value(), stays) == mine.tracks[static_cast<std::size_t>(kept)]);
        CHECK(trackIn(both.value(), comes)->notes.size() == 9 && holds(trackIn(both.value(), comes), x));
        CHECK(both->renumbered.size() == 1 && both->renumbered[0].first == x.id);
        CHECK(findNote(both->proposed.score, both->renumbered[0].second)->start == x.start);
        const auto theirs = answered(staged, ConflictChoice::TakeIncoming);
        CHECK(theirs.ok() && !trackIn(theirs.value(), stays) && theirs->renumbered.empty());
        CHECK(trackIn(theirs.value(), comes)->notes.size() == 9 && findNote(theirs->proposed.score, x.id));
    }
    return 0;
}

// Case D: only bar 1 is merged, and the note left the removed track in bar 4.
int checkBarsAndMovedNotes() {
    const Composition base = song(3);
    const StableId id = base.tracks[1].id, other = base.tracks[2].id;
    const mg::Note x = note(base, 1, 6);
    MergeScope bar;
    bar.begin = 0;
    bar.end = 1920;
    Composition there = movedNote(base, 1, 6, 2);
    there.tracks[1].name = "Theirs";
    const StagedMerge asked = mergeOf(base, withoutTrack(base, 1), there, bar);
    CHECK(asked.conflicts.size() == 1);
    const auto take = answered(asked, ConflictChoice::TakeIncoming);
    CHECK(take.ok() && trackIn(take.value(), id)->notes.size() == 7 && trackIn(take.value(), other)->notes.size() == 9);
    CHECK(findNote(take->proposed.score, x.id));
    // The same when the other version did nothing else with the track.
    const StagedMerge onlyMoved = mergeOf(base, withoutTrack(base, 1), movedNote(base, 1, 6, 2), bar);
    CHECK(onlyMoved.conflicts.size() == 1 && conflictRows(onlyMoved)[0].key == trackKey(id));
    const auto there2 = answered(onlyMoved, ConflictChoice::TakeIncoming);
    CHECK(there2.ok() && trackIn(there2.value(), id)->notes.size() == 7 && trackIn(there2.value(), other)->notes.size() == 9);
    const StagedMerge silent = mergeOf(base, base, withoutTrack(there, 1), bar);
    CHECK(silent.clean() && !trackIn(silent, id) && trackIn(silent, other)->notes.size() == 9 && findNote(silent.proposed.score, x.id));
    // A note that moved between two other tracks outside the bars stays where it is.
    const StagedMerge outside = mergeOf(base, base, withoutTrack(movedNote(base, 0, 6, 2), 1), bar);
    CHECK(outside.clean() && trackIn(outside, base.tracks[0].id)->notes == base.tracks[0].notes);
    return 0;
}

// Case E: next to locked music only the answers that work are offered.
int checkOnlyUsableAnswers() {
    using C = ConflictChoice;
    Composition base = song(3);
    base.tracks[2].locked = true;
    const StableId id = base.tracks[1].id;
    Composition named = base;
    named.tracks[1].name = "Mine";
    for (const Composition& mine : {base, named}) {  // without another change there was no question before, and the note was lost
        const StagedMerge staged = mergeOf(base, mine, withoutTrack(movedNote(base, 1, 2, 2), 1));
        const auto rows = conflictRows(staged);
        CHECK(rows.size() == 1 && rows[0].key == trackKey(id) && rows[0].reason == "locked");
        CHECK(rows[0].options == std::vector<C>({C::KeepCurrent, C::TakeBase}));
        for (const C choice : rows[0].options) {
            const auto done = answered(staged, choice);
            CHECK(done.ok() && trackIn(done.value(), id)->notes == base.tracks[1].notes);
        }
        CHECK(CODE(answered(staged, C::TakeIncoming), "ws.merge.resolution"));
    }

    const Composition open = song(2);
    Composition gone = withoutTrack(open, 1);
    mg::RegionLock lock;
    lock.id = "rl1";
    lock.start = 0;
    lock.end = 1920;
    lock.reason = "approved";
    CHECK(mg::setRegionLocks(gone, {lock}).ok());
    Composition theirs = open;
    theirs.tracks[1].name = "Theirs";
    const auto none = conflictRows(mergeOf(open, gone, theirs));
    CHECK(none.size() == 1 && none[0].options == std::vector<C>{C::KeepCurrent});
    theirs.tracks[1].notes.erase(theirs.tracks[1].notes.begin(), theirs.tracks[1].notes.begin() + 2);  // nothing in the locked bar
    const StagedMerge later = mergeOf(open, gone, theirs);
    const auto some = conflictRows(later);
    CHECK(some.size() == 1 && some[0].options == std::vector<C>({C::KeepCurrent, C::TakeIncoming, C::Manual}));
    const auto done = answered(later, C::TakeIncoming);
    CHECK(done.ok() && *trackIn(done.value(), open.tracks[1].id) == theirs.tracks[1]);

    // The other version removed a track with locked music that nobody changed: one question, and every offered answer keeps it.
    Composition lockedTrack = open, lockedNote = open, lockedBar = open;
    lockedTrack.tracks[1].locked = true;
    note(lockedNote, 1, 3).locked = true;
    CHECK(mg::setRegionLocks(lockedBar, {lock}).ok());
    Composition lockedPedal = open;  // only a pedal in the locked bar, no note
    lockedPedal.tracks[1].notes.erase(lockedPedal.tracks[1].notes.begin(), lockedPedal.tracks[1].notes.begin() + 2);
    mg::ControlEvent pedal;
    pedal.tick = 480;
    pedal.a = 64;  // sustain pedal
    pedal.b = 127;
    lockedPedal.tracks[1].controls.push_back(pedal);
    mg::RegionLock controls = lock;
    controls.kinds = mg::kRegionControls;
    CHECK(mg::setRegionLocks(lockedPedal, {controls}).ok());
    for (const Composition& here : {lockedTrack, lockedNote, lockedBar, lockedPedal}) {
        const StagedMerge staged = mergeOf(here, here, withoutTrack(here, 1));
        const auto asked = conflictRows(staged);
        CHECK(asked.size() == 1 && asked[0].key == trackKey(open.tracks[1].id) && asked[0].reason == "locked");
        CHECK(std::find(asked[0].options.begin(), asked[0].options.end(), C::TakeIncoming) == asked[0].options.end());
        for (const C choice : asked[0].options) {
            const auto kept = answered(staged, choice);
            CHECK(kept.ok() && *trackIn(kept.value(), open.tracks[1].id) == here.tracks[1]);
        }
    }

    // One note that both versions moved out of a bar, which the current version locked afterwards: it cannot go back there.
    Composition mine = open, other = open;
    note(mine, 1, 0).start = 5000;
    mine.tracks[1].sortEvents();
    note(other, 1, 0).start = 6000;
    other.tracks[1].sortEvents();
    CHECK(mg::setRegionLocks(mine, {lock}).ok());
    const StagedMerge moved = mergeOf(open, mine, other);
    const auto single = conflictRows(moved);
    CHECK(single.size() == 1 && single[0].options == std::vector<C>({C::KeepCurrent, C::TakeIncoming, C::Manual}));
    for (const C choice : {C::KeepCurrent, C::TakeIncoming}) CHECK(answered(moved, choice).ok());
    return 0;
}

// Amendment 002: "take base" is not offered, a typed value is. What was typed is checked.
int checkTypedValueNextToLocks() {
    const Composition base = song(2);
    Composition mine = base, other = base;
    note(mine, 1, 0).start = 5000;
    note(other, 1, 0).start = 6000;
    mine.tracks[1].sortEvents();
    other.tracks[1].sortEvents();
    mg::RegionLock lock;
    lock.id = "rl1";
    lock.start = 0;
    lock.end = 1920;
    lock.reason = "approved";
    CHECK(mg::setRegionLocks(mine, {lock}).ok());
    const StagedMerge staged = mergeOf(base, mine, other);
    const StableId x = note(base, 1, 0).id;
    MergeValue typed;
    typed.note = *findNote(mine, x);
    typed.noteTrack = base.tracks[1].id;
    typed.note->start = 7000;
    const auto fits = resolveConflicts(staged, {{noteKey(x), ConflictChoice::Manual, typed}});
    CHECK(fits.ok() && findNote(fits->proposed.score, x)->start == 7000);
    typed.note->start = 100;
    CHECK(CODE(resolveConflicts(staged, {{noteKey(x), ConflictChoice::Manual, typed}}), "ws.merge.locked"));
    return 0;
}

// A-002: the answer about a note puts it into a track, and the answer about that track has no such note.
int checkNoteAgainstTrackAnswer() {
    const Composition base = song(3);
    const StableId id = base.tracks[1].id, x = note(base, 1, 2).id;
    const StagedMerge staged = mergeOf(base, withoutTrack(movedNote(base, 1, 2, 0), 1), movedNote(base, 1, 2, 2));
    for (const ConflictChoice track : {ConflictChoice::KeepCurrent, ConflictChoice::TakeIncoming}) {
        const auto done = resolveConflicts(staged, {{trackKey(id), track, std::nullopt}, {noteKey(x), ConflictChoice::TakeBase, std::nullopt}});
        CHECK(CODE(done, "ws.merge.resolution"));
        CHECK(done.error().message.find("note " + std::to_string(x)) != std::string::npos);
        CHECK(done.error().message.find("'" + base.tracks[1].name + "'") != std::string::npos);
    }
    return 0;
}

// MG-3557: 300 made-up pairs of versions with one removed track. Both versions also move notes between tracks, the other one changes the
// track as well. The expected result is read from the chosen version only.
int checkRemovedTracksAgainstOracle() {
    std::mt19937 rng(3557);
    const auto pick = [&](std::size_t n) { return static_cast<int>(rng() % n); };
    int withMoves = 0;
    for (int round = 0; round < 300; ++round) {
        const Composition base = song(3, 10);
        const int removed = pick(3);
        const StableId id = base.tracks[static_cast<std::size_t>(removed)].id;
        const auto moveSome = [&](Composition c) {
            for (int m = pick(4); m > 0; --m) {
                const int from = pick(3), to = (from + 1 + pick(2)) % 3;
                c = movedNote(c, from, pick(c.tracks[static_cast<std::size_t>(from)].notes.size()), to);
                ++withMoves;
            }
            return c;
        };
        const Composition gone = withoutTrack(moveSome(base), removed);
        Composition changed = moveSome(base);
        mg::Track& t = changed.tracks[static_cast<std::size_t>(removed)];
        t.name = "Renamed";
        for (int e = pick(4); e > 0; --e) {
            const int k = pick(t.notes.size());
            if (rng() % 3 == 0) {
                t.notes.erase(t.notes.begin() + k);
            } else if (rng() % 2) {
                t.notes[static_cast<std::size_t>(k)].pitch = 100 + pick(4);
            } else {
                mg::Note n = t.notes[static_cast<std::size_t>(k)];
                n.id = changed.allocateId();
                n.pitch = 110;
                t.notes.push_back(n);
                t.sortEvents();
            }
        }
        const bool mine = rng() % 2 == 0;  // which of the two is the current version
        const Composition &current = mine ? changed : gone, &incoming = mine ? gone : changed;
        const StagedMerge staged = mergeOf(base, current, incoming);
        for (const ConflictChoice choice : {ConflictChoice::KeepCurrent, ConflictChoice::TakeIncoming, ConflictChoice::TakeBase}) {
            const auto done = answered(staged, choice);
            CHECK(done.ok() && eachNumberOnce(done->proposed.score));
            const Composition& chosen = choice == ConflictChoice::KeepCurrent ? current : choice == ConflictChoice::TakeIncoming ? incoming : base;
            const Composition& other = choice == ConflictChoice::KeepCurrent ? incoming : current;
            const auto inChosen = std::find_if(chosen.tracks.begin(), chosen.tracks.end(), [&](const mg::Track& x) { return x.id == id; });
            const mg::Track* result = trackIn(done.value(), id);
            CHECK((inChosen != chosen.tracks.end()) == (result != nullptr));
            if (result) CHECK(result->notes.size() == inChosen->notes.size());
            // Amendment 002: a note is where one of the versions has it, or it is a copy with a new number in the track that came as a
            // whole, and then the note itself is in another track.
            const std::map<StableId, StableId> copies(done->renumbered.begin(), done->renumbered.end());
            std::size_t found = 0;
            for (const mg::Track& place : done->proposed.score.tracks)
                for (const mg::Note& n : place.notes) {
                    bool known = false;
                    for (const Composition* version : {&base, &current, &incoming})
                        for (const mg::Track& from : version->tracks)
                            known = known || (from.id == place.id && std::find(from.notes.begin(), from.notes.end(), n) != from.notes.end());
                    if (known) continue;
                    ++found;
                    const auto copy = std::find_if(copies.begin(), copies.end(), [&](const auto& pair) { return pair.second == n.id; });
                    CHECK(place.id == id && copy != copies.end());
                    const bool twiceInTrack = std::any_of(place.notes.begin(), place.notes.end(), [&](const mg::Note& other) { return other.id == copy->first; });
                    CHECK(findNote(done->proposed.score, copy->first) && !twiceInTrack);
                }
            CHECK(found == copies.size());
            for (const mg::Track& from : chosen.tracks)
                for (const mg::Note& n : from.notes) {
                    if (holds(trackIn(done.value(), from.id), n)) continue;
                    // Only a note that the chosen version left alone may be missing here: another version moved or deleted it.
                    const auto old = std::find_if(base.tracks.begin(), base.tracks.end(), [&](const mg::Track& x) { return x.id == from.id; });
                    const bool leftAlone = std::find(old->notes.begin(), old->notes.end(), n) != old->notes.end();
                    CHECK(from.id != id && leftAlone);
                    const bool deleted = !findNote(other, n.id) || (choice == ConflictChoice::TakeBase && !findNote(incoming, n.id));
                    CHECK(deleted || findNote(done->proposed.score, n.id));
                }
        }
    }
    CHECK(withMoves > 300);
    return 0;
}

// ---- MG-3559: what two versions each added stays separate ----

// A new track at the end, with its own numbers: the track first, then its notes.
mg::Track& addTrack(Composition& c, const std::string& name, int notes, int pitch, int channel) {
    mg::Track t;
    t.id = c.allocateId();
    t.name = name;
    t.channel = channel;
    t.program = pitch;
    for (int i = 0; i < notes; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 240;
        n.pitch = pitch + i % 5;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c.tracks.back();
}

const mg::Track* named(const Composition& c, const std::string& name) {
    const mg::Track* found = nullptr;
    for (const mg::Track& t : c.tracks)
        if (t.name == name) {
            if (found) return nullptr;  // there must be one
            found = &t;
        }
    return found;
}

// The same track, whatever the numbers and the channel are.
bool sameMusic(const mg::Track* a, mg::Track b) {
    if (!a || a->notes.size() != b.notes.size()) return false;
    b.id = a->id;
    b.channel = a->channel;
    for (std::size_t i = 0; i < b.notes.size(); ++i) b.notes[i].id = a->notes[i].id;
    return *a == b;
}

mg::ControlEvent bendAt(mg::Tick tick, int value) {
    mg::ControlEvent e;
    e.tick = tick;
    e.type = mg::ControlType::PitchBend;
    e.b = value;
    return e;
}

StableId newNumber(const StagedMerge& staged, StableId old) {
    for (const auto& [from, to] : staged.renumbered)
        if (from == old) return to;
    return 0;
}

int checkNewNumbersAreFollowed() {
    Composition c = song(2);
    const StableId bass = c.tracks[0].id, lead = c.tracks[1].id, first = note(c, 1, 0).id;
    mg::markPreviewSound(c, c.tracks[1]);
    c.metadata[mg::engineRecordKey(lead)] = "1-4=chord_pad";
    c.metadata[mg::engineRecordKey(bass)] = "1-4=bass_pedal";
    c.metadata["other"] = std::to_string(lead);
    mg::RegionLock lock;
    lock.id = "rl1";
    lock.start = 0;
    lock.end = 1920;
    lock.tracks = {bass, lead};
    lock.reason = "approved";
    CHECK(mg::setRegionLocks(c, {lock}).ok());
    const RevisionEnvelope changed = withNumbers(env(c), {{lead, 900}, {first, 901}});
    const Composition& now = changed.score;
    CHECK(now.tracks[1].id == 900 && note(now, 1, 0).id == 901 && note(now, 1, 1).id == note(c, 1, 1).id && now.nextId == 902);
    CHECK(mg::hasOnlyPreviewSound(now, now.tracks[1]) && now.metadata.count(mg::previewSoundKey(lead)) == 0);
    CHECK(now.metadata.at(mg::engineRecordKey(900)) == "1-4=chord_pad" && now.metadata.count(mg::engineRecordKey(lead)) == 0);
    CHECK(now.metadata.at(mg::engineRecordKey(bass)) == "1-4=bass_pedal" && now.metadata.at("other") == std::to_string(lead));
    CHECK(mg::regionLocksOf(now).value().size() == 1 && mg::regionLocksOf(now).value()[0].tracks == std::vector<StableId>({bass, 900}));
    CHECK(validateEnvelope(changed).ok());
    // Two tracks that change places take their facts along.
    const Composition swapped = withNumbers(env(c), {{lead, bass}, {bass, lead}}).score;
    CHECK(swapped.metadata.at(mg::engineRecordKey(bass)) == "1-4=chord_pad" && swapped.metadata.at(mg::engineRecordKey(lead)) == "1-4=bass_pedal");
    return 0;
}

int checkRememberedNumbersText() {
    Composition c = song(1);
    c.nextId = 100;
    CHECK(rememberedNumbers(c).empty());
    const RememberedNumbers two{{"rev_a", {{5, 50}, {6, 51}, {7, 52}, {9, 60}}}, {"rev_b", {}}};
    rememberNumbers(c, two);
    CHECK(rememberedNumbers(c) == two);
    CHECK(c.metadata.at(kMergeNumbersKey) == "{\"rev_a\":[[5,50,3],[9,60,1]],\"rev_b\":[]}");
    rememberNumbers(c, {});
    CHECK(c.metadata.count(kMergeNumbersKey) == 0);
    for (const char* bad : {"", "nonsense", "[]", "{\"rev_a\":5}", "{\"rev_a\":[[1,2]]}", "{\"rev_a\":[[1,2,-3]]}", "{\"rev_a\":[[1,2,99999999999]]}", "{\"rev_a\":[[0,2,1]]}"}) {
        c.metadata[kMergeNumbersKey] = bad;
        CHECK(rememberedNumbers(c).empty());
    }
    return 0;
}

// Each text can be read but cannot be right. The good entry beside it still counts.
int checkRememberedNumbersThatCannotBeRight() {
    Composition c = song(1);
    c.nextId = 100;
    const auto only = [&](const std::string& ranges) {
        c.metadata[kMergeNumbersKey] = "{\"rev_bad\":" + ranges + ",\"rev_good\":[[5,50,2]]}";
        return rememberedNumbers(c) == RememberedNumbers{{"rev_good", {{5, 50}, {6, 51}}}};
    };
    CHECK(only("[[5,60,3],[20,62,1]]"));                  // 62 twice
    CHECK(only("[[5,100,1]]") && only("[[5,98,3]]"));     // the song has no number 100 yet
    CHECK(only("[[9223372036854775807,50,2]]"));          // beyond the largest number
    CHECK(only("[[5,9223372036854775807,2]]"));
    CHECK(only("[[5,60,2],[6,70,1]]"));                   // 6 twice
    c.nextId = 40000000;
    CHECK(only("[[1,1000000,600000],[700000,2000000,600000]]"));  // more than 1,000,000 numbers in one entry
    std::string many = "{";
    for (int k = 0; k < 30; ++k) many += (k ? "," : "") + std::string("\"rev_") + std::to_string(10 + k) + "\":[[1,2,100000]]";
    c.metadata[kMergeNumbersKey] = many + "}";
    std::size_t total = 0;
    for (const auto& [version, numbers] : rememberedNumbers(c)) total += numbers.size();
    CHECK(total == 1000000);  // the first ten entries
    return 0;
}

// The organ was left out of a merge and has a remembered number here. A track of a third version that happens to have that number gets
// another one, so that the organ can still come later.
int checkLeftOutNumberIsNotGivenAway() {
    Composition base = song(2);
    Composition here = base, there = base;
    here.nextId += 20;
    rememberNumbers(here, {{"rev_x", {{there.nextId, base.nextId + 10}}}});
    there.nextId += 10;
    addTrack(there, "Flute", 3, 72, 6);
    const StagedMerge staged = mergeOf(base, here, there);
    const mg::Track* flute = named(staged.proposed.score, "Flute");
    CHECK(staged.clean() && sameMusic(flute, there.tracks[2]) && flute->id >= here.nextId);
    for (const mg::Note& n : flute->notes) CHECK(n.id >= here.nextId);
    return 0;
}

int checkBothAddedATrack() {
    const Composition base = song(2);
    Composition strings = base, organ = base;
    mg::Track& s = addTrack(strings, "Strings", 8, 48, 4);
    s.controls = {bendAt(480, 100)};
    strings.metadata[mg::engineRecordKey(s.id)] = "1-4=contour_arch";
    mg::Track& o = addTrack(organ, "Organ", 6, 19, 5);
    o.controls = {bendAt(960, -200), bendAt(1920, 0)};
    mg::markPreviewSound(organ, o);
    organ.metadata[mg::engineRecordKey(o.id)] = "1-2=chord_pad";
    CHECK(s.id == o.id);
    for (const bool stringsHere : {true, false}) {
        const Composition &here = stringsHere ? strings : organ, &there = stringsHere ? organ : strings;
        const StagedMerge staged = mergeOf(base, here, there);
        const Composition& song = staged.proposed.score;
        CHECK(staged.clean() && song.tracks.size() == 4 && eachNumberOnce(song));
        const mg::Track *mine = named(song, here.tracks[2].name), *came = named(song, there.tracks[2].name);
        CHECK(mine && *mine == here.tracks[2]);  // keeps its numbers
        CHECK(sameMusic(came, there.tracks[2]) && came->channel == there.tracks[2].channel);
        CHECK(came->id == newNumber(staged, there.tracks[2].id));
        std::size_t inUse = 0;
        for (const mg::Note& n : there.tracks[2].notes) {
            const bool used = findNote(here, n.id) != nullptr;
            inUse += used;
            CHECK(newNumber(staged, n.id) == 0 ? !used && findNote(song, n.id) : used && findNote(song, newNumber(staged, n.id)));
        }
        CHECK(inUse == 6 && staged.renumbered.size() == 7);
        CHECK(mg::hasOnlyPreviewSound(song, *named(song, "Organ")) && !mg::hasOnlyPreviewSound(song, *named(song, "Strings")));
        CHECK(song.metadata.at(mg::engineRecordKey(named(song, "Organ")->id)) == "1-2=chord_pad");
        CHECK(song.metadata.at(mg::engineRecordKey(named(song, "Strings")->id)) == "1-4=contour_arch");
        // The same with a plan in all versions.
        const RevisionEnvelope b = planned(base);
        const auto withPlan = mergeEnvelopes(&b, planned(here), planned(there), {});
        CHECK(withPlan.ok() && withPlan->clean());
        const Composition& second = withPlan->proposed.score;
        CHECK(second.metadata.at(mg::engineRecordKey(named(second, "Organ")->id)) == "1-2=chord_pad");
        CHECK(second.metadata.at(mg::engineRecordKey(named(second, "Strings")->id)) == "1-4=contour_arch");
    }
    return 0;
}

// Tracks and notes count on the same numbers.
int checkTrackMeetsNote() {
    const Composition base = song(2);
    Composition track = base, notes = base;
    addTrack(track, "Organ", 3, 60, 5);
    for (int i = 0; i < 4; ++i) {
        mg::Note n;
        n.id = notes.allocateId();
        n.start = 100 + 960 * i;
        n.duration = 60;
        n.pitch = 90 + i;
        notes.tracks[0].notes.push_back(n);
    }
    notes.tracks[0].sortEvents();
    CHECK(findNote(notes, track.tracks[2].id));
    for (const bool trackHere : {true, false}) {
        const StagedMerge staged = trackHere ? mergeOf(base, track, notes) : mergeOf(base, notes, track);
        const Composition& song = staged.proposed.score;
        CHECK(staged.clean() && eachNumberOnce(song) && song.tracks.size() == 3);
        CHECK(named(song, "Bass")->notes.size() == 12 && sameMusic(named(song, "Organ"), track.tracks[2]));
        for (const mg::Note& n : notes.tracks[0].notes) CHECK(holds(named(song, "Bass"), n));
        CHECK(*named(song, trackHere ? "Organ" : "Bass") == (trackHere ? track.tracks[2] : notes.tracks[0]));
    }
    // A new note with a number in use, in locked music: a question, and the rest is merged.
    Composition locked = track;
    locked.tracks[0].locked = true;
    notes.tracks[1].name = "Theirs";
    const StagedMerge held = mergeOf(base, locked, notes);
    CHECK(held.conflicts.size() == 4 && named(held.proposed.score, "Theirs"));
    for (const ConflictRow& row : conflictRows(held))
        CHECK(row.reason == "locked" && row.options == std::vector<ConflictChoice>{ConflictChoice::KeepCurrent});
    const auto kept = answered(held, ConflictChoice::KeepCurrent);
    CHECK(kept.ok() && named(kept->proposed.score, "Bass")->notes == base.tracks[0].notes);
    return 0;
}

int checkChannelsOfAddedTracks() {
    const Composition base = song(2);  // channels 0 and 1
    const auto merged = [&](int here, int there, const Composition& from) {
        Composition a = from, b = from;
        addTrack(a, "Mine", 3, 60, here);
        addTrack(b, "Theirs", 3, 60, there);
        const StagedMerge staged = mergeOf(from, a, b);
        const Composition& song = staged.proposed.score;
        const bool both = staged.clean() && named(song, "Mine") && named(song, "Theirs") && named(song, "Mine")->channel == here;
        return both ? named(song, "Theirs")->channel : -1;
    };
    CHECK(merged(5, 5, base) == 2 && merged(5, 6, base) == 6);
    CHECK(merged(9, 9, base) == 9);  // drums
    CHECK(merged(5, 1, base) == 1);  // shares the channel of an older track, as that version wanted
    Composition full = base;
    for (int channel = 2; channel < 16; ++channel)
        if (channel != 9) addTrack(full, "Part" + std::to_string(channel), 1, 60, channel);
    CHECK(merged(5, 5, full) == 5);  // none free
    Composition almost = base;
    for (int channel = 2; channel < 15; ++channel)
        if (channel != 9 && channel != 5) addTrack(almost, "Part" + std::to_string(channel), 1, 60, channel);
    CHECK(merged(5, 5, almost) == 15);  // never the drum channel
    return 0;
}

int checkOneSidedAdditionsStayAsTheyWere() {
    const Composition base = song(2);
    Composition added = base, edited = base;
    addTrack(added, "Organ", 6, 60, 1);  // on the channel of an older track
    note(edited, 0, 2).pitch = 33;
    Composition expected = added;
    note(expected, 0, 2).pitch = 33;
    for (const bool addedHere : {true, false}) {
        const StagedMerge staged = addedHere ? mergeOf(base, added, edited) : mergeOf(base, edited, added);
        CHECK(staged.clean() && staged.renumbered.empty() && staged.numbers.empty());
        CHECK(envelopeHash(staged.proposed) == envelopeHash(env(expected)));
    }
    return 0;
}

int checkAddedTrackOfAPartialMerge() {
    const Composition base = song(2);
    Composition here = base, there = base;
    addTrack(here, "Strings", 8, 48, 4);
    const StableId organ = addTrack(there, "Organ", 6, 60, 5).id;
    addTrack(there, "Flute", 4, 72, 6);
    MergeScope one;
    one.tracks = {organ};  // the number of the strings here
    const StagedMerge staged = mergeOf(base, here, there, one);
    const Composition& song = staged.proposed.score;
    CHECK(staged.clean() && song.tracks.size() == 4 && !named(song, "Flute"));
    CHECK(*named(song, "Strings") == here.tracks[2] && sameMusic(named(song, "Organ"), there.tracks[2]));
    for (const auto& [from, to] : staged.renumbered) CHECK(from < there.tracks[3].id && (named(song, "Organ")->id == to || findNote(song, to)));
    return 0;
}

// MG-5351: the pairs of old and new number as a text for the person.
int checkNewNumbersText() {
    const Composition base = song(2);
    Composition here = base, there = base;
    addTrack(here, "Strings", 8, 48, 4);
    const mg::Track organ = addTrack(there, "Organ", 6, 60, 5);
    const StagedMerge many = mergeOf(base, here, there);
    const auto pairOf = [](const StagedMerge& s, StableId old) { return std::to_string(old) + " is now " + std::to_string(newNumber(s, old)); };
    const std::string track = "track " + std::to_string(newNumber(many, organ.id));
    std::string want = "track " + std::to_string(organ.id) + " (Organ) is now " + track + "; 6 notes in " + track + " (Organ), bars 1-2: ";
    for (int i = 0; i < 5; ++i) want += pairOf(many, organ.notes[static_cast<std::size_t>(i)].id) + ", ";
    CHECK(many.renumbered.size() == 7 && newNumbersText(many) == want + "and 1 more");

    Composition one = base, two = base;
    addTrack(one, "Strings", 8, 48, 4);
    const mg::Track plain = addTrack(two, "", 1, 60, 5);
    const StagedMerge few = mergeOf(base, one, two);
    const std::string number = "track " + std::to_string(newNumber(few, plain.id));
    CHECK(newNumbersText(few) == "track " + std::to_string(plain.id) + " is now " + number + "; 1 note in " + number + ", bar 1: " + pairOf(few, plain.notes[0].id));
    CHECK(newNumbersText(mergeOf(base, base, there)).empty());
    return 0;
}

int checkSameTrackInBoth() {
    Composition base = song(2);
    addTrack(base, "Organ", 6, 60, 5);
    Composition here = base, there = base;
    note(here, 2, 0).pitch = 70;
    note(there, 2, 1).pitch = 71;
    const StagedMerge old = mergeOf(base, here, there);  // added before the split: one track with both changes
    CHECK(old.clean() && old.proposed.score.tracks.size() == 3 && old.numbers.empty());
    CHECK(note(old.proposed.score, 2, 0).pitch == 70 && note(old.proposed.score, 2, 1).pitch == 71);

    const Composition start = song(2);
    Composition first = start, second = start;
    addTrack(first, "Organ", 6, 60, 5);
    addTrack(second, "Organ", 6, 60, 5);
    const StagedMerge equal = mergeOf(start, first, second);
    CHECK(equal.clean() && equal.numbers.empty() && envelopeHash(equal.proposed) == envelopeHash(env(first)));
    note(second, 2, 3).pitch = 99;  // one note is different
    const StagedMerge two = mergeOf(start, first, second);
    CHECK(two.clean() && two.proposed.score.tracks.size() == 4 && eachNumberOnce(two.proposed.score));
    CHECK(two.proposed.score.tracks[2] == first.tracks[2] && sameMusic(&two.proposed.score.tracks[3], second.tracks[2]));
    return 0;
}

// 300 made-up pairs: both versions add tracks and notes and change old notes of their own track. The expected song is the music of both.
int checkAdditionsAgainstOracle() {
    std::mt19937 rng(3559);
    const auto pick = [&](int n) { return static_cast<int>(rng() % static_cast<unsigned>(n)); };
    for (int round = 0; round < 300; ++round) {
        const Composition base = song(2, 6);
        std::vector<std::pair<std::string, mg::Note>> expected;  // name of the track and the note
        const auto extend = [&](int own, const std::string& who) {
            Composition c = base;
            for (int step = 1 + pick(5); step > 0; --step) {
                if (pick(2) == 0) {
                    addTrack(c, who + std::to_string(step), 1 + pick(6), 40 + pick(40), 2 + pick(5));
                } else {
                    mg::Note n;
                    n.id = c.allocateId();
                    n.start = pick(7000);
                    n.duration = 50;
                    n.pitch = own ? 100 + pick(9) : 20 + pick(9);
                    auto& t = c.tracks[static_cast<std::size_t>(pick(2))];
                    t.notes.push_back(n);
                    t.sortEvents();
                }
            }
            note(c, own, pick(3)).velocity = 33;  // the own track only, so there is no question
            for (const mg::Track& t : c.tracks)
                for (const mg::Note& n : t.notes)
                    if (n.id >= base.nextId) expected.emplace_back(t.name, n);
            return c;
        };
        const Composition here = extend(0, "Mine"), there = extend(1, "Theirs");
        const StagedMerge staged = mergeOf(base, here, there);
        const Composition& song = staged.proposed.score;
        CHECK(staged.clean() && eachNumberOnce(song) && validateEnvelope(staged.proposed).ok());
        CHECK(song.tracks.size() == here.tracks.size() + there.tracks.size() - base.tracks.size());
        std::size_t notes = 0;
        for (const mg::Track& t : song.tracks) notes += t.notes.size();
        CHECK(notes == 12 + expected.size());
        for (const auto& [track, n] : expected) CHECK(holds(named(song, track), n));
        for (const mg::Track& t : here.tracks)
            for (const mg::Note& n : t.notes) CHECK(n.id < base.nextId || *findNote(song, n.id) == n);  // here the numbers stay
    }
    return 0;
}

mg::Result<CommitResult> mergeInto(DocumentBridge& bridge, WorkspaceService& svc, const std::string& target, const std::string& source,
                                   const MergeScope& scope = {}) {
    auto staged = stageMerge(svc, target, source, scope);
    if (!staged.ok()) return staged.error();
    return commitMerge(bridge, staged.value(), source + " into " + target);
}

int checkMergeAgain() {
    for (const bool leftOut : {false, true}) {
        MemoryWorkspaceStore store;
        auto svc = WorkspaceService::create(store, "again").take();
        auto main = DocumentBridge::attach(svc).take();
        CHECK(main.edit(song(), "seed").ok());
        CHECK(svc.createBranch("idea", BranchKind::Alternative, "main", Actor::user()).ok());
        auto idea = DocumentBridge::attach(svc, "idea").take();
        Composition m = main.score(), i = idea.score();
        addTrack(m, "Strings", 8, 48, 4);
        addTrack(i, "Organ", 6, 60, 5);
        note(i, 0, 1).pitch = 37;
        CHECK(main.edit(m, "strings").ok() && idea.edit(i, "organ").ok());
        const std::string first = idea.head().revision.id.str();
        MergeScope bass;
        if (leftOut) bass.tracks = {m.tracks[0].id};
        CHECK(mergeInto(main, svc, "main", "idea", bass).ok());
        const Composition once = main.score();
        CHECK((named(once, "Organ") == nullptr) == leftOut && *named(once, "Strings") == m.tracks[2]);
        CHECK(rememberedNumbers(once).count(first) == 1 && rememberedNumbers(once).at(first).count(i.tracks[2].id) == 1);

        // More work on the organ in the idea, then the same merge again.
        i = idea.score();
        note(i, 2, 0).pitch = 76;  // E, like the late note a tone of the C chords (no MG-745 chord-fit finding to approve)
        mg::Note late;
        late.id = i.allocateId();
        late.start = 7000;
        late.duration = 100;
        late.pitch = 79;  // G
        i.tracks[2].notes.push_back(late);
        CHECK(idea.edit(i, "more organ").ok());
        auto again = stageMerge(svc, "main", "idea", {});
        CHECK(again.ok());
        if (leftOut) {  // MG-4263: the track merge left the organ in the draft (its rest), so it arrives now with its later
                        // work, without a question, and the strings stay (before MG-4263: one question, organ missing here)
            CHECK(again->clean());
            CHECK(sameMusic(named(again->proposed.score, "Organ"), i.tracks[2]));
            CHECK(*named(again->proposed.score, "Strings") == m.tracks[2]);
            continue;
        }
        CHECK(again->clean() && commitMerge(main, again.value(), "again").ok());
        const Composition twice = main.score();
        CHECK(twice.tracks.size() == 4 && sameMusic(named(twice, "Organ"), i.tracks[2]) && *named(twice, "Strings") == m.tracks[2]);
        CHECK(named(twice, "Organ")->id == named(once, "Organ")->id);

        // Back into the idea: the organ once, with the numbers of the idea, and the strings.
        Composition back = main.score();
        for (mg::Track& t : back.tracks)
            if (t.name == "Organ") t.notes[1].pitch = 79;
        CHECK(main.edit(back, "organ in main").ok() && mergeInto(idea, svc, "idea", "main").ok());
        const Composition both = idea.score();
        CHECK(both.tracks.size() == 4 && eachNumberOnce(both) && sameMusic(named(both, "Strings"), m.tracks[2]));
        CHECK(named(both, "Organ")->id == i.tracks[2].id && named(both, "Organ")->notes.size() == 7 && named(both, "Organ")->notes[1].pitch == 79);

        // A third line takes the main version; work from the idea still finds its way there.
        CHECK(svc.createBranch("other", BranchKind::Alternative, first, Actor::user()).ok());
        auto other = DocumentBridge::attach(svc, "other").take();
        Composition o = other.score();
        addTrack(o, "Flute", 5, 80, 7);
        CHECK(other.edit(o, "flute").ok() && mergeInto(other, svc, "other", "main").ok());
        const Composition third = other.score();
        CHECK(third.tracks.size() == 5 && eachNumberOnce(third) && *named(third, "Flute") == o.tracks[3]);
        CHECK(sameMusic(named(third, "Strings"), m.tracks[2]) && named(third, "Organ")->id == i.tracks[2].id);
        Composition last = idea.score();
        for (mg::Track& t : last.tracks)
            if (t.name == "Strings") t.notes[0].pitch = 43;  // G, below the lead and a chord tone (no MG-745 finding to approve)
        CHECK(idea.edit(last, "strings in the idea").ok() && mergeInto(other, svc, "other", "idea").ok());
        const Composition end = other.score();
        CHECK(end.tracks.size() == 5 && eachNumberOnce(end) && named(end, "Strings")->notes[0].pitch == 43);
        CHECK(*named(end, "Flute") == o.tracks[3] && sameMusic(named(end, "Organ"), *named(idea.score(), "Organ")));
        CHECK(svc.verifyGraph(true).take().ok());
    }
    return 0;
}

// After a merge in both directions the organ of the idea has the number that the strings have in the main version. Choosing the organ
// takes the organ only.
int checkChosenTrackAfterTwoMerges() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "chosen").take();
    auto main = DocumentBridge::attach(svc).take();
    CHECK(main.edit(song(), "seed").ok());
    CHECK(svc.createBranch("idea", BranchKind::Alternative, "main", Actor::user()).ok());
    auto idea = DocumentBridge::attach(svc, "idea").take();
    Composition m = main.score(), i = idea.score();
    addTrack(m, "Strings", 8, 48, 4);
    addTrack(i, "Organ", 6, 60, 5);
    CHECK(main.edit(m, "strings").ok() && idea.edit(i, "organ").ok());
    CHECK(mergeInto(main, svc, "main", "idea").ok() && mergeInto(idea, svc, "idea", "main").ok());
    Composition both = idea.score();
    MergeScope organ;
    for (mg::Track& t : both.tracks) {
        if (t.name == "Organ") organ.tracks = {t.id};
        if (t.name == "Organ" || t.name == "Strings") t.notes[0].pitch = 96;  // C, a chord tone (no MG-745 chord-fit finding to approve)
    }
    CHECK(organ.tracks == std::vector<StableId>{named(main.score(), "Strings")->id});
    CHECK(idea.edit(both, "both changed").ok() && mergeInto(main, svc, "main", "idea", organ).ok());
    CHECK(named(main.score(), "Organ")->notes[0].pitch == 96 && *named(main.score(), "Strings") == m.tracks[2]);
    return 0;
}

// The organ of the idea is left out of a merge; nothing gets a new number. Then a third line brings a flute with the same number. The
// organ still comes as itself later, and the flute stays.
int checkLeftOutTrackThenThirdVersion() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "left out").take();
    auto main = DocumentBridge::attach(svc).take();
    CHECK(main.edit(song(), "seed").ok());
    CHECK(svc.createBranch("idea", BranchKind::Alternative, "main", Actor::user()).ok());
    CHECK(svc.createBranch("third", BranchKind::Alternative, "main", Actor::user()).ok());
    auto idea = DocumentBridge::attach(svc, "idea").take();
    auto third = DocumentBridge::attach(svc, "third").take();
    Composition i = idea.score(), t = third.score();
    addTrack(i, "Organ", 6, 60, 5);
    note(i, 0, 1).pitch = 37;
    addTrack(t, "Flute", 4, 72, 6);
    CHECK(idea.edit(i, "organ").ok() && third.edit(t, "flute").ok());
    MergeScope bass;
    bass.tracks = {i.tracks[0].id};
    CHECK(mergeInto(main, svc, "main", "idea", bass).ok() && mergeInto(main, svc, "main", "third").ok());
    CHECK(sameMusic(named(main.score(), "Flute"), t.tracks[2]) && !named(main.score(), "Organ"));
    const Composition withFlute = main.score();
    note(i, 2, 0).pitch = 77;
    CHECK(idea.edit(i, "more organ").ok());
    const auto again = stageMerge(svc, "main", "idea", {});
    // MG-4263: the bass merge left the organ in the draft (its rest), so it arrives without a question (before: one).
    CHECK(again.ok() && again->clean());
    CHECK(sameMusic(named(again->proposed.score, "Organ"), i.tracks[2]));
    CHECK(*named(again->proposed.score, "Flute") == *named(withFlute, "Flute"));
    return 0;
}

// Without the remembered numbers, or when they cannot be read, a merge still works and has every number once.
int checkUnreadableNumbers() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "unreadable").take();
    auto main = DocumentBridge::attach(svc).take();
    Composition seed = song();
    seed.metadata[kMergeNumbersKey] = "nonsense";
    CHECK(main.edit(seed, "seed").ok());
    CHECK(svc.createBranch("idea", BranchKind::Alternative, "main", Actor::user()).ok());
    auto idea = DocumentBridge::attach(svc, "idea").take();
    Composition m = main.score(), i = idea.score();
    addTrack(m, "Strings", 8, 48, 4);
    addTrack(i, "Organ", 6, 60, 5);
    CHECK(main.edit(m, "strings").ok() && idea.edit(i, "organ").ok() && mergeInto(main, svc, "main", "idea").ok());
    CHECK(main.score().tracks.size() == 4 && eachNumberOnce(main.score()) && rememberedNumbers(main.score()).size() == 1);
    return 0;
}

// MG-2232: the record of which engine wrote which bars follows the bars.
int checkEngineRecords() {
    Composition base = song(2);
    const StableId bass = base.tracks[0].id, removed = base.tracks[1].id;
    base.metadata[mg::engineRecordKey(removed)] = "1-4=contour_arch";
    Composition cur = base, inc = base;
    note(cur, 0, 0).pitch = 50;  // bar 1 written again in the current version, bars 3 and 4 in the other one
    cur.metadata[mg::engineRecordKey(bass)] = "plan;1-1=bass_walking";
    note(inc, 0, 4).pitch = 51;
    note(inc, 0, 6).pitch = 52;
    inc.metadata[mg::engineRecordKey(bass)] = "plan;3-4=bass_pedal";
    inc.tracks.pop_back();
    mg::Track added = song(1).tracks[0];
    added.id = inc.allocateId();
    added.name = "New";
    for (mg::Note& n : added.notes) n.id = inc.allocateId();
    inc.tracks.push_back(added);
    inc.metadata[mg::engineRecordKey(added.id)] = "1-4=chord_pad";

    const RevisionEnvelope b = planned(base);
    const auto all = mergeEnvelopes(&b, planned(cur), planned(inc), {});
    CHECK(all.ok() && all->conflicts.empty());
    const auto& facts = all->proposed.score.metadata;
    CHECK(facts.at(mg::engineRecordKey(bass)) == "1-1=bass_walking;2-2=bass_root_fifth;3-4=bass_pedal");
    CHECK(facts.at(mg::engineRecordKey(added.id)) == "1-4=chord_pad");
    CHECK(facts.count(mg::engineRecordKey(removed)) == 0);

    MergeScope third;  // bar 3 of the bass only
    third.tracks = {bass};
    third.begin = 2 * 1920;
    third.end = 3 * 1920;
    const auto one = mergeEnvelopes(&b, planned(cur), planned(inc), third);
    CHECK(one.ok());
    CHECK(one->proposed.score.metadata.at(mg::engineRecordKey(bass)) == "1-1=bass_walking;2-2=bass_root_fifth;3-3=bass_pedal;4-4=bass_root_fifth");
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_selective_merge_core_check) {
    if (checkRuleTable()) return 1;
    if (checkScopeAndKinds()) return 1;
    if (checkLocksPlanAndIds()) return 1;
    if (checkCommitPath()) return 1;
    if (checkPlanNeverMerged()) return 1;
    if (checkOracle()) return 1;
    if (checkSoundsForListening()) return 1;
    if (checkEngineRecords()) return 1;
    if (checkSoundsAfterAnswers() || checkEnginesAfterAnswers()) return 1;
    if (checkOneQuestionPerTrack() || checkKeepingATrack() || checkBringingATrackBack()) return 1;
    if (checkMovedNoteAndBase() || checkNoteAnswerBeforeTrack() || checkTrackKeepsItsNotes() || checkBarsAndMovedNotes()) return 1;
    if (checkOnlyUsableAnswers() || checkNoteAgainstTrackAnswer() || checkTypedValueNextToLocks() || checkRemovedTracksAgainstOracle()) return 1;
    if (checkNewNumbersAreFollowed() || checkRememberedNumbersText() || checkRememberedNumbersThatCannotBeRight()) return 1;
    if (checkLeftOutNumberIsNotGivenAway()) return 1;
    if (checkBothAddedATrack() || checkTrackMeetsNote() || checkChannelsOfAddedTracks() || checkOneSidedAdditionsStayAsTheyWere()) return 1;
    if (checkNewNumbersText() || checkAddedTrackOfAPartialMerge() || checkSameTrackInBoth() || checkAdditionsAgainstOracle()) return 1;
    if (checkMergeAgain() || checkChosenTrackAfterTwoMerges() || checkLeftOutTrackThenThirdVersion() || checkUnreadableNumbers()) return 1;
    std::puts("workspace_selective_merge_check: OK");
    return 0;
}
