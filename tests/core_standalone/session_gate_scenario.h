#pragma once
// MG-376 session integration gate scenario, shared by the Qt-free memory-store check (core.session_gate_standalone) and
// the SQLite file test (test_session_gate_sqlite). For each mode (guided on main, collaborative and autonomous on a
// draft): finished foundation tasks, a stored result (bass@s01), a running task whose request was dispatched (bass@s02,
// no-op sender: nothing leaves the process), a running task without a request (bass@s03); CRASH (every service dropped,
// no shutdown step); reopen: session restart rule then journal recovery; identical task ids and committed versions, no
// new or re-dispatched request, idempotent recovery; the person resumes, switches bass@s03 to another provider profile
// and abandons the unknown request; the person edits the target by hand and the older result is refused (guided) or held
// (collaborative/autonomous): the committed target equals the edit; a final restart leaves the fingerprint unchanged.
// Returns an empty string on success, else the failed check. No provider object is constructed.
#include <functional>
#include <memory>
#include <optional>
#include <string>

#include "midigenesis/orchestration/autonomous_mode.h"
#include "midigenesis/orchestration/collaborative_mode.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/session_gate.h"
#include "midigenesis/orchestration/task_assignment.h"
#include "midigenesis/workspace/request_journal.h"
#include "session_mode_fixture.h"

namespace session_gate {

using namespace mg;
using namespace mg::orch;

#define SG_CHECK(x) do { if (!(x)) return std::string("check failed: ") + #x + " (line " + std::to_string(__LINE__) + ")"; } while (0)
#define SG_OK(r) do { const auto& sg_r_ = (r); if (!sg_r_.ok()) return std::string("failed: ") + #r + ": " + sg_r_.error().code + " " + sg_r_.error().message + " (line " + std::to_string(__LINE__) + ")"; } while (0)

inline const char* kSwitchProfile = "pp_0011223344556677";

// The services of one "process": recreated after every restart.
struct Process {
    std::optional<ws::WorkspaceService> song;
    std::optional<SessionService> sessions;
    std::optional<ws::RequestJournal> journal;
    std::optional<AssignmentService> assignments;
    std::optional<GuidedMode> guided;
    std::optional<CollaborativeMode> collab;
    std::optional<AutonomousMode> autonomy;
    Process(ws::WorkspaceStore& store, bool create) {
        song.emplace(create ? ws::WorkspaceService::create(store, "session gate").take() : ws::WorkspaceService::open(store).take());
        sessions.emplace(store);
        journal.emplace(store);
        assignments.emplace(store);
        guided.emplace(*song, *sessions);
        collab.emplace(*song, *sessions);
        autonomy.emplace(*song, *sessions, *journal);
    }
    // The mode's own gate for every move.
    Status move(ws::SessionMode mode, const ws::SessionId& sid, const std::string& key, TaskState to, const TaskActor& actor) {
        const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState target, const TaskActor& a) -> Status {
            Result<TaskTransition> r = mode == ws::SessionMode::Guided         ? guided->transition(t, from, n, target, a, "gate")
                                       : mode == ws::SessionMode::Collaborative ? collab->transition(t, from, n, target, a, "gate")
                                                                                 : autonomy->transition(t, from, n, target, a, "gate");
            if (!r.ok()) return r.error();
            return okStatus();
        };
        return mgtest::moveTask(*sessions, sid, key, to, actor, gated);
    }
    // The task as stored now (valid until the next call).
    const SessionTaskView* task(const ws::SessionId& sid, const std::string& key) {
        last = sessions->load(sid).take();
        return last->task(key);
    }
    std::optional<SessionView> last;
};

inline std::string branchFor(ws::SessionMode mode) {
    return mode == ws::SessionMode::Guided ? std::string("main") : mode == ws::SessionMode::Collaborative ? std::string("draft-collab")
                                                                                                          : std::string("draft-auto");
}

