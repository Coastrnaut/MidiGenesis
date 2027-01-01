// MG-2435 (R8-162, extends MG-322): what the workspace service check left open. Qt-free; links only mg_core.
// - restore: the version of a checkpoint record comes back byte for byte as a new version, and the platform's /tmp mapping;
// - refusals: an old base token gives exactly ws.service.stale; every entry that could change a locked note gives exactly
//   ws.service.locked and stores nothing, while the entries that only copy or record are not refused; a snapshot that was
//   handed out stays as it was after commits through the command line, studio and tool server bindings.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/platform.h"
#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
// The refusal has exactly this code; another answer is printed.
#define REFUSED(r, want) CHECK(refusedWith((r), (want)))

namespace {
using namespace mg::ws;

template <typename R>
bool refusedWith(const R& r, const std::string& want) {
    const std::string got = r.ok() ? std::string("accepted") : r.error().code;
    if (got != want) std::fprintf(stderr, "wanted %s, got %s\n", want.c_str(), got.c_str());
    return got == want;
}

mg::Composition scoreWith(int pitchOffset, bool lockSecond = false) {
    mg::Composition c;
    c.title = "Residual";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = mg::TrackRole::Lead;
    for (int i = 0; i < 3; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i + pitchOffset;
        n.locked = lockSecond && i == 1;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

ChangeRequest change(const Snapshot& base, mg::Composition score, ChangeKind kind = ChangeKind::ManualEdit) {
    ChangeRequest r;
    r.branch = base.branch.name;
    r.baseToken = base.token.str();
    r.proposed = envelopeFromScore(std::move(score)).value();
    r.kind = kind;
    r.reason = "edit";
    return r;
}

std::string bytes(const mg::Composition& c) { return mg::toJson(c).dump(); }

int restoreMode() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "restore").value();
    CHECK(svc.commit(change(svc.snapshot("main").value(), scoreWith(0)), Actor::user()).ok());
    const Snapshot c1 = svc.snapshot("main").value();
    CHECK(svc.checkpoint("main", CheckpointReason::Manual, std::nullopt, Actor::user()).ok());
    for (int offset : {3, 5}) CHECK(svc.commit(change(svc.snapshot("main").value(), scoreWith(offset)), Actor::user()).ok());

    const auto kept = svc.latestCheckpoint("main").value();  // read back, as after a restart
    CHECK(kept && kept->record.revision == c1.revision.id && !kept->draft);
    const Snapshot before = svc.snapshot("main").value();
    CHECK(bytes(before.envelope.score) != bytes(c1.envelope.score));
    const auto length = svc.history("main", 100).value().size();
    const auto done = svc.restore("main", before.token.str(), kept->record.revision.str(), ChangeKind::Restore, "back to the checkpoint", Actor::user());
    CHECK(done.ok());
    const Snapshot after = svc.snapshot("main").value();
    CHECK(bytes(after.envelope.score) == bytes(c1.envelope.score));
    CHECK(after.revision.id != c1.revision.id && after.revision.id == done->revision);
    CHECK(after.revision.parents.size() == 1 && after.revision.parents[0] == before.revision.id);
    const auto history = svc.history("main", 100).value();
    CHECK(history.size() == length + 1 && history[1].record.id == before.revision.id);  // the later versions are kept
    // Restoring what the head already holds is accepted as one more version (MG-322 FR-009 exempts restore from the no-op refusal).
    CHECK(svc.restore("main", after.token.str(), kept->record.revision.str(), ChangeKind::Restore, "again", Actor::user()).ok());
    const Snapshot again = svc.snapshot("main").value();
    CHECK(bytes(again.envelope.score) == bytes(c1.envelope.score));
    CHECK(again.revision.parents.size() == 1 && again.revision.parents[0] == after.revision.id);
    CHECK(svc.history("main", 100).value().size() == length + 2);

    // One canonical path: only macOS maps /tmp; every other platform gets the path back as given.
    std::string link = "x";
    const std::filesystem::path mapped = mg::platform::noFollowOpenPath("/tmp/x", link);
#if defined(__APPLE__)
    CHECK(mapped == std::filesystem::path("/private/tmp/x"));
#else
    CHECK(mapped == std::filesystem::path("/tmp/x"));
#endif
    CHECK(link.empty());
    return 0;
}

int staleTokens() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "stale").value();
    const Snapshot root = svc.snapshot("main").value();
    CHECK(svc.commit(change(root, scoreWith(0)), Actor::user()).ok());
    const Snapshot old = svc.snapshot("main").value();
    CHECK(svc.commit(change(old, scoreWith(1)), Actor::user()).ok());  // `old` is now one version behind
    const auto versions = svc.graph().value().records().size();
    REFUSED(svc.commit(change(old, scoreWith(2)), Actor::user()), "ws.service.stale");
    REFUSED(svc.stage(change(old, scoreWith(2)), Actor::user()), "ws.service.stale");
    REFUSED(svc.commitSequence({change(old, scoreWith(2)), change(old, scoreWith(3))}, Actor::user()), "ws.service.stale");
    REFUSED(svc.restore("main", old.token.str(), root.revision.id.str(), ChangeKind::Restore, "back", Actor::user()), "ws.service.stale");
    CHECK(svc.graph().value().records().size() == versions);
    CHECK(bytes(svc.snapshot("main").value().envelope.score) == bytes(scoreWith(1)));
    return 0;
}

