// Qt-free MG-2010 (CAP-0435) check: waiting work survives an undo and a restore back to its base. A guided session's
// bass@s02 candidate waits; the person edits the song (the candidate is stale, the head is not its base content: no
// re-preview, nothing stored). Path 1: the person undoes the edit; path 2: the person restores the candidate's base
// version from history. On each path the inbox marks the candidate "equivalent head" without storing anything; the
// system's re-preview offers one replacement on the head with byte-identical notes, the original names it, a second run
// stores nothing, and main changes only when the person approves. A read-only store gives no recorded replacement.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/workspace/revision_restore.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }

const InboxItem* itemOf(const ApprovalInbox& inbox, const std::string& candidate) {
    for (const auto& i : inbox.items)
        if (i.kind == InboxItemKind::Patch && i.candidate == candidate) return &i;
    return nullptr;
}

enum class Path { Undo, Restore };

int run(Path path) {
    const char* name = path == Path::Undo ? "undo" : "restore";
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "equivalent", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    GuidedMode guided(song, sessions, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    CHECK(guided.decidePlan(sid, DecisionChoice::Approve, TaskActor::user(), "plan ok").ok());
    const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
        auto r = guided.transition(t, from, n, to, a, "check");
        if (!r.ok()) return r.error();
        return okStatus();
    };
    auto move = [&](const std::string& key, TaskState to, const TaskActor& a) { return mgtest::moveTask(sessions, sid, key, to, a, gated); };
    for (const char* k : {"form@song", "harmony@song", "motif@song"})
        for (auto to : {TaskState::Ready, TaskState::Running, TaskState::Succeeded}) CHECK(move(k, to, TaskActor::systemActor()).ok());
    CHECK(move("bass@s02", TaskState::Ready, TaskActor::systemActor()).ok());
    CHECK(move("bass@s02", TaskState::Running, TaskActor::agent("bass_specialist")).ok());
    const auto base = song.snapshot("main").take();
    auto cand = mgtest::produceCandidate(song, sessions, sid, "bass@s02", "main", 47);
    CHECK(cand.ok());
    CHECK(move("bass@s02", TaskState::WaitingApproval, TaskActor::agent("bass_specialist")).ok());
    const std::string original = cand.value().recordHash;
    ApprovalInboxActions actions(song, sessions, ids, mgtest::StepClock{});

    // Not stale yet: nothing to re-preview.
    auto r0 = actions.repreviewEquivalent();
    CHECK(r0.ok() && r0.value().empty());

    // The person edits the song: the candidate is stale and the head is not its base content (SC-002).
    Composition edited = person.score();
    edited.tracks[0].notes.back().velocity = 70;  // bar 20, outside the task's bars
    CHECK(person.edit(edited, "softer ending").ok());
    {
        auto inbox = buildApprovalInbox(song, sessions).take();
        const InboxItem* it = itemOf(inbox, original);
        CHECK(it && it->stale && !it->equivalentHead);
        CHECK(it->text().find("approving it is refused") != std::string::npos);
        const std::size_t before = events(store);
        auto none = actions.repreviewEquivalent();
        CHECK(none.ok() && none.value().empty());
        CHECK(events(store) == before);
    }

    // Back to the base content.
    if (path == Path::Undo) {
        CHECK(person.undo().ok());
    } else {
        CHECK(ws::restoreVersion(person, base.revision.id.str(), "back to before the softer ending").ok());
    }
    const auto head = song.snapshot("main").take();
    CHECK(head.revision.id != base.revision.id && head.revision.envelopeHash == base.revision.envelopeHash);
    {
        const std::size_t before = events(store);
        auto inbox = buildApprovalInbox(song, sessions).take();  // a pure read
        CHECK(events(store) == before);
        const InboxItem* it = itemOf(inbox, original);
        CHECK(it && it->stale && it->equivalentHead);
        // Ruling 644a: nothing in the program calls repreviewEquivalent yet, so the row says what happens today.
        CHECK(it->text().find("approving it is refused") != std::string::npos);
        CHECK(it->text().find("carried onto") == std::string::npos);
    }
    const std::size_t beforePreview = events(store);
    auto pv = actions.repreviewEquivalent();
    CHECK(pv.ok() && pv.value().size() == 1);
    const ReplacementPreview& p = pv.value().front();
    CHECK(p.kind == ReplacementKind::Offered && p.original == original && p.recorded && !p.replacement.empty());
    CHECK(p.checkedRevision == head.revision.id);
    CHECK(events(store) > beforePreview);
    CHECK(song.snapshot("main").value().revision.id == head.revision.id);  // SC-003: main unchanged
    const auto replaced = loadCandidate(song, p.replacement);
    const auto stored = loadCandidate(song, original);
    CHECK(replaced.ok() && stored.ok());
    CHECK(replaced.value().record.resultHash == stored.value().record.resultHash);  // byte-identical notes (SC-001)
    CHECK(replaced.value().record.baseRevision == head.revision.id);
    auto inbox = buildApprovalInbox(song, sessions).take();
    const InboxItem* orig = itemOf(inbox, original);
    const InboxItem* repl = itemOf(inbox, p.replacement);
    CHECK(orig && orig->replacedBy == p.replacement && repl && !repl->stale && repl->replaces == original);

    // A second run stores nothing new (SC-002).
    const std::size_t afterFirst = events(store);
    auto again = actions.repreviewEquivalent();
    CHECK(again.ok() && again.value().empty());
    CHECK(events(store) == afterFirst);

    // Only the person approves; main changes only then.
    CHECK(!actions.decide(*repl, DecisionChoice::Approve, TaskActor::systemActor(), "").ok());
    CHECK(song.snapshot("main").value().revision.id == head.revision.id);
    auto approved = actions.decide(*repl, DecisionChoice::Approve, TaskActor::user(), "keep it");
    CHECK(approved.ok());
    CHECK(song.snapshot("main").value().revision.id != head.revision.id);
    CHECK(song.snapshot("main").value().revision.scoreHash != head.revision.scoreHash);
    std::printf("repreview_equivalent_check: %s path ok\n", name);
    return 0;
}