inline std::string run(ws::SessionMode mode, const std::function<ws::WorkspaceStore&()>& open, const std::function<void()>& restart) {
    const std::string target = branchFor(mode);
    ws::SessionId sid;
    std::string s01Candidate, before, mainHashBefore, targetHashBefore;
    ws::AttemptId dispatched;
    RequestCensus censusBefore;
    // ---------------- before the crash ----------------
    {
        ws::WorkspaceStore& store = open();
        Process p(store, true);
        auto person = ws::DocumentBridge::attach(*p.song).take();
        SG_OK(person.edit(mgtest::modeSong(), "seed"));
        if (mode != ws::SessionMode::Guided) SG_OK(p.song->createBranch(target, ws::BranchKind::Draft, "main", ws::Actor::user()));
        auto created = mgtest::createModeSession(*p.sessions, mode, target);
        SG_OK(created);
        sid = created.value();
        if (mode == ws::SessionMode::Guided) {
            SG_OK(p.guided->decidePlan(sid, DecisionChoice::Approve, TaskActor::user(), "plan ok"));
        } else if (mode == ws::SessionMode::Collaborative) {
            SG_OK(p.collab->decidePlan(sid, DecisionChoice::Approve, TaskActor::user(), "plan ok"));
            Milestone all{"All", {}};
            for (const auto& t : p.sessions->load(sid).take().tasks) all.tasks.push_back(t.key);
            SG_OK(p.collab->defineMilestones(sid, {all}, TaskActor::user()));
        } else {
            SG_OK(p.autonomy->start(sid, AutonomyLimits{5, 3600, 0}, AcceptancePolicy::StageValid, TaskActor::user(), "five requests"));
        }
        const TaskActor sys = TaskActor::systemActor();
        for (const char* k : {"form@song", "harmony@song", "motif@song"}) {
            SG_OK(p.move(mode, sid, k, TaskState::Ready, sys));
            SG_OK(p.move(mode, sid, k, TaskState::Running, sys));
            SG_OK(p.move(mode, sid, k, TaskState::Succeeded, sys));
        }
        // bass@s01: a stored result (guided: waiting for the person's approval; others: still running).
        SG_OK(p.move(mode, sid, "bass@s01", TaskState::Ready, sys));
        SG_OK(p.move(mode, sid, "bass@s01", TaskState::Running, sys));
        auto c = mgtest::produceCandidate(*p.song, *p.sessions, sid, "bass@s01", target);
        SG_OK(c);
        s01Candidate = c.value().recordHash;
        if (mode == ws::SessionMode::Guided) SG_OK(p.move(mode, sid, "bass@s01", TaskState::WaitingApproval, TaskActor::agent("bass_specialist")));
        // bass@s02: a request recorded and dispatched (no-op sender), then the crash.
        SG_OK(p.move(mode, sid, "bass@s02", TaskState::Ready, sys));
        SG_OK(p.move(mode, sid, "bass@s02", TaskState::Running, sys));
        if (mode == ws::SessionMode::Autonomous) SG_OK(p.autonomy->admit(sid, 0));
        const auto* s02 = p.task(sid, "bass@s02");
        SG_OK(p.sessions->markDispatchIntent(s02->record.id, s02->transitionCount()));
        auto intent = p.journal->recordIntent(ws::IntentInput{s02->record.id, 0, true, std::string(64, 'e'), std::nullopt, std::nullopt, std::nullopt});
        SG_OK(intent);
        dispatched = intent.value().attempt;
        SG_OK(p.journal->dispatch(dispatched, [](ws::DispatchPermit permit) { return permit.consume(); }));
        // bass@s03: running without a request.
        SG_OK(p.move(mode, sid, "bass@s03", TaskState::Ready, sys));
        SG_OK(p.move(mode, sid, "bass@s03", TaskState::Running, sys));
        auto fp = sessionFingerprint(*p.song, sid);
        SG_OK(fp);
        before = fp.value().dump();
        mainHashBefore = fp.value()["main_hash"].asString();
        targetHashBefore = fp.value()["target_hash"].asString();
        auto census = requestCensus(store);
        SG_OK(census);
        censusBefore = census.value();
        SG_CHECK(censusBefore.attempts == 1 && censusBefore.dispatched == 1);
    }
    restart();  // CRASH: no shutdown step
    // ---------------- reopen ----------------
    std::string afterRecovery;
    {
        ws::WorkspaceStore& store = open();
        Process p(store, false);
        auto rec = p.sessions->recoverAfterRestart(sid);
        SG_OK(rec);
        SG_CHECK(rec.value().sessionInterrupted);
        SG_OK(p.journal->recover());
        auto fp = sessionFingerprint(*p.song, sid);
        SG_OK(fp);
        const Json& f = fp.value();
        const Json b = Json::parse(before).take();
        // Same task identities and keys; committed versions byte-identical.
        SG_CHECK(f["tasks"].size() == b["tasks"].size());
        for (std::size_t i = 0; i < b["tasks"].size(); ++i) {
            SG_CHECK(f["tasks"].asArray()[i]["id"].asString() == b["tasks"].asArray()[i]["id"].asString());
            SG_CHECK(f["tasks"].asArray()[i]["key"].asString() == b["tasks"].asArray()[i]["key"].asString());
        }
        SG_CHECK(f["main_hash"].asString() == mainHashBefore && f["target_hash"].asString() == targetHashBefore);
        SG_CHECK(p.task(sid, "bass@s02")->state == TaskState::Uncertain);
        SG_CHECK(p.task(sid, "bass@s03")->state == TaskState::Interrupted);
        SG_CHECK(p.task(sid, "form@song")->state == TaskState::Succeeded);
        SG_CHECK(p.task(sid, "bass@s01")->state == (mode == ws::SessionMode::Guided ? TaskState::WaitingApproval : TaskState::Interrupted));
        // Nothing sent or re-sent: same attempts, none in flight; the unknown request is the person's decision.
        auto census = requestCensus(store);
        SG_OK(census);
        SG_CHECK(census.value().attempts == censusBefore.attempts && census.value().dispatched == 0);
        SG_CHECK(census.value().byState.at("uncertain") == 1);
        auto pending = p.journal->pendingDecisions(100);
        SG_OK(pending);
        SG_CHECK(pending.value().size() == 1 && pending.value()[0].attempt.id == dispatched);
        afterRecovery = f.dump();
        // Recovery is idempotent.
        SG_OK(p.sessions->recoverAfterRestart(sid));
        SG_OK(p.journal->recover());
        SG_CHECK(sessionFingerprint(*p.song, sid).value().dump() == afterRecovery);
    }
    restart();
    // ---------------- the person resumes, switches a provider, settles the unknown request ----------------
    std::string beforeFinalRestart;
    {
        ws::WorkspaceStore& store = open();
        Process p(store, false);
        SG_CHECK(sessionFingerprint(*p.song, sid).value().dump() == afterRecovery);  // a plain reopen changes nothing
        SG_OK(p.sessions->resume(sid, TaskActor::user()));
        const auto* s03 = p.task(sid, "bass@s03");
        const ws::TaskId s03id = s03->record.id;
        TaskAssignment next = s03->assignment;
        next.providerProfile = kSwitchProfile;
        auto agentSwitch = p.assignments->reassign(s03id, s03->assignmentVersion, next, TaskActor::agent("bass_specialist"), "evade a limit");
        SG_CHECK(!agentSwitch.ok() && agentSwitch.error().code == "orch.assign.actor");
        TaskAssignment bad = next;
        bad.providerProfile = "qwen-local";
        SG_CHECK(!p.assignments->reassign(s03id, s03->assignmentVersion, bad, TaskActor::user(), "bad id").ok());
        SG_CHECK(p.task(sid, "bass@s03")->assignmentVersion == 1);
        {
            // A task whose request outcome is unknown cannot be switched to another provider.
            const auto* s02 = p.task(sid, "bass@s02");
            TaskAssignment other = s02->assignment;
            other.providerProfile = kSwitchProfile;
            auto refused = p.assignments->reassign(s02->record.id, s02->assignmentVersion, other, TaskActor::user(), "switch uncertain");
            SG_CHECK(!refused.ok() && refused.error().code == "orch.assign.state");
            SG_CHECK(p.task(sid, "bass@s02")->assignmentVersion == 1);
        }
        auto switched = p.assignments->reassign(s03id, 1, next, TaskActor::user(), "continue with the local model");
        SG_OK(switched);
        SG_CHECK(switched.value().version == 2 && switched.value().assignment.providerProfile == kSwitchProfile);
        SG_OK(p.move(mode, sid, "bass@s03", TaskState::Queued, TaskActor::user()));
        SG_CHECK(p.task(sid, "bass@s03")->record.id == s03id && p.task(sid, "bass@s03")->assignment.providerProfile == kSwitchProfile);
        // The unknown request: the person abandons it (it may have been charged and keeps counting), the task re-queued.
        ws::ResolveOptions keep;
        keep.keepTaskStatus = true;
        SG_CHECK(!p.journal->resolve(dispatched, ws::Resolution::Abandon, ws::Actor::agent("bass_specialist"), keep).ok());
        SG_OK(p.journal->resolve(dispatched, ws::Resolution::Abandon, ws::Actor::user(), keep));
        SG_OK(p.move(mode, sid, "bass@s02", TaskState::Queued, TaskActor::user()));
        auto census = requestCensus(store);
        SG_OK(census);
        SG_CHECK(census.value().attempts == censusBefore.attempts && census.value().dispatched == 0);  // nothing sent by switch or resume
        SG_CHECK(census.value().byState.at("cancelled") == 1);
        {
            // Abandoned after dispatch: kept as possibly charged (dispatch time recorded, MG-340 counting rule).
            auto rd = store.read();
            SG_OK(rd);
            auto a = rd.value()->attempt(dispatched);
            auto e = rd.value()->journalEntry(dispatched);
            SG_OK(a);
            SG_OK(e);
            SG_CHECK(a.value() && a.value()->state == ws::DispatchState::Cancelled && e.value() && e.value()->dispatchedAt.has_value());
        }
        // The person edits the target by hand; the result made before the edit must not overwrite it.
        auto person = ws::DocumentBridge::attach(*p.song, target).take();
        Composition edited = person.score();
        edited.tracks[0].notes[3].velocity = 41;
        SG_OK(person.edit(edited, "manual edit"));
        const std::string editedHash = p.song->snapshot(target).take().revision.envelopeHash;
        const std::string mainHash = p.song->snapshot("main").take().revision.envelopeHash;
        if (mode == ws::SessionMode::Guided) {
            auto approve = p.guided->decidePatch(sid, person, s01Candidate, DecisionChoice::Approve, TaskActor::user(), "looks good");
            SG_CHECK(!approve.ok());
            if (approve.error().code.find("stale") == std::string::npos) return "guided approval refused for another reason: " + approve.error().code;
            SG_CHECK(p.task(sid, "bass@s01")->state == TaskState::WaitingApproval);
        } else {
            SG_OK(p.move(mode, sid, "bass@s01", TaskState::Queued, TaskActor::user()));
            SG_OK(p.move(mode, sid, "bass@s01", TaskState::Ready, TaskActor::systemActor()));
            SG_OK(p.move(mode, sid, "bass@s01", TaskState::Running, TaskActor::systemActor()));
            auto staged = mode == ws::SessionMode::Collaborative ? p.collab->stage(sid, s01Candidate) : p.autonomy->stage(sid, s01Candidate);
            SG_OK(staged);
            SG_CHECK(staged.value().outcome == StagingOutcome::Held && staged.value().cause == "base_moved");
            SG_CHECK(p.task(sid, "bass@s01")->state == TaskState::WaitingApproval);
            SG_CHECK(p.song->snapshot("main").take().revision.envelopeHash == mainHashBefore);  // main untouched without promotion
        }
        SG_CHECK(p.song->snapshot(target).take().revision.envelopeHash == editedHash);  // no stale overwrite
        SG_CHECK(p.song->snapshot("main").take().revision.envelopeHash == mainHash);
        auto fp = sessionFingerprint(*p.song, sid);
        SG_OK(fp);
        SG_CHECK(fp.value()["target_hash"].asString() == editedHash);
        beforeFinalRestart = fp.value().dump();
    }
    restart();
    {
        ws::WorkspaceStore& store = open();
        Process p(store, false);
        SG_CHECK(sessionFingerprint(*p.song, sid).value().dump() == beforeFinalRestart);  // exact ids, states and versions
        auto census = requestCensus(store);
        SG_OK(census);
        SG_CHECK(census.value().attempts == censusBefore.attempts && census.value().dispatched == 0);
    }
    return {};
}

}  // namespace session_gate
