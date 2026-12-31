// MG-1622 backlog.cap_0225.ac04_agent_cannot_change_lock (narrowed by the PM ruling of 2026-12-24: the passed MG-1226 rule
// stands; the agent-session refusal moves to MG-4632, not built). On an in-memory song with two tracks and note 2 of track 1
// locked: an agent-session command-line caller (MG-1226 driver AgentSession) cannot clear the lock or restore the version
// before it WITHOUT --allow-lock-override (ws.service.lock_override_required, nothing stored); with the flag the change is
// stored and recorded as agent-session:lock-override, like the person (user:) and a script (script:). An agent through the
// musical tools is refused as today; an agent session's edit of unlocked material is stored as today.
// Qt-free; no provider, no spend.
#include "mg_test_main.h"
#include <cstdio>
#include <functional>
#include <string>

#include "midigenesis/workspace/cli_driver.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

#define CHECK(x) do { if (!(x)) { std::printf("agent_lock_guard_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::ws;

ChangeRequest request(WorkspaceService& s, ChangeKind kind, const std::function<void(Composition&)>& change) {
    auto snap = s.snapshot("main").take();
    Composition score = snap.envelope.score;
    change(score);
    ChangeRequest r;
    r.branch = "main";
    r.baseToken = snap.token.str();
    r.proposed = envelopeFromScore(score, snap.envelope.constraints).take();
    r.kind = kind;
    r.reason = "agent lock guard";
    return r;
}

struct Song {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    std::string lockingRevision;
};

int makeSong(Song& w) {
    w.svc.emplace(WorkspaceService::create(w.store, "agent-lock").take());
    auto& s = *w.svc;
    CHECK(s.commit(request(s, ChangeKind::ManualEdit, [](Composition& c) {
                       for (const char* name : {"Lead", "Bass"}) {
                           Track t;
                           t.id = c.allocateId();
                           t.name = name;
                           t.notes.push_back({c.allocateId(), 0, 480, 60, 90});
                           t.notes.push_back({c.allocateId(), 480, 480, 62, 90});
                           c.tracks.push_back(t);
                       }
                   }),
                   Actor::user())
              .ok());
    // An earlier version without the lock, then the person's lock change.
    auto locked = s.commit(request(s, ChangeKind::LockChange, [](Composition& c) { c.tracks[0].notes[1].locked = true; }), Actor::user());
    CHECK(locked.ok());
    w.lockingRevision = locked.value().revision.str();
    return 0;
}

std::string headToken(WorkspaceService& s) { return s.snapshot("main").take().token.str(); }
std::size_t historyOf(WorkspaceService& s) { return s.history("main", 100).take().size(); }

bool refusedWithoutFlag(const Result<CommitResult>& r) {
    if (r.ok()) return false;
    std::printf("refused: %s %s\n", r.error().code.c_str(), r.error().message.c_str());
    return r.error().code == "ws.service.lock_override_required" && r.error().message.find("--allow-lock-override") != std::string::npos &&
           r.error().message.find("nothing was stored") != std::string::npos;
}

}  // namespace

