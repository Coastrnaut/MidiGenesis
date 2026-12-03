// MG-462 offline fallback choice (Qt-free, memory store). Offers are derived read-only from failed, interrupted,
// uncertain and paused remote tasks plus unmatched pauses; every target is the offline profile; only the person may
// choose; a task with an unknown request is blocked until that request is decided; the choice reassigns through the
// MG-360 history, resolves matching MG-493 pauses and leaves every stored candidate, proposal and decision unchanged.
// Nothing here talks to a provider: no ledger attempt or journal attempt is created by listing or choosing.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/ai/failover_policy.h"
#include "midigenesis/orchestration/offline_fallback.h"
#include "midigenesis/orchestration/resume_routing.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/task_assignment.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/provider_pause.h"
#include "midigenesis/workspace/request_journal.h"
#include "session_mode_fixture.h"

using namespace mg;
using namespace mg::ws;
using namespace mg::orch;

#define OF_CHECK(x) do { if (!(x)) { std::printf("offline_fallback_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

constexpr const char* kProfileA = "pp_00112233aabbccdd";
constexpr const char* kProfileB = "pp_1111222233334444";
constexpr const char* kProfileC = "pp_aaaabbbbccccdddd";
constexpr const char* kProfileD = "pp_9999888877776666";

struct Counts {
    std::size_t events = 0, decisions = 0, proposals = 0, attempts = 0, providerAttempts = 0;
    bool operator==(const Counts&) const = default;
};

Counts counts(WorkspaceStore& store) {
    auto rd = std::move(store.read()).take();
    Counts c;
    c.events = rd->events(100000).value().size();
    c.decisions = rd->decisions(100000).value().size();
    c.proposals = rd->proposals(std::nullopt, 100000).value().size();
    c.attempts = rd->attempts(std::nullopt, 100000).value().size();
    auto b = rd->sessionBudget("fallback-song").value();
    if (b) c.providerAttempts = rd->providerAttempts(b->id).value().size();
    return c;
}

Status setProfile(AssignmentService& a, const TaskId& task, const std::string& profile) {
    auto cur = a.current(task);
    if (!cur.ok()) return cur.error();
    TaskAssignment next = cur.value().assignment;
    next.providerProfile = profile;
    auto r = a.reassign(task, cur.value().version, next, TaskActor::user(), "fixture: remote provider");
    if (!r.ok()) return r.error();
    return okStatus();
}

const OfflineFallbackOffer* findOffer(const std::vector<OfflineFallbackOffer>& offers, const std::string& key) {
    for (const auto& o : offers)
        if (o.key == key) return &o;
    return nullptr;
}

bool has(const std::vector<FallbackSource>& v, FallbackSource s) {
    for (auto x : v)
        if (x == s) return true;
    return false;
}

std::string candidateFingerprint(WorkspaceService& song, const TaskId& task) {
    auto list = listCandidates(song, task);
    if (!list.ok()) return "error";
    std::string out;
    for (const auto& c : list.value()) out += c.recordHash + "|" + c.record.resultHash + ";";
    return out;
}

bool noSecretText(const std::string& s) {
    return s.find("sk-ant") == std::string::npos && s.find('@') == std::string::npos && s.find(":\\") == std::string::npos &&
           s.find("E minor") == std::string::npos;  // the brief (prompt text) is never echoed
}

}  // namespace