int locks() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "locks").value();
    CHECK(svc.commit(change(svc.snapshot("main").value(), scoreWith(0)), Actor::user()).ok());
    const Snapshot early = svc.snapshot("main").value();  // the note that is locked later has another pitch here
    auto song = scoreWith(0);
    song.tracks[0].notes[1].pitch += 3;
    CHECK(svc.commit(change(early, song), Actor::user()).ok());
    song.tracks[0].notes[1].locked = true;
    CHECK(svc.commit(change(svc.snapshot("main").value(), song, ChangeKind::LockChange), Actor::user()).ok());
    const Snapshot head = svc.snapshot("main").value();
    CHECK(head.envelope.locks.notes.size() == 1);
    CHECK(svc.nameVersion(head.revision.id.str(), "locked", Actor::user()).ok());
    const auto versions = svc.graph().value().records().size();
    const auto branches = svc.branches().value().size();
    const auto unchanged = [&] {
        return svc.snapshot("main").value().revision.id == head.revision.id && svc.graph().value().records().size() == versions &&
               svc.branches().value().size() == branches;
    };

    auto free = song, touched = song;
    free.tracks[0].notes[0].velocity = 71;
    touched.tracks[0].notes[0].velocity = 71;
    touched.tracks[0].notes[1].pitch += 1;
    const std::string from = head.revision.id.str();
    const Actor person = Actor::user();
    REFUSED(svc.commit(change(head, touched), person), "ws.service.locked");
    CHECK(unchanged());
    REFUSED(svc.commitSequence({change(head, free), change(head, touched)}, person), "ws.service.locked");
    CHECK(unchanged());  // the first, allowed change is not stored either
    REFUSED(svc.restore("main", head.token.str(), early.revision.id.str(), ChangeKind::Restore, "back", person), "ws.service.locked");
    CHECK(unchanged());
    REFUSED(svc.commitOnNewBranch("one", BranchKind::Draft, from, change(head, touched), person), "ws.service.locked");
    CHECK(unchanged());
    REFUSED(svc.commitSequenceOnNewBranch("two", BranchKind::Draft, from, {change(head, free), change(head, touched)}, person, person), "ws.service.locked");
    CHECK(unchanged());

    // Entries that only copy or record are not refused for the lock.
    CHECK(svc.createBranch("copy", BranchKind::Alternative, "main", person).ok());
    CHECK(svc.createBranchFromVersion("named copy", BranchKind::Alternative, "locked", person).ok());
    CHECK(svc.checkpoint("main", CheckpointReason::Manual, std::nullopt, person).ok());
    CHECK(svc.snapshot("main").value().revision.id == head.revision.id);
    for (const char* name : {"copy", "named copy"}) CHECK(bytes(svc.snapshot(name).value().envelope.score) == bytes(head.envelope.score));
    // And the lock holds only its note: the free change is accepted.
    CHECK(svc.commit(change(head, free), person).ok());
    return 0;
}

int immutableSnapshots() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "snapshots").value();
    CHECK(svc.commit(change(svc.snapshot("main").value(), scoreWith(0)), Actor::user()).ok());
    CHECK(svc.createBranch("draft", BranchKind::Draft, "main", Actor::agent("arranger")).ok());
    int offset = 1;
    struct Way {
        Host host;
        const char *branch, *kind;
    };
    // The tool server may write only to a draft, never to main.
    for (const Way& way : {Way{Host::Cli, "main", "manual_edit"}, Way{Host::Gui, "main", "manual_edit"}, Way{Host::Mcp, "draft", "agent_patch"}}) {
        const Snapshot kept = svc.snapshot(way.branch).value();
        const std::string score = bytes(kept.envelope.score), token = kept.token.str(), revision = kept.revision.id.str();
        const auto answer = executeCommand(svc,
                                           makeCommand("change.commit", mg::Json(mg::JsonObject{{"branch", way.branch},
                                                                                                {"base", token},
                                                                                                {"kind", way.kind},
                                                                                                {"reason", "another program"},
                                                                                                {"score", mg::toJson(scoreWith(offset++))}})),
                                           hostActor(way.host));
        if (!answer["ok"].asBool()) std::fprintf(stderr, "%s\n", answer.dump().c_str());
        CHECK(answer["ok"].asBool());
        CHECK(svc.snapshot(way.branch).value().revision.id.str() != revision);  // the commit landed
        CHECK(bytes(kept.envelope.score) == score && kept.token.str() == token && kept.revision.id.str() == revision);
        const Snapshot stored = svc.snapshotAt(revision).value();  // and the stored version behind it is the same
        CHECK(bytes(stored.envelope.score) == score && stored.token.str() == token);
    }
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(workspace_service_residual_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (mode == "restore") rc = restoreMode();
    else if (mode == "refusals") rc = staleTokens() || locks() || immutableSnapshots() ? 1 : 0;
    else std::printf("usage: workspace_service_residual_check restore|refusals\n");
    if (rc == 0) std::printf("workspace_service_residual_check: OK %s\n", mode.c_str());
    return rc;
}