MG_TEST_MAIN(agent_lock_guard_check) {
    {
        Song w;
        if (makeSong(w) != 0) return 1;
        auto& s = *w.svc;
        const std::string head = headToken(s);
        const std::size_t before = historyOf(s);
        const auto clearNote = [](Composition& c) { c.tracks[0].notes[1].locked = false; };
        // MG-1226 (restored): clear and restore without the flag are refused, nothing stored.
        CHECK(refusedWithoutFlag(s.commit(request(s, ChangeKind::LockChange, clearNote), Actor::cli(false, CliDriver::AgentSession))));
        CHECK(headToken(s) == head && historyOf(s) == before);
        auto snapNow = s.snapshot("main").take();
        // The version just before the lock change (its base) carries no lock.
        auto meta = s.revisionMetadata(w.lockingRevision).take();
        CHECK(meta.baseRevision.has_value());
        CHECK(refusedWithoutFlag(s.restore("main", snapNow.token.str(), meta.baseRevision->str(), ChangeKind::Restore, "agent restore",
                                           Actor::cli(false, CliDriver::AgentSession))));
        CHECK(headToken(s) == head && historyOf(s) == before);
        // An agent through the musical tools: refused as today. On a draft of its own (an agent never writes main), so only the lock
        // rule can refuse it.
        CHECK(s.createBranch("agent-draft", BranchKind::Draft, "main", Actor::user()).ok());
        auto patch = request(s, ChangeKind::AgentPatch, [](Composition& c) { c.tracks[1].locked = true; });
        patch.branch = "agent-draft";
        patch.baseToken = s.snapshot("agent-draft").take().token.str();
        auto viaTools = s.commit(patch, Actor::agent("arranger"));
        CHECK(!viaTools.ok() && viaTools.error().code == "ws.service.not_permitted");
        CHECK(headToken(s) == head && historyOf(s) == before);
        // FR-004: an agent session's edit of unlocked material is stored as today.
        auto edit = s.commit(request(s, ChangeKind::ManualEdit, [](Composition& c) { c.tracks[1].notes[0].pitch += 2; }),
                             Actor::cli(false, CliDriver::AgentSession));
        CHECK(edit.ok());
        CHECK(historyOf(s) == before + 1);
        // MG-1226 (restored): an agent session with the flag clears the lock, recorded as its own driver.
        auto agentFlag = s.commit(request(s, ChangeKind::LockChange, clearNote), Actor::cli(true, CliDriver::AgentSession));
        CHECK(agentFlag.ok());
        CHECK(s.revisionMetadata(agentFlag.value().revision.str()).take().author == "agent-session:lock-override");
    }
    {  // FR-003: the person at a terminal with the flag still clears the lock, recorded as today.
        Song w;
        if (makeSong(w) != 0) return 1;
        auto& s = *w.svc;
        auto person = s.commit(request(s, ChangeKind::LockChange, [](Composition& c) { c.tracks[0].notes[1].locked = false; }),
                               Actor::cli(true, CliDriver::Person));
        CHECK(person.ok());
        CHECK(s.revisionMetadata(person.value().revision.str()).take().author == "user:lock-override");
    }
    {  // FR-003: a script with the flag keeps today's rule and record.
        Song w;
        if (makeSong(w) != 0) return 1;
        auto& s = *w.svc;
        auto script = s.commit(request(s, ChangeKind::LockChange, [](Composition& c) { c.tracks[0].notes[1].locked = false; }),
                               Actor::cli(true, CliDriver::Script));
        CHECK(script.ok());
        CHECK(s.revisionMetadata(script.value().revision.str()).take().author == "script:lock-override");
    }
    {  // FR-003/FR-004: a song text compiled from an agent session that declares a lock is no lock change: refused as such.
        MemoryWorkspaceStore store;
        auto s = WorkspaceService::create(store, "agent-compile").take();
        auto compiled = s.commit(request(s, ChangeKind::MglCompile, [](Composition& c) {
                                     Track t;
                                     t.id = c.allocateId();
                                     t.name = "Lead";
                                     t.locked = true;
                                     t.notes.push_back({c.allocateId(), 0, 480, 60, 90});
                                     c.tracks.push_back(t);
                                 }),
                                 Actor::cli(false, CliDriver::AgentSession));
        CHECK(!compiled.ok() && compiled.error().code == "ws.service.locked");
        CHECK(historyOf(s) == 1);
    }
    // FR-005: an earlier agent-session override record still reads as one.
    CHECK(isLockOverrideAuthor("agent-session:lock-override"));
    std::printf("agent_lock_guard_check: OK (agent-session clear and restore need the flag; with it recorded as agent-session; person and script unchanged)\n");
    return 0;
}
