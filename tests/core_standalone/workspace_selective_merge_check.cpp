// Qt-free selective merge check (MG-384): links only mg_core and runs in every preset including core-only.
// Covers the three-way rule table per item kind (incoming-only taken, current-only kept, identical kept, both changed /
// delete-modify -> conflict with the current value kept), scope by tracks and region, chords/sections/constraints only
// when asked, plans never merged, locks (note, track, chord, region) never changed and reported, ID collisions after
// the fork renumbered, no-ancestor and nothing-to-merge refusals, commit as one merge version with two parents (history
// intact, graph check clean), refusal while conflicts remain, stale and cross-branch refusals with nothing written, and
// 300 seeded random fork/edit scenarios against an independent oracle written here.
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
    lock.id = "bar2";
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
    std::puts("workspace_selective_merge_check: OK");
    return 0;
}
