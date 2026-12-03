// Qt-free three-way conflict contract check (MG-385): links only mg_core and runs in every preset including core-only.
// Rows carry base / current / incoming text and the allowed options per kind; rows are deterministic (100 repeats of one
// fixture, 200 seeded merges built twice); every choice is applied exactly; invalid resolution sets are refused with
// nothing changed; locked rows only allow keep current; resolving everything to keep current and
// committing gives exactly the staged content; without a common ancestor (pure call without a base, and a workspace
// whose second branch has a separate root) no rows exist and the merge is refused; nothing is written before the commit.
#include "mg_test_main.h"
#include <cstdio>
#include <random>
#include <string>

#include "midigenesis/workspace/merge_conflicts.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;
using mg::Composition;

Composition song(int tracks = 2, int notes = 8) {
    Composition c;
    c.title = "Conflicts";
    for (int k = 0; k < tracks; ++k) {
        mg::Track t;
        t.id = c.allocateId();
        t.name = k == 0 ? "Bass" : "Lead";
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

// Base, current and incoming with one conflict of each kind: note both changed, note delete/modify, track both changed,
// chord both changed, and a locked note changed on incoming.
struct Fixture {
    Composition base, cur, inc;
    Fixture() {
        base = song();
        cur = base;
        inc = base;
        cur.tracks[0].notes[1].pitch = 30;
        inc.tracks[0].notes[1].pitch = 31;
        cur.tracks[0].notes.erase(cur.tracks[0].notes.begin() + 2);
        inc.tracks[0].notes[2].velocity = 50;
        cur.tracks[1].program = 10;
        inc.tracks[1].program = 20;
        cur.chords[1].symbol = "Am";
        inc.chords[1].symbol = "F";
        cur.tracks[1].notes[5].locked = true;
        inc.tracks[1].notes[5].pitch = 90;
    }
};

StagedMerge stage(const Fixture& f) {
    const RevisionEnvelope b = env(f.base);
    MergeScope sc;
    sc.chords = true;
    return mergeEnvelopes(&b, env(f.cur), env(f.inc), sc).take();
}

int checkRows() {
    Fixture f;
    const StagedMerge s = stage(f);
    const auto rows = conflictRows(s);
    CHECK(rows.size() == 5);
    for (int k = 0; k < 100; ++k) {
        const auto again = conflictRows(stage(f));
        CHECK(again.size() == rows.size());
        for (std::size_t i = 0; i < rows.size(); ++i)
            CHECK(again[i].key == rows[i].key && again[i].title == rows[i].title && again[i].baseText == rows[i].baseText &&
                  again[i].currentText == rows[i].currentText && again[i].incomingText == rows[i].incomingText &&
                  again[i].options == rows[i].options);
    }
    int locked = 0, deleted = 0;
    for (const auto& r : rows) {
        CHECK(!r.key.empty() && !r.title.empty() && !r.reasonText.empty());
        CHECK(r.options.front() == ConflictChoice::KeepCurrent);
        if (r.reason == "locked") {
            ++locked;
            CHECK(r.options.size() == 1);
        } else {
            CHECK(r.options.size() == 4);
        }
        if (r.reason == "delete_modify") {
            ++deleted;
            CHECK(r.currentText == "(absent)" && r.incomingText.find("velocity 50") != std::string::npos);
        }
        CHECK(r.currentText.find(":\\") == std::string::npos);  // no paths
    }
    CHECK(locked == 1 && deleted == 1);
    // 200 seeded merges: rows built twice are identical.
    std::mt19937 rng(385);
    for (int round = 0; round < 200; ++round) {
        Composition base = song(2, 10), cur = base, inc = base;
        for (int e = 0; e < 6; ++e) {
            auto& tc = cur.tracks[rng() % 2];
            auto& ti = inc.tracks[rng() % 2];
            if (!tc.notes.empty()) tc.notes[rng() % tc.notes.size()].pitch = static_cast<int>(30 + rng() % 3);
            if (!ti.notes.empty()) ti.notes[rng() % ti.notes.size()].pitch = static_cast<int>(33 + rng() % 3);
        }
        const RevisionEnvelope b = env(base);
        auto s1 = mergeEnvelopes(&b, env(cur), env(inc), {});
        auto s2 = mergeEnvelopes(&b, env(cur), env(inc), {});
        CHECK(s1.ok() && s2.ok());
        const auto r1 = conflictRows(s1.value());
        const auto r2 = conflictRows(s2.value());
        CHECK(r1.size() == r2.size());
        for (std::size_t i = 0; i < r1.size(); ++i) CHECK(r1[i].key == r2[i].key && r1[i].incomingText == r2[i].incomingText);
    }
    return 0;
}

const mg::Note* findNote(const Composition& c, mg::StableId id) {
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.id == id) return &n;
    return nullptr;
}

int checkResolution() {
    Fixture f;
    const StagedMerge s = stage(f);
    const auto rows = conflictRows(s);
    auto all = [&](ConflictChoice c) {
        std::vector<ConflictResolution> r;
        for (const auto& row : rows) r.push_back({row.key, row.reason == "locked" ? ConflictChoice::KeepCurrent : c, std::nullopt});
        return r;
    };
    // Keep current everywhere: exactly the staged content.
    auto keep = resolveConflicts(s, all(ConflictChoice::KeepCurrent));
    CHECK(keep.ok() && keep->clean() && keep->resolved.size() == rows.size());
    CHECK(envelopeHash(keep->proposed) == envelopeHash(s.proposed));
    // Take incoming everywhere (except the locked row).
    auto inc = resolveConflicts(s, all(ConflictChoice::TakeIncoming));
    CHECK(inc.ok() && inc->clean());
    CHECK(findNote(inc->proposed.score, f.base.tracks[0].notes[1].id)->pitch == 31);
    CHECK(findNote(inc->proposed.score, f.base.tracks[0].notes[2].id)->velocity == 50);
    CHECK(inc->proposed.score.tracks[1].program == 20 && inc->proposed.score.chords[1].symbol == "F");
    CHECK(findNote(inc->proposed.score, f.base.tracks[1].notes[5].id)->pitch == f.cur.tracks[1].notes[5].pitch);  // locked kept
    // Take base.
    auto base = resolveConflicts(s, all(ConflictChoice::TakeBase));
    CHECK(base.ok() && base->proposed.score.chords[1].symbol == "C" && base->proposed.score.tracks[1].program == f.base.tracks[1].program);
    // Manual value.
    std::vector<ConflictResolution> manual = all(ConflictChoice::KeepCurrent);
    for (std::size_t i = 0; i < rows.size(); ++i)
        if (rows[i].kind == MergeItemKind::Chord) {
            MergeValue v;
            v.chord = f.base.chords[1];
            v.chord->symbol = "G7";
            manual[i] = {rows[i].key, ConflictChoice::Manual, v};
        }
    auto man = resolveConflicts(s, manual);
    CHECK(man.ok() && man->proposed.score.chords[1].symbol == "G7");
    // A manual note placed on a track that is not in the result is refused.
    std::vector<ConflictResolution> lost = all(ConflictChoice::KeepCurrent);
    for (std::size_t i = 0; i < rows.size(); ++i)
        if (rows[i].kind == MergeItemKind::Note && rows[i].reason == "both_changed") {
            MergeValue v = s.conflicts[i].incoming;
            v.noteTrack = 999999;
            lost[i] = {rows[i].key, ConflictChoice::Manual, v};
        }
    CHECK(CODE(resolveConflicts(s, lost), "ws.merge.track"));
    // Refusals: missing, duplicate, unknown, disallowed, wrong-kind manual.
    std::vector<ConflictResolution> missing = all(ConflictChoice::KeepCurrent);
    missing.pop_back();
    CHECK(CODE(resolveConflicts(s, missing), "ws.merge.resolution"));
    std::vector<ConflictResolution> dup = all(ConflictChoice::KeepCurrent);
    dup.push_back(dup.front());
    CHECK(CODE(resolveConflicts(s, dup), "ws.merge.resolution"));
    std::vector<ConflictResolution> unknown = all(ConflictChoice::KeepCurrent);
    unknown.push_back({"note:999999", ConflictChoice::KeepCurrent, std::nullopt});
    CHECK(CODE(resolveConflicts(s, unknown), "ws.merge.resolution"));
    std::vector<ConflictResolution> disallowed = all(ConflictChoice::KeepCurrent);
    for (std::size_t i = 0; i < rows.size(); ++i)
        if (rows[i].reason == "locked") disallowed[i].choice = ConflictChoice::TakeIncoming;
    CHECK(CODE(resolveConflicts(s, disallowed), "ws.merge.resolution"));
    std::vector<ConflictResolution> wrong = all(ConflictChoice::KeepCurrent);
    for (std::size_t i = 0; i < rows.size(); ++i)
        if (rows[i].kind == MergeItemKind::Chord) {
            MergeValue v;
            v.section = mg::Section{};
            wrong[i] = {rows[i].key, ConflictChoice::Manual, v};
        }
    CHECK(CODE(resolveConflicts(s, wrong), "ws.merge.resolution"));
    return 0;
}

int checkNoAncestorAndCommit() {
    const Fixture f;
    CHECK(CODE(mergeEnvelopes(nullptr, env(f.cur), env(f.inc), {}), "ws.merge.no_ancestor"));
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "conflicts").take();
    auto main = DocumentBridge::attach(svc).take();
    CHECK(main.edit(song(), "seed").ok());
    // A branch whose history does not meet main's: a separate root version with the same content.
    const auto head = svc.snapshot("main").take();
    {
        auto tx = std::move(store.write()).take();
        RevisionRecord root = head.revision;
        root.id = processIdGenerator().next<IdKind::Revision>().take();
        root.sequence = store.read().take()->maxSequence().take() + 1;
        root.parents.clear();
        BranchRecord island{processIdGenerator().next<IdKind::Branch>().take(), "island", BranchKind::Alternative, root.id, std::nullopt,
                            false, utcNow()};
        root.branch = island.id;
        CHECK(tx->insertBranch(BranchRecord{island.id, island.name, island.kind, std::nullopt, std::nullopt, false, island.createdAt}).ok());
        CHECK(tx->insertRevision(root).ok());
        CHECK(tx->setBranchHead(island.id, root.id).ok());
        CHECK(tx->commit().ok());
    }
    const std::size_t versions = svc.graph().take().size();
    CHECK(CODE(stageMerge(svc, "main", "island", {}), "ws.merge.no_ancestor"));
    CHECK(svc.graph().take().size() == versions);
    // Conflicts resolved, then committed: one merge version.
    CHECK(svc.createBranch("alt", BranchKind::Alternative, "main", Actor::user()).ok());
    auto alt = DocumentBridge::attach(svc, "alt").take();
    Composition a = alt.score();
    a.tracks[0].notes[0].pitch = 20;
    CHECK(alt.edit(a, "alt").ok());
    Composition m = main.score();
    m.tracks[0].notes[0].pitch = 21;
    CHECK(main.edit(m, "main").ok());
    auto staged = stageMerge(svc, "main", "alt", {});
    CHECK(staged.ok() && staged->conflicts.size() == 1);
    const std::size_t before = svc.graph().take().size();
    auto resolved = resolveConflicts(staged.value(), {{conflictRows(staged.value()).front().key, ConflictChoice::TakeIncoming, std::nullopt}});
    CHECK(resolved.ok());
    CHECK(svc.graph().take().size() == before);  // resolving writes nothing
    auto done = commitMerge(main, resolved.value(), "merge with choices");
    CHECK(done.ok() && main.score().tracks[0].notes[0].pitch == 20);
    CHECK(svc.graph().take().size() == before + 1);
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_merge_conflicts_core_check) {
    if (checkRows()) return 1;
    if (checkResolution()) return 1;
    if (checkNoAncestorAndCommit()) return 1;
    std::puts("workspace_merge_conflicts_check: OK");
    return 0;
}