// A read-only store: the re-preview records nothing and says so.
int readOnly() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "equivalent-ro", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    GuidedMode guided(song, sessions, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    CHECK(guided.decidePlan(sid, DecisionChoice::Approve, TaskActor::user(), "plan ok").ok());
    const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
        auto r = guided.transition(t, from, n, to, a, "check");
        if (!r.ok()) return r.error();
        return okStatus();
    };
    auto move = [&](const std::string& key, TaskState to, const TaskActor& a) { return mgtest::moveTask(sessions, sid, key, to, a, gated); };
    for (const char* k : {"form@song", "harmony@song", "motif@song"})
        for (auto to : {TaskState::Ready, TaskState::Running, TaskState::Succeeded}) CHECK(move(k, to, TaskActor::systemActor()).ok());
    CHECK(move("bass@s02", TaskState::Ready, TaskActor::systemActor()).ok());
    CHECK(move("bass@s02", TaskState::Running, TaskActor::agent("bass_specialist")).ok());
    CHECK(mgtest::produceCandidate(song, sessions, sid, "bass@s02", "main", 47).ok());
    CHECK(move("bass@s02", TaskState::WaitingApproval, TaskActor::agent("bass_specialist")).ok());
    Composition edited = person.score();
    edited.tracks[0].notes.back().velocity = 70;
    CHECK(person.edit(edited, "softer ending").ok());
    CHECK(person.undo().ok());
    store.setReadOnly(true);
    const std::size_t before = events(store);
    ApprovalInboxActions actions(song, sessions, ids, mgtest::StepClock{});
    auto pv = actions.repreviewEquivalent();
    CHECK(!pv.ok() || (pv.value().size() == 1 && !pv.value().front().recorded));
    CHECK(events(store) == before);
    std::printf("repreview_equivalent_check: read-only ok\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN(repreview_equivalent_check) {
    if (run(Path::Undo) != 0) return 1;
    if (run(Path::Restore) != 0) return 1;
    if (readOnly() != 0) return 1;
    std::printf("repreview_equivalent_check: OK\n");
    return 0;
}
