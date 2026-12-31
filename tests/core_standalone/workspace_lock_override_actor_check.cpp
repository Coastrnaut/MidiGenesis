// MG-1226 (owner PG-02 "Record the real actor") Qt-free check core.workspace_lock_override_actor: a command-line lock
// clear with --allow-lock-override records who really drove the command line (a person at a terminal, a script, an
// agent session), never the person's label for every caller; the classification of the driver; and a single commit that
// clears a lock and changes the formerly locked material is accepted only from a caller permitted to unlock, with
// nothing stored otherwise.
#include "mg_test_main.h"
#include <cstdio>
#include <map>
#include <optional>
#include <set>
#include <string>

#include "midigenesis/orchestration/provenance_badges.h"
#include "midigenesis/workspace/cli_driver.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;

mg::Composition scoreWith(int pitchOffset, bool lockSecond = false) {
    mg::Composition c;
    c.title = "Override";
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

ChangeRequest change(const Snapshot& base, mg::Composition score, ChangeKind kind, const std::string& reason) {
    ChangeRequest r;
    r.branch = base.branch.name;
    r.baseToken = base.token.str();
    r.proposed = envelopeFromScore(std::move(score)).value();
    r.kind = kind;
    r.reason = reason;
    return r;
}

int checkClassifier() {
    auto envOf = [](std::map<std::string, std::string> vars) {
        return EnvLookup([vars](std::string_view n) -> std::optional<std::string> {
            auto it = vars.find(std::string(n));
            if (it == vars.end()) return std::nullopt;
            return it->second;
        });
    };
    CHECK(classifyCliDriver(true, envOf({})) == CliDriver::Person);
    CHECK(classifyCliDriver(false, envOf({})) == CliDriver::Script);
    CHECK(classifyCliDriver(false, EnvLookup{}) == CliDriver::Script);
    for (const char* marker : kAgentSessionMarkers) {
        CHECK(classifyCliDriver(false, envOf({{marker, "1"}})) == CliDriver::AgentSession);
        CHECK(classifyCliDriver(true, envOf({{marker, "1"}})) == CliDriver::AgentSession);  // the marker wins over a terminal
        CHECK(classifyCliDriver(true, envOf({{marker, "0"}})) == CliDriver::Person);         // "0" and "" are not markers
        CHECK(classifyCliDriver(false, envOf({{marker, ""}})) == CliDriver::Script);
    }
    CHECK(classifyCliDriver(true, envOf({{"UNRELATED", "1"}})) == CliDriver::Person);
    // The library default never claims the person.
    CHECK(Actor::cli().driver == CliDriver::Script && Actor::cli(true).driver == CliDriver::Script);
    CHECK(cliDriverName(CliDriver::AgentSession) == "agent_session");
    return 0;
}

// One workspace with note 2 locked; returns 0 and fills `locked`.
struct Locked {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    Snapshot locked;
};
int makeLocked(Locked& w) {
    auto s = WorkspaceService::create(w.store, "override");
    CHECK(s.ok());
    w.svc.emplace(std::move(s).take());
    auto first = w.svc->snapshot("main").value();
    CHECK(w.svc->commit(change(first, scoreWith(0, true), ChangeKind::LockChange, "lock note 2"), Actor::user()).ok());
    w.locked = w.svc->snapshot("main").value();
    CHECK(w.locked.envelope.locks.notes.size() == 1);
    return 0;
}

int checkRecordedActor() {
    struct Case {
        Actor caller;
        std::string author;
        mg::orch::AuthorKind badge;
    };
    const Case cases[] = {
        {Actor::cli(true, CliDriver::Person), "user:lock-override", mg::orch::AuthorKind::Person},
        {Actor::cli(true, CliDriver::Script), "script:lock-override", mg::orch::AuthorKind::System},
        {Actor::cli(true, CliDriver::AgentSession), "agent-session:lock-override", mg::orch::AuthorKind::UnknownProvider},
        {Actor::user(), "user", mg::orch::AuthorKind::Person},  // the studio window: an interactive person
    };
    std::set<std::string> seen;
    for (const auto& c : cases) {
        Locked w;
        if (makeLocked(w) != 0) return 1;
        const std::size_t before = w.svc->history("main", 100).value().size();
        // Without the flag every command-line driver is refused and nothing is stored.
        if (c.caller.nonInteractive) {
            Actor noFlag = c.caller;
            noFlag.lockOverride = false;
            CHECK(CODE(w.svc->commit(change(w.locked, scoreWith(0), ChangeKind::LockChange, "unlock"), noFlag), "ws.service.lock_override_required"));
            CHECK(w.svc->history("main", 100).value().size() == before);
        }
        auto r = w.svc->commit(change(w.locked, scoreWith(0), ChangeKind::LockChange, "unlock"), c.caller);
        CHECK(r.ok());
        auto head = w.svc->snapshot("main").value();
        CHECK(head.envelope.locks.notes.empty());
        CHECK(head.revision.author == c.author);
        auto meta = w.svc->revisionMetadata(head.revision.id.str());
        CHECK(meta.ok() && meta->author == c.author && meta->authorType == ActorKind::User && meta->operation == "lock_change");
        CHECK(mg::orch::badgeForRevisionAuthor(c.author).kind == c.badge);
        seen.insert(c.author);
    }
    CHECK(seen.size() == 4);  // every caller has its own label (not the person's label for all)
    CHECK(isLockOverrideAuthor("user:lock-override") && isLockOverrideAuthor("script:lock-override") &&
          isLockOverrideAuthor("agent-session:lock-override") && !isLockOverrideAuthor("user"));
    for (CliDriver d : {CliDriver::Person, CliDriver::Script, CliDriver::AgentSession}) CHECK(std::string(lockOverrideAuthor(d)).size() <= 32);
    return 0;
}

int checkCombinedClearAndEdit() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "combined").take();
    auto first = svc.snapshot("main").value();
    CHECK(svc.commit(change(first, scoreWith(5), ChangeKind::ManualEdit, "other pitches"), Actor::user()).ok());
    const Snapshot other = svc.snapshot("main").value();
    CHECK(svc.commit(change(other, scoreWith(0), ChangeKind::ManualEdit, "pitches"), Actor::user()).ok());
    auto plain = svc.snapshot("main").value();
    CHECK(svc.commit(change(plain, scoreWith(0, true), ChangeKind::LockChange, "lock note 2"), Actor::user()).ok());
    const Snapshot locked = svc.snapshot("main").value();
    CHECK(svc.createBranch("draft", BranchKind::Draft, "main", Actor::user()).ok());
    auto lockedDraft = svc.snapshot("draft").value();
    // Restoring `other` clears the lock of note 2 AND changes its pitch in one commit.
    CHECK(other.envelope.score.tracks[0].notes[1].pitch != locked.envelope.score.tracks[0].notes[1].pitch);
    auto count = [&](const char* b) { return svc.history(b, 100).value().size(); };
    const std::size_t mainBefore = count("main"), draftBefore = count("draft");

    // Not permitted to unlock: an agent (on its draft), the command line without the flag. Refused, nothing stored.
    CHECK(CODE(svc.restore("draft", lockedDraft.token.str(), other.revision.id.str(), ChangeKind::Restore, "agent restore", Actor::agent("arranger")),
               "ws.service.not_permitted"));
    CHECK(CODE(svc.restore("main", locked.token.str(), other.revision.id.str(), ChangeKind::Restore, "script restore", Actor::cli(false, CliDriver::Script)),
               "ws.service.lock_override_required"));
    CHECK(CODE(svc.restore("main", locked.token.str(), other.revision.id.str(), ChangeKind::Restore, "agent shell restore",
                           Actor::cli(false, CliDriver::AgentSession)),
               "ws.service.lock_override_required"));
    // A lock_change that clears and edits stays refused even for a permitted person.
    auto unlockEdit = scoreWith(0);
    unlockEdit.tracks[0].notes[1].pitch += 7;
    CHECK(CODE(svc.commit(change(locked, unlockEdit, ChangeKind::LockChange, "unlock and edit"), Actor::cli(true, CliDriver::Person)),
               "ws.service.lock_change_content"));
    CHECK(count("main") == mainBefore && count("draft") == draftBefore);
    CHECK(svc.snapshot("main").value().revision.id == locked.revision.id && svc.snapshot("draft").value().revision.id == lockedDraft.revision.id);

    // MG-4688 (supersedes MG-1226 FR-007 for interactive callers): the person in the studio going back over locked material
    // is refused like any other change of it; they unlock first. Nothing is stored.
    CHECK(CODE(svc.restore("main", locked.token.str(), other.revision.id.str(), ChangeKind::Restore, "person restore", Actor::user()),
               "ws.service.locked"));
    CHECK(count("main") == mainBefore && svc.snapshot("main").value().revision.id == locked.revision.id);
    // Permitted: the command line with the flag (recorded with its real driver).
    auto byScript = svc.restore("draft", lockedDraft.token.str(), other.revision.id.str(), ChangeKind::Restore, "script restore",
                                Actor::cli(true, CliDriver::Script));
    CHECK(byScript.ok());
    CHECK(svc.snapshot("draft").value().revision.author == "script:lock-override");
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_lock_override_actor_check) {
    if (checkClassifier() != 0) return 1;
    if (checkRecordedActor() != 0) return 1;
    if (checkCombinedClearAndEdit() != 0) return 1;
    std::puts("workspace_lock_override_actor_check: OK");
    return 0;
}
