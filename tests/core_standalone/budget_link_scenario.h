#pragma once
// Integration of the MG-340/MG-341 request journal with the MG-485 provider budget ledger (migration 0006), shared by
// the Qt-free memory-store check and the SQLite file test. One dispatched request whose money reservation is held by a
// ledger row is charged exactly once across both views (journal budget usage, ledger usage, the single accounted
// total), before and after crash recovery (both recoveries run; nothing is re-sent or re-reserved), and after a normal
// settle. A DispatchPermit is move-only and single-use. Returns an empty string on success, else the failed check.
#include <functional>
#include <string>
#include <type_traits>

#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/service.h"

namespace budget_link {

using namespace mg::ws;

// A faulty transport must not be able to duplicate a permit.
static_assert(!std::is_copy_constructible_v<DispatchPermit>, "DispatchPermit must not be copyable");
static_assert(!std::is_copy_assignable_v<DispatchPermit>, "DispatchPermit must not be copy-assignable");
static_assert(std::is_nothrow_move_constructible_v<DispatchPermit>, "DispatchPermit is handed to the sender by move");

#define BL_CHECK(x) do { if (!(x)) return std::string("check failed: ") + #x + " (line " + std::to_string(__LINE__) + ")"; } while (0)

inline const std::string kLabel = "song-1";
inline const std::string kDigest(64, 'c');

struct Ids {
    SessionId session;
    TaskId task;
};

inline ReservationRequest reservation(std::int64_t costMicros) {
    ReservationRequest r;
    r.sessionLabel = kLabel;
    r.role = "melody";
    r.providerProfile = "prof_claude_default";
    r.model = "claude-model";
    r.inputTokens = 1000;
    r.outputTokens = 500;
    r.costMicros = costMicros;
    return r;
}

// `open()` returns the store; `restart()` simulates a process crash and restart (drops and reopens a file store; the
// memory store keeps its state). Ledger and journal objects are recreated after each restart.
inline std::string run(const std::function<WorkspaceStore&()>& open, const std::function<void()>& restart) {
    Ids ids;
    {
        WorkspaceStore& store = open();
        auto svc = WorkspaceService::create(store, "budget link");
        BL_CHECK(svc.ok());
        auto head = svc.value().snapshot("main");
        BL_CHECK(head.ok());
        IdGenerator& g = processIdGenerator();
        auto tx = std::move(store.write()).take();  // released below: a store has one transaction at a time
        const UtcTime t = utcNow();
        WorkspaceSessionRecord s{g.next<IdKind::Session>().value(), head->branch.id, SessionMode::Guided, std::nullopt, "{}",
                                 SessionStatus::Active, t, t};
        TaskRecord task;
        task.id = g.next<IdKind::Task>().value();
        task.session = s.id;
        task.role = "melody";
        task.baseRevision = head->revision.id;
        task.providerProfile = "prof_claude_default";
        task.createdAt = task.updatedAt = t;
        BL_CHECK(tx->insertSession(s).ok());
        BL_CHECK(tx->insertTask(task).ok());
        BL_CHECK(tx->commit().ok());
        tx.reset();
        ids = {s.id, task.id};
        BudgetLimitValues limits;
        limits.maxCostMicros = 1'000'000;
        BL_CHECK(ProviderBudgetLedger(store).openSession(kLabel, limits).ok());
    }

    // 1. Reserve in the ledger, record the linked intent, dispatch once with a single-use permit, then "crash" before
    //    any settle or receipt.
    ProviderAttemptId first;
    AttemptId firstAttempt;
    {
        WorkspaceStore& store = open();
        ProviderBudgetLedger ledger(store);
        RequestJournal journal(store);
        auto pa = ledger.reserve(reservation(5000));
        BL_CHECK(pa.ok());
        first = pa->id;
        IntentInput in;
        in.task = ids.task;
        in.requestDigest = kDigest;
        in.providerAttempt = first;
        // The journal keeps no reservation of its own for a linked request.
        in.reserveMicros = 10;
        BL_CHECK(!journal.recordIntent(in).ok() && journal.recordIntent(in).error().code == "ws.journal.invalid");
        in.reserveMicros = 0;
        auto intent = journal.recordIntent(in);
        BL_CHECK(intent.ok() && intent->sessionCountedMicros == 5000);
        firstAttempt = intent->attempt;
        // One ledger row backs at most one request.
        BL_CHECK(!journal.recordIntent(in).ok());
        {
            auto rd = std::move(store.read()).take();
            auto a = rd->attempt(firstAttempt).value();
            auto e = rd->journalEntry(firstAttempt).value();
            BL_CHECK(a && a->reservedBudgetMicros == 0);
            BL_CHECK(e && e->providerAttempt && *e->providerAttempt == first);
        }
        int sends = 0;
        std::string second;
        auto transport = [&](DispatchPermit permit) -> mg::Status {
            if (!permit.valid()) return mg::Status::fail("test.permit", "permit not live");
            if (auto c = permit.consume(); !c.ok()) return c;
            if (auto m = ledger.markDispatched(first); !m.ok()) return m.error();
            ++sends;  // the request bytes go out here
            // A faulty transport retrying on the same permit is refused before anything is sent.
            if (auto again = permit.consume(); again.ok()) ++sends;
            else second = again.error().code;
            DispatchPermit moved(std::move(permit));
            if (moved.valid() || permit.valid()) ++sends;  // spent permits stay spent after a move
            return mg::okStatus();
        };
        BL_CHECK(journal.dispatch(firstAttempt, transport).ok());
        BL_CHECK(sends == 1 && second == "ws.journal.permit_spent");
        BL_CHECK(!journal.dispatch(firstAttempt, transport).ok() && sends == 1);  // never twice
        auto j = journal.budgetUsage(ids.session);
        auto l = ledger.usage(kLabel);
        auto total = journal.accountedMicros(ids.session, kLabel);
        BL_CHECK(j.ok() && l.ok() && total.ok());
        BL_CHECK(j->countedMicros == 5000 && l->knownCostMicros == 5000 && total.value() == 5000);
    }
    restart();

    // 2. Restart: both recoveries run. The request stays charged once at its reservation; nothing is re-sent.
    {
        WorkspaceStore& store = open();
        ProviderBudgetLedger ledger(store);
        RequestJournal journal(store);
        auto recoveredLedger = ledger.recoverInterrupted();
        auto recoveredJournal = journal.recover();
        BL_CHECK(recoveredLedger.ok() && recoveredLedger.value() == 1);
        BL_CHECK(recoveredJournal.ok() && recoveredJournal->markedUncertain.size() == 1 && recoveredJournal->markedUncertain[0] == firstAttempt);
        BL_CHECK(ledger.recoverInterrupted().ok() && journal.recover().ok());  // idempotent
        auto pa = std::move(store.read()).take()->providerAttempt(first).value();
        BL_CHECK(pa && pa->state == AttemptState::Uncertain);
        auto j = journal.budgetUsage(ids.session);
        auto l = ledger.usage(kLabel);
        auto total = journal.accountedMicros(ids.session, kLabel);
        BL_CHECK(j.ok() && l.ok() && total.ok());
        BL_CHECK(j->countedMicros == 5000 && j->attempts == 1 && l->knownCostMicros == 5000 && l->requests == 1);
        BL_CHECK(total.value() == 5000);  // once, not 10000

        // 3. A second linked request settles normally at its reported cost; an unlinked journal-only request (no
        //    ledger row) keeps its own reservation. Each is counted once in the single total.
        auto pa2 = ledger.reserve(reservation(2000));
        BL_CHECK(pa2.ok());
        IntentInput in;
        in.task = ids.task;
        in.requestDigest = std::string(64, 'd');
        in.providerAttempt = pa2->id;
        auto intent2 = journal.recordIntent(in);
        BL_CHECK(intent2.ok() && intent2->sessionCountedMicros == 7000);
        BL_CHECK(journal.dispatch(intent2->attempt, [&](DispatchPermit p) -> mg::Status {
            if (auto c = p.consume(); !c.ok()) return c;
            if (auto m = ledger.markDispatched(pa2->id); !m.ok()) return m.error();
            Settlement s;
            s.usageKnown = true;
            s.inputTokens = 900;
            s.outputTokens = 100;
            s.costMicros = 700;
            if (auto st = ledger.settle(pa2->id, s); !st.ok()) return st.error();
            return mg::okStatus();
        }).ok());
        IntentInput local;
        local.task = ids.task;
        local.requestDigest = std::string(64, 'e');
        local.reserveMicros = 300;
        BL_CHECK(journal.recordIntent(local).ok());
        j = journal.budgetUsage(ids.session);
        l = ledger.usage(kLabel);
        total = journal.accountedMicros(ids.session, kLabel);
        BL_CHECK(j.ok() && l.ok() && total.ok());
        BL_CHECK(l->knownCostMicros == 5700 && l->requests == 2);
        BL_CHECK(j->countedMicros == 6000 && j->attempts == 3);
        BL_CHECK(total.value() == 6000);
    }
    restart();
    {
        WorkspaceStore& store = open();
        RequestJournal journal(store);
        auto total = journal.accountedMicros(ids.session, kLabel);
        BL_CHECK(total.ok() && total.value() == 6000);  // durable link: same single total after another restart
        BL_CHECK(!journal.accountedMicros(ids.session, "no-such-budget").ok());
    }
    return {};
}

#undef BL_CHECK

}  // namespace budget_link
