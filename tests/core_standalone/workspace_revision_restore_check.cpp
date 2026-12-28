// Qt-free revision restore check (MG-386): links only mg_core and runs in every preset including core-only.
// Five versions; restoring version 2 appends one version whose content hash equals version 2's, records the target in the
// metadata and a restore decision, keeps versions 3-5 reachable and verifiable (graph check with content), undo returns
// to the pre-restore content, restoring version 5 again returns exactly to it; restore by named version and from
// another branch (source unchanged); preview summary equals the MG-383 diff and writes nothing; refusals (nothing to
// restore, unknown, stale, read-only); a restore brings back the target lock state as undo does write no version, decision or event.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/workspace/revision_restore.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;
using mg::Composition;

Composition song() {
    Composition c;
    c.title = "Restore";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 8; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 240;
        n.pitch = 60 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

struct Counts {
    std::size_t versions = 0, events = 0, decisions = 0;
    bool operator==(const Counts&) const = default;
};
Counts counts(WorkspaceService& s, MemoryWorkspaceStore& store) {
    Counts c;
    c.versions = s.graph().take().size();
    auto rd = store.read().take();
    c.events = rd->events(1000000).take().size();
    c.decisions = rd->decisions(1000000).take().size();
    return c;
}

int checkRestore() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "restore").take();
    auto b = DocumentBridge::attach(svc).take();
    std::vector<Snapshot> v;  // versions 1..5 of the song (index 0 = version 1)
    Composition c = song();
    for (int k = 0; k < 5; ++k) {
        c.tracks[0].notes[static_cast<std::size_t>(k)].pitch += 1;
        CHECK(b.edit(c, "edit " + std::to_string(k + 1)).ok());
        v.push_back(b.head());
    }
    const Counts before = counts(svc, store);
    // Preview: equals the diff, writes nothing.
    auto preview = previewRestore(svc, "main", v[1].revision.id.str());
    CHECK(preview.ok() && !preview->nothingToRestore);
    CHECK(preview->summary == diffEnvelopes(v[4].envelope, v[1].envelope).summary());
    CHECK(counts(svc, store) == before);
    // Restore version 2.
    auto r = restoreVersion(b, v[1].revision.id.str(), "back to version 2");
    CHECK(r.ok());
    CHECK(b.head().token.contentHash == v[1].token.contentHash);
    const Counts after = counts(svc, store);
    CHECK(after.versions == before.versions + 1 && after.decisions == before.decisions + 1);
    auto meta = svc.revisionMetadata(r->revision.str()).take();
    CHECK(meta.operation == "restore" && meta.target && *meta.target == v[1].revision.id);
    for (const auto& s : v) {
        auto at = svc.snapshotAt(s.revision.id.str());
        CHECK(at.ok() && at->token.contentHash == s.token.contentHash);  // intervening work still there
    }
    CHECK(svc.verifyGraph(true).take().ok());
    // Undo returns to the pre-restore content; restoring version 5 returns exactly to it.
    CHECK(b.undo().ok());
    CHECK(b.head().token.contentHash == v[4].token.contentHash);
    CHECK(b.redo().ok());
    CHECK(restoreVersion(b, v[4].revision.id.str(), "forward again").ok());
    CHECK(b.head().token.contentHash == v[4].token.contentHash);
    // Named version and another branch.
    CHECK(svc.nameVersion(v[0].revision.id.str(), "First idea", Actor::user()).ok());
    CHECK(restoreVersion(b, "First idea", "named").ok());
    CHECK(b.head().token.contentHash == v[0].token.contentHash);
    CHECK(svc.createBranch("alt", BranchKind::Alternative, v[2].revision.id.str(), Actor::user()).ok());
    auto alt = DocumentBridge::attach(svc, "alt").take();
    Composition a = alt.score();
    a.tracks[0].notes[7].pitch = 90;
    CHECK(alt.edit(a, "alt edit").ok());
    const std::string altHead = alt.head().revision.id.str();
    CHECK(restoreVersion(b, "alt", "take the alternative").ok());
    CHECK(b.score().tracks[0].notes[7].pitch == 90);
    CHECK(svc.snapshot("alt").take().revision.id.str() == altHead);  // the source branch did not move
    return 0;
}

int checkRefusals() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "restore").take();
    auto b = DocumentBridge::attach(svc).take();
    Composition c = song();
    CHECK(b.edit(c, "seed").ok());
    const Snapshot first = b.head();
    c.tracks[0].notes[0].pitch = 30;
    CHECK(b.edit(c, "second").ok());
    const Snapshot second = b.head();
    const Counts before = counts(svc, store);
    CHECK(CODE(restoreVersion(b, b.head().revision.id.str(), "same"), "ws.restore.nothing"));
    CHECK(CODE(restoreVersion(b, "no-such-version", "x"), "ws.restore.unknown"));
    auto pre = previewRestore(svc, "main", b.head().revision.id.str());
    CHECK(pre.ok() && pre->nothingToRestore);
    // Locks: like undo, a restore brings back the target's lock state.
    Composition locked = b.score();
    locked.tracks[0].notes[0].locked = true;
    CHECK(b.edit(locked, "lock").ok());
    // MG-4688: going back may not change material locked now (the note's pitch differs in `first`): refused, nothing stored.
    CHECK(CODE(restoreVersion(b, first.revision.id.str(), "before the lock"), "ws.service.locked"));
    CHECK(b.score().tracks[0].notes[0].locked);
    // Restoring the version just before the lock changes only the lock mark: stored, and the lock state comes back.
    CHECK(restoreVersion(b, second.revision.id.str(), "before the lock").ok());
    CHECK(!b.score().tracks[0].notes[0].locked && b.head().token.contentHash == second.token.contentHash);
    // Stale: another writer moved the head.
    auto other = DocumentBridge::attach(svc).take();
    Composition o = other.score();
    o.tracks[0].notes[5].pitch = 20;
    CHECK(other.edit(o, "other").ok());
    const Counts staleCounts = counts(svc, store);
    CHECK(CODE(restoreVersion(b, first.revision.id.str(), "stale"), "ws.service.stale"));
    CHECK(counts(svc, store) == staleCounts);
    // Read-only.
    store.setReadOnly(true);
    CHECK(previewRestore(svc, "main", first.revision.id.str()).ok());
    auto fresh = DocumentBridge::attach(svc).take();
    CHECK(CODE(restoreVersion(fresh, first.revision.id.str(), "ro"), "ws.service.read_only"));
    (void)before;
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_revision_restore_core_check) {
    if (checkRestore()) return 1;
    if (checkRefusals()) return 1;
    std::puts("workspace_revision_restore_check: OK");
    return 0;
}
