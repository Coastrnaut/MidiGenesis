// MG-468 role task cards (Qt-free, every preset): cards are generated from durable task records only. A session on the
// memory store holds an offline queued task, a provider task (reassigned, running, dispatch intent, one attempt with
// reported usage linked through the journal to the provider ledger and one attempt with unknown usage), a succeeded
// task with a stored offline candidate and a task with a mock-provider candidate. Every card field equals the stored
// value (oracle read back from the store), unknown usage stays unknown, the mock is never shown as a model, a changed
// record changes the card, the role filter keeps queue order, and reading writes nothing.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/orchestration/agent_viz.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/role_task_cards.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/task_assignment.h"
#include "midigenesis/orchestration/task_dag.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace {
int failures = 0;
void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}
bool has(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }

using namespace mg;
using namespace mg::orch;
constexpr Tick kBar = 1920;

Composition song() {
    Composition c;
    c.sections = {{"verse", "verse", 0, 8, 0.5, 0.5, false}};
    Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    for (int b = 0; b < 8; ++b) {
        Note n;
        n.id = c.allocateId();
        n.start = b * kBar;
        n.duration = 480;
        n.pitch = 40;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

std::string digest(ws::WorkspaceStore& store) {
    auto r = store.read().value();
    std::string d = std::to_string(r->maxSequence().value()) + "|" + std::to_string(r->events(100000).value().size());
    auto sessions = r->sessions().value();
    for (const auto& s : sessions) {
        auto tasks = r->tasks(s.id).value();
        for (const auto& t : tasks) d += t.id.str() + std::to_string(t.updatedAt.ms);
        d += "|a" + std::to_string(r->attemptsForSession(s.id).value().size());
    }
    return d;
}

const TaskCard* card(const TaskCardSet& set, const std::string& key) {
    for (const auto& c : set.cards)
        if (c.key == key) return &c;
    return nullptr;
}
}  // namespace

MG_TEST_MAIN(agentviz_task_cards_check) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);  // keep every line if a check crashes
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "cards").take();
    auto person = ws::DocumentBridge::attach(svc).take();
    check(person.edit(song(), "seed").ok(), "seed");
    auto& ids = ws::processIdGenerator();
    SessionService sessions(store);
    DurableSessionConfig cfg;
    cfg.branch = "main";
    auto created = sessions.create(cfg, planSongDag({{"verse", 1, 8}}).value(), TaskActor::user());
    check(created.ok(), "session");
    if (!created.ok()) return 1;
    const auto sid = created.value().record.id;
    auto taskOf = [&](const char* key) { return created.value().task(key)->record.id; };
    const auto sys = TaskActor::systemActor();

    // Provider task: harmony reassigned to a provider profile (version 2), running, dispatch intent recorded.
    const std::string profile = "pp_0123456789abcdef";
    {
        AssignmentService assign(store);
        auto cur = assign.current(taskOf("harmony@song"));
        check(cur.ok(), "current assignment");
        auto next = cur.value().assignment;
        next.providerProfile = profile;
        next.scope.tracks = {"Bass"};
        check(assign.reassign(taskOf("harmony@song"), 1, next, TaskActor::user(), "use the provider").ok(), "reassigned");
    }
    check(sessions.transition(taskOf("harmony@song"), TaskState::Queued, 0, TaskState::Ready, sys, "").ok(), "ready");
    check(sessions.transition(taskOf("harmony@song"), TaskState::Ready, 1, TaskState::Running, sys, "prerequisites met").ok(), "running");
    check(sessions.markDispatchIntent(taskOf("harmony@song"), 2).ok(), "dispatch intent");

    // Two attempts: one reported usage through the journal and the provider ledger, one unknown.
    ws::AttemptId knownAttempt, unknownAttempt;
    {
        auto tx = store.write().value();
        const ws::UtcTime at{1700000000000};
        ws::ProviderBudgetRecord budget;
        budget.id = ids.next<ws::IdKind::Budget>().value();
        budget.kind = ws::BudgetKind::Session;
        budget.sessionLabel = "cards";
        budget.limits.currency = "USD";
        budget.createdAt = at;
        check(tx->insertProviderBudget(budget).ok(), "budget row");
        ws::ProviderAttemptRecord pa;
        pa.id = ids.next<ws::IdKind::ProviderAttempt>().value();
        pa.sessionBudget = budget.id;
        pa.role = "harmony_specialist";
        pa.providerProfile = profile;
        pa.model = "test-model-label";
        pa.state = ws::AttemptState::Completed;
        pa.dispatched = true;
        pa.reservedInputTokens = 1000;
        pa.reservedOutputTokens = 1000;
        pa.reservedCostMicros = 2500;
        pa.usageKnown = true;
        pa.inputTokens = 120;
        pa.outputTokens = 300;
        pa.costMicros = 1500;
        pa.createdAt = pa.updatedAt = at;
        check(tx->insertProviderAttempt(pa).ok(), "provider attempt row");
        ws::AttemptRecord a;
        a.id = knownAttempt = ids.next<ws::IdKind::Attempt>().value();
        a.task = taskOf("harmony@song");
        a.state = ws::DispatchState::Completed;
        a.reservedBudgetMicros = 2500;
        a.usage.known = true;
        a.usage.inputTokens = 120;
        a.usage.outputTokens = 300;
        a.usage.costMicros = 1500;
        a.createdAt = a.updatedAt = at;
        check(tx->insertAttempt(a).ok(), "attempt row");
        ws::JournalEntry j;
        j.attempt = a.id;
        j.requestDigest = std::string(64, 'a');
        j.dispatchedAt = at;
        j.responseState = ws::ResponseState::Complete;
        j.createdAt = j.updatedAt = at;
        j.providerAttempt = pa.id;
        check(tx->insertJournalEntry(j).ok(), "journal row");
        ws::AttemptRecord u;
        u.id = unknownAttempt = ids.next<ws::IdKind::Attempt>().value();
        u.task = taskOf("harmony@song");
        u.state = ws::DispatchState::Uncertain;
        u.reservedBudgetMicros = 1000;
        u.createdAt = u.updatedAt = ws::UtcTime{1700000001000};
        check(tx->insertAttempt(u).ok(), "unknown attempt row");
        check(tx->commit().ok(), "commit attempts");
    }

    // Succeeded form task with an offline candidate; motif task with a mock candidate.
    const auto base = svc.snapshot("main").take();
    auto storeCand = [&](const ws::TaskId& task, CandidateProvenance prov, int pitch) {
        NotePatch p;
        p.add = {NoteAdd{"Bass", pitch, 2 * kBar + 960, 240, 90}};
        const auto r = checkNotePatch(base.envelope.score, IngestScope::bars(prov.role, 1, 8, {"Bass"}), p);
        check(r.outcome == IngestOutcome::Accepted, "patch accepted");
        auto s = storeIngestedCandidate(svc, ids, task, prov, base, r, ws::UtcTime{1700000002000});
        check(s.ok(), "candidate stored");
        return s.ok() ? s.value() : StoredCandidate{};
    };
    const auto formCand = storeCand(taskOf("form@song"), CandidateProvenance{"form_specialist", "offline", "", false}, 43);
    check(sessions.transition(taskOf("form@song"), TaskState::Queued, 0, TaskState::Ready, sys, "").ok(), "form ready");
    check(sessions.transition(taskOf("form@song"), TaskState::Ready, 1, TaskState::Running, sys, "").ok(), "form running");
    check(sessions.transition(taskOf("form@song"), TaskState::Running, 2, TaskState::Succeeded, sys, "form plan stored").ok(), "form succeeded");
    storeCand(taskOf("motif@song"), CandidateProvenance{"melody_specialist", profile, "scripted-mock", true}, 45);

    const std::string before = digest(store);
    auto set = roleTaskCardsFor(svc, sid);
    check(set.ok(), "cards loaded");
    if (!set.ok()) {
        std::printf("error %s %s\n", set.error().code.c_str(), set.error().message.c_str());
        return 1;
    }
    check(digest(store) == before, "reading writes nothing");
    check(set.value().cards.size() == created.value().tasks.size(), "one card per task");
    for (std::size_t i = 0; i < set.value().cards.size() && i < created.value().tasks.size(); ++i)
        check(set.value().cards[i].key == created.value().tasks[i].key, "queue order");

    // Oracle from the stored rows.
    {
        auto rd = store.read().value();
        auto rows = rd->tasks(sid).value();
        for (const auto& row : rows) {
            const TaskCard* c = nullptr;
            for (const auto& x : set.value().cards)
                if (x.task == row.id) c = &x;
            check(c != nullptr, "card for every task row");
            if (!c) continue;
            check(c->role == row.role && c->providerProfile == row.providerProfile, "role and profile mirror the row");
            check(c->budget.callBudget == row.callBudget, "call budget from the row");
        }
    }

    const TaskCard* bass = card(set.value(), "bass@s01");
    check(bass && bass->region == "verse, bars 1-8" && bass->tracks.empty(), "bass region and tracks");
    check(bass && bass->providerText == "offline (native algorithms)" && bass->modelText() == "no model (offline native algorithms)", "offline provider");
    check(bass && bass->state == TaskState::Queued && bass->assignmentVersion == 1 && !bass->lastResult.present, "bass queued, v1, no result");
    check(bass && has(bass->text(), "no stored result yet") && has(bass->text(), "calls 0 of"), "bass text");

    const TaskCard* harmony = card(set.value(), "harmony@song");
    check(harmony && harmony->assignmentVersion == 2 && harmony->providerProfile == profile, "harmony v2 provider");
    check(harmony && harmony->tracks == std::vector<std::string>{"Bass"} && harmony->region == "whole song", "harmony scope");
    check(harmony && harmony->model == "test-model-label" && !harmony->mock, "model from the ledger");
    check(harmony && harmony->dispatchIntent && has(harmony->text(), "a request may have been sent"), "dispatch intent shown");
    check(harmony && harmony->lastReason == "prerequisites met", "last reason");
    check(harmony && harmony->budget.attempts == 2 && harmony->budget.reservedMicros == 3500, "attempts and reservation");
    check(harmony && harmony->budget.usageKnownAttempts == 1 && harmony->budget.usageUnknownAttempts == 1, "known/unknown split");
    check(harmony && harmony->budget.inputTokens == 120 && harmony->budget.outputTokens == 300 && harmony->budget.costMicros == 1500,
          "reported usage only");
    check(harmony && harmony->budget.currency == "USD", "currency label");
    check(harmony && has(harmony->budget.text(), "usage unknown for 1 attempt"), "unknown usage worded");

    const TaskCard* form = card(set.value(), "form@song");
    check(form && form->state == TaskState::Succeeded && form->lastResult.present, "form succeeded with result");
    check(form && form->lastResult.candidateRevision == formCand.record.candidateRevision.str() &&
              form->lastResult.candidateBranch == formCand.record.candidateBranch && form->lastResult.added == formCand.record.evaluation.added,
          "last result equals the stored candidate");
    check(form && form->lastResult.added == 1 && form->lastResult.provenance == "offline algorithmic (no model)", "offline result");
    // The person's decision comes from the MG-473 handoff view (no decision recorded yet).
    check(form && form->lastResult.decision == "undecided" && has(form->text(), "decision: undecided"), "decision from the handoff view");

    const TaskCard* motif = card(set.value(), "motif@song");
    check(motif && motif->mock && motif->modelText() == "mock provider (protocol test, not a real model)", "mock labelled");
    check(motif && !has(motif->text(), "model scripted-mock"), "mock model never shown as a model");
    // MG-471 badges on the last-result line.
    check(motif && has(motif->text(), "authorship:") && has(motif->lastResult.badge, "mock - scripted test result, not a real model"), "mock badge on the card");
    check(form && has(form->lastResult.badge, "algorithmic - native algorithms (no model)"), "offline badge on the card");

    for (const auto& c : set.value().cards) {
        check(!containsPercentOrEstimate(c.text()), "no percent or estimate");
        check(c.title().find(std::string(vizCue(taskStateName(c.state)).symbol)) == 0, "title starts with the state symbol");
    }
    check(set.value().forRole("harmony_specialist").size() == 1, "role filter");
    check(set.value().forRole("percussion_specialist").empty(), "no cards for an unused role");

    // A changed record changes the card (cards are regenerated, not cached).
    check(sessions.transition(taskOf("bass@s01"), TaskState::Queued, 0, TaskState::Cancelled, TaskActor::user(), "not needed").ok(), "bass cancel");
    auto again = roleTaskCardsFor(svc, sid);
    check(again.ok() && card(again.value(), "bass@s01")->state == TaskState::Cancelled &&
              card(again.value(), "bass@s01")->lastReason == "not needed",
          "card follows the stored record");

    // Missing session: error, no invented cards.
    check(!roleTaskCardsFor(svc, ids.next<ws::IdKind::Session>().value()).ok(), "missing session refused");

    if (failures == 0) std::printf("agentviz_task_cards_check: OK (%zu cards)\n", set.value().cards.size());
    return failures == 0 ? 0 : 1;
}