MG_TEST_MAIN(offline_fallback_check) {
    MemoryWorkspaceStore store;
    IdGenerator ids;
    auto song = WorkspaceService::create(store, "fallback", ids).take();
    auto person = DocumentBridge::attach(song).take();
    OF_CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    OF_CHECK(song.createBranch("draft-1", BranchKind::Draft, "main", Actor::user()).ok());
    OF_CHECK(song.createBranch("draft-2", BranchKind::Draft, "main", Actor::user()).ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    AssignmentService assignments(store, ids, mgtest::StepClock{});
    RequestJournal journal(store, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, SessionMode::Collaborative, "draft-1").take();
    const auto sys = TaskActor::systemActor();

    // Nothing failed yet: no offers.
    {
        auto none = offlineFallbackOffers(store);
        OF_CHECK(none.ok() && none->empty());
    }

    // form succeeds (offline); harmony fails at provider A after a candidate was stored; rhythm s01 interrupted at A;
    // rhythm s02 uncertain at B with an unknown request; rhythm s03 queued at C with a rate-limit pause; a pause for
    // melody at D matches no task (melody stays offline).
    const TaskId harmony = mgtest::taskId(sessions, sid, "harmony@song");
    const TaskId r1 = mgtest::taskId(sessions, sid, "rhythm@s01");
    const TaskId r2 = mgtest::taskId(sessions, sid, "rhythm@s02");
    const TaskId r3 = mgtest::taskId(sessions, sid, "rhythm@s03");
    const TaskId motif = mgtest::taskId(sessions, sid, "motif@song");
    OF_CHECK(setProfile(assignments, harmony, kProfileA).ok());
    OF_CHECK(setProfile(assignments, r1, kProfileA).ok());
    OF_CHECK(setProfile(assignments, r2, kProfileB).ok());
    OF_CHECK(setProfile(assignments, r3, kProfileC).ok());
    for (auto to : {TaskState::Ready, TaskState::Running, TaskState::Succeeded}) OF_CHECK(mgtest::moveTask(sessions, sid, "form@song", to, sys).ok());
    for (auto to : {TaskState::Ready, TaskState::Running}) OF_CHECK(mgtest::moveTask(sessions, sid, "harmony@song", to, sys).ok());
    auto cand = mgtest::produceCandidate(song, sessions, sid, "harmony@song", "draft-1");
    OF_CHECK(cand.ok());
    OF_CHECK(mgtest::moveTask(sessions, sid, "harmony@song", TaskState::Failed, sys).ok());
    for (auto to : {TaskState::Ready, TaskState::Running, TaskState::Interrupted}) OF_CHECK(mgtest::moveTask(sessions, sid, "rhythm@s01", to, sys).ok());
    for (auto to : {TaskState::Ready, TaskState::Running}) OF_CHECK(mgtest::moveTask(sessions, sid, "rhythm@s02", to, sys).ok());
    {
        // The request was dispatched, then the process died: the outcome is unknown and the task becomes uncertain.
        IntentInput in;
        in.task = r2;
        in.requestDigest = std::string(64, 'b');
        in.reserveMicros = 400;
        auto intent = journal.recordIntent(in);
        OF_CHECK(intent.ok());
        OF_CHECK(journal.beginDispatch(intent->attempt).ok());
        OF_CHECK(journal.recover().ok());
        auto v = sessions.load(sid);
        OF_CHECK(v.ok());
        if (v.value().task("rhythm@s02")->state == TaskState::Running)
            OF_CHECK(mgtest::moveTask(sessions, sid, "rhythm@s02", TaskState::Uncertain, sys).ok());
        OF_CHECK(sessions.load(sid).value().task("rhythm@s02")->state == TaskState::Uncertain);
    }
    ProviderBudgetLedger ledger(store, ids);
    OF_CHECK(ledger.openSession("fallback-song", BudgetLimitValues{}).ok());
    auto pauseFor = [&](const std::string& role, const std::string& profile) -> std::optional<ProviderAttemptId> {
        ReservationRequest r;
        r.sessionLabel = "fallback-song";
        r.role = role;
        r.providerProfile = profile;
        r.model = "m";
        r.inputTokens = 10;
        r.outputTokens = 10;
        auto pa = ledger.reserve(r);
        if (!pa.ok() || !ledger.markDispatched(pa->id).ok()) return std::nullopt;
        const auto limited = ai::makeFailure(ai::FailureKind::RateLimited, "http.429", "rate limited", 429, 1000);
        if (!ledger.settle(pa->id, Settlement{SettleOutcome::FailedSent, false, 0, 0, std::nullopt, "http.429"}).ok()) return std::nullopt;
        if (!ProviderPauseLog(store, ids).record(pa->id, ai::decideFailover(limited, false), limited).ok()) return std::nullopt;
        return pa->id;
    };
    const auto pauseC = pauseFor("rhythm_specialist", kProfileC);
    const auto pauseD = pauseFor("melody_specialist", kProfileD);
    OF_CHECK(pauseC && pauseD);
    // A second session that is cancelled: its failed remote task is never offered.
    const auto sid2 = mgtest::createModeSession(sessions, SessionMode::Collaborative, "draft-2").take();
    const TaskId cancelledTask = mgtest::taskId(sessions, sid2, "harmony@song");
    OF_CHECK(setProfile(assignments, cancelledTask, kProfileA).ok());
    OF_CHECK(sessions.cancel(sid2, TaskActor::user(), "fixture").ok());

    const std::string harmonyBefore = candidateFingerprint(song, harmony);
    OF_CHECK(harmonyBefore != "error" && !harmonyBefore.empty());

    // ---- US1/FR-001..003: offer matrix, read-only listing ----
    const Counts before = counts(store);
    auto offers = offlineFallbackOffers(store);
    OF_CHECK(offers.ok());
    OF_CHECK(counts(store) == before);  // listing writes nothing and reserves nothing
    OF_CHECK(offers->size() == 5);
    const auto* oh = findOffer(offers.value(), harmony.str());
    const auto* o1 = findOffer(offers.value(), r1.str());
    const auto* o2 = findOffer(offers.value(), r2.str());
    const auto* o3 = findOffer(offers.value(), r3.str());
    const auto* od = findOffer(offers.value(), pauseD->str());
    OF_CHECK(oh && o1 && o2 && o3 && od);
    OF_CHECK(!findOffer(offers.value(), motif.str()) && !findOffer(offers.value(), cancelledTask.str()));
    OF_CHECK(has(oh->sources, FallbackSource::TaskFailed) && oh->providerProfile == kProfileA && oh->role == "harmony_specialist");
    OF_CHECK(has(o1->sources, FallbackSource::TaskInterrupted));
    OF_CHECK(has(o2->sources, FallbackSource::TaskUncertain) && o2->blocked && !o2->blockedReason.empty());
    OF_CHECK(has(o3->sources, FallbackSource::ProviderPaused) && o3->pauses.size() == 1 && o3->pauses[0] == *pauseC);
    OF_CHECK(!od->task && od->pauses.size() == 1 && od->providerProfile == kProfileD && od->role == "melody_specialist");
    OF_CHECK(!oh->blocked && !o1->blocked && !o3->blocked && !od->blocked);
    // Order: task offers in session order, then pause-only offers.
    OF_CHECK(offers->back().key == pauseD->str());
    for (const auto& o : offers.value()) {
        OF_CHECK(o.target() == kOfflineProfile);  // SC-001: never a remote target
        OF_CHECK(o.label == kOfflineFallbackLabel);
        OF_CHECK(o.consequence.find("No request is sent") != std::string::npos && o.consequence.find("kept") != std::string::npos);
        OF_CHECK(!o.failure.empty());
        OF_CHECK(o.providerProfile != kOfflineProfile);
        OF_CHECK(noSecretText(o.failure + o.consequence + o.blockedReason + o.label));  // FR-012
    }
    OF_CHECK(o3->failure.find("rate_limited") != std::string::npos);

    // ---- US2/FR-004: only the person decides; unknown keys refused ----
    OfflineFallback fallback(store, ids, mgtest::StepClock{});
    auto agent = fallback.chooseOffline(oh->key, Actor::agent("harmony"));
    OF_CHECK(!agent.ok() && agent.error().code == "orch.fallback.not_permitted");
    auto system = fallback.chooseOffline(oh->key, Actor::system());
    OF_CHECK(!system.ok() && system.error().code == "orch.fallback.not_permitted");
    auto missing = fallback.chooseOffline(motif.str(), Actor::user());
    OF_CHECK(!missing.ok() && missing.error().code == "orch.fallback.missing");
    auto bogus = fallback.chooseOffline("pp_aaaabbbbccccdddd", Actor::user());
    OF_CHECK(!bogus.ok() && bogus.error().code == "orch.fallback.missing");
    OF_CHECK(counts(store) == before);

    // ---- US3/FR-006: blocked until the unknown request is decided; never resent ----
    auto blocked = fallback.chooseOffline(o2->key, Actor::user());
    OF_CHECK(!blocked.ok() && blocked.error().code == "orch.fallback.blocked");
    OF_CHECK(counts(store) == before);
    {
        auto pend = journal.pendingDecisions(100);
        OF_CHECK(pend.ok() && pend->size() == 1 && pend->front().attempt.task == r2);
    }

    // ---- US1/FR-005/FR-007: the choice ----
    const std::string harmonyKey = oh->key;
    auto chosen = fallback.chooseOffline(harmonyKey, Actor::user());
    OF_CHECK(chosen.ok());
    OF_CHECK(chosen->assignment && chosen->assignment->assignment.providerProfile == kOfflineProfile);
    OF_CHECK(chosen->assignment->actor == "user" && chosen->assignment->reason.find("continue offline") != std::string::npos);
    OF_CHECK(chosen->resolvedPauses.empty());
    OF_CHECK(candidateFingerprint(song, harmony) == harmonyBefore);  // SC-003
    {
        const Counts after = counts(store);
        OF_CHECK(after.decisions == before.decisions && after.proposals == before.proposals);
        OF_CHECK(after.attempts == before.attempts && after.providerAttempts == before.providerAttempts);  // nothing sent
        OF_CHECK(after.events == before.events + 1);  // exactly the assignment event
    }
    // The paused task: reassigned and its pause resolved as continue offline.
    auto chosen3 = fallback.chooseOffline(r3.str(), Actor::user());
    OF_CHECK(chosen3.ok() && chosen3->assignment && chosen3->resolvedPauses.size() == 1 && chosen3->resolvedPauses[0] == *pauseC);
    {
        auto pend = ProviderPauseLog(store, ids).pending();
        OF_CHECK(pend.ok() && pend->size() == 1 && pend->front().attempt == *pauseD);
    }
    // Pause-only offer: resolves that pause only, no assignment.
    const Counts beforeD = counts(store);
    auto chosenD = fallback.chooseOffline(pauseD->str(), Actor::user());
    OF_CHECK(chosenD.ok() && !chosenD->assignment && chosenD->resolvedPauses.size() == 1);
    OF_CHECK(counts(store).providerAttempts == beforeD.providerAttempts);
    {
        auto pend = ProviderPauseLog(store, ids).pending();
        OF_CHECK(pend.ok() && pend->empty());
        auto ev = std::move(store.read()).take()->eventsFor(pauseD->str()).value();
        bool resolvedOffline = false;
        for (const auto& e : ev)
            if (e.kind == "provider.pause_resolved" && e.payload.find("continue_offline") != std::string::npos) resolvedOffline = true;
        OF_CHECK(resolvedOffline);
    }
    // Chosen offers are gone; a second choice of the same key is refused (no double write).
    auto again = fallback.chooseOffline(harmonyKey, Actor::user());
    OF_CHECK(!again.ok() && again.error().code == "orch.fallback.missing");
    auto rest = offlineFallbackOffers(store);
    OF_CHECK(rest.ok() && rest->size() == 2);  // r1 (interrupted) and r2 (blocked)

    // The person abandons the unknown request through its own authority (never resent).
    {
        auto pend = journal.pendingDecisions(100);
        OF_CHECK(pend.ok() && pend->size() == 1);
        OF_CHECK(journal.resolve(pend->front().attempt.id, Resolution::Abandon, Actor::user()).ok());
        auto still = offlineFallbackOffers(store);
        OF_CHECK(still.ok());
        const auto* s2 = findOffer(still.value(), r2.str());
        // Abandoning the uncertain request cancels the task (MG-341): finished work is no longer offered.
        OF_CHECK(sessions.load(sid).value().task("rhythm@s02")->state == TaskState::Cancelled);
        OF_CHECK(!s2);
    }

    // FR-011 recovery path: a pause resolved elsewhere meanwhile is skipped, the reassignment still happens.
    {
        const auto pauseA = pauseFor("rhythm_specialist", kProfileA);  // matches r1 (rhythm at A)
        OF_CHECK(pauseA.has_value());
        auto withPause = offlineFallbackOffers(store);
        OF_CHECK(withPause.ok());
        const auto* p1 = findOffer(withPause.value(), r1.str());
        OF_CHECK(p1 && p1->pauses.size() == 1 && has(p1->sources, FallbackSource::ProviderPaused));
        OF_CHECK(ProviderPauseLog(store, ids).resolve(*pauseA, PauseResolution{ai::PauseChoice::Cancel, {}, false}, Actor::user()).ok());
        // The offer computed before the other resolution still names the pause; choosing re-derives and skips nothing
        // because the pause is no longer pending; the task is reassigned.
        auto c1 = fallback.chooseOffline(r1.str(), Actor::user());
        OF_CHECK(c1.ok() && c1->assignment && c1->resolvedPauses.empty());
    }

    std::printf("offline_fallback_check: OK (offers 5, blocked 1, refused actors 2, candidates unchanged, attempts unchanged)\n");
    return 0;
}
