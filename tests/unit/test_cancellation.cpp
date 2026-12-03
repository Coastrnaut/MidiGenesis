// MG-371 cancellation on the in-memory reference store: cancelling reaches providers (cancel called once) and workers
// (a stream consumer stops at the next event; a 10 s wait ends at once); a cancelled stream is never a result and its
// request becomes an MG-341 response-incomplete decision; completed work is kept; requests in flight are recorded and
// stay pending decisions; nothing is admitted or retried afterwards. Scripted providers and chunks only.
#include "mg_test_main.h"
#include <QtTest>

#include <atomic>
#include <chrono>
#include <optional>
#include <thread>

#include "../core_standalone/session_mode_fixture.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/orchestration/cancellation.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
using namespace mg::orch;

namespace {
std::string digest(int n) {
    std::string s(64, 'b');
    s[63] = static_cast<char>('0' + (n % 10));
    return s;
}

// A provider that only counts cancel() calls.
class CountingProvider : public ai::ModelProvider {
public:
    std::string name() const override { return "counting-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::offlineCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest&) override { return {}; }
    void cancel() override { ++cancels; }
    std::atomic<int> cancels{0};
};

std::vector<std::string> sseChunks() {
    return {
        "event: message_start\ndata: {\"type\":\"message_start\",\"message\":{\"id\":\"msg_fake\",\"model\":\"mock\",\"usage\":{\"input_tokens\":1}}}\n\n",
        "event: content_block_start\ndata: {\"type\":\"content_block_start\",\"index\":0,\"content_block\":{\"type\":\"text\",\"text\":\"\"}}\n\n",
        "event: content_block_delta\ndata: {\"type\":\"content_block_delta\",\"index\":0,\"delta\":{\"type\":\"text_delta\",\"text\":\"Hel\"}}\n\n",
        "event: content_block_delta\ndata: {\"type\":\"content_block_delta\",\"index\":0,\"delta\":{\"type\":\"text_delta\",\"text\":\"lo\"}}\n\n",
        "event: content_block_delta\ndata: {\"type\":\"content_block_delta\",\"index\":0,\"delta\":{\"type\":\"text_delta\",\"text\":\" there\"}}\n\n",
        "event: content_block_stop\ndata: {\"type\":\"content_block_stop\",\"index\":0}\n\n",
        "event: message_delta\ndata: {\"type\":\"message_delta\",\"delta\":{\"stop_reason\":\"end_turn\"},\"usage\":{\"output_tokens\":3}}\n\n",
        "event: message_stop\ndata: {\"type\":\"message_stop\"}\n\n",
    };
}

struct Rig {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    std::optional<ws::WorkspaceService> song;
    std::optional<SessionService> sessions;
    std::optional<ws::RequestJournal> journal;
    std::optional<SessionCanceller> canceller;
    ws::SessionId sid;
    Rig() {
        song.emplace(ws::WorkspaceService::create(store, "cancel", ids).take());
        auto person = ws::DocumentBridge::attach(*song).take();
        if (!person.edit(mgtest::modeSong(), "seed").ok()) qFatal("seed failed");
        if (!song->createBranch("draft-1", ws::BranchKind::Draft, "main", ws::Actor::user()).ok()) qFatal("branch failed");
        sessions.emplace(store, ids, mgtest::StepClock{});
        journal.emplace(store, ids, mgtest::StepClock{});
        canceller.emplace(*song, *sessions, *journal, ids, mgtest::StepClock{});
        sid = mgtest::createModeSession(*sessions, ws::SessionMode::Collaborative, "draft-1").take();
    }
    Status move(const std::string& key, TaskState to, const TaskActor& a = TaskActor::systemActor()) {
        return mgtest::moveTask(*sessions, sid, key, to, a);
    }
    ws::TaskId id(const std::string& key) { return mgtest::taskId(*sessions, sid, key); }
    ws::AttemptId intent(const std::string& key, int n) {
        return journal->recordIntent(ws::IntentInput{id(key), 100, true, digest(n), std::nullopt, std::nullopt, std::nullopt}).take().attempt;
    }
    std::size_t attempts() { return store.read().take()->attemptsForSession(sid).take().size(); }
};
}  // namespace

class TestCancellation : public QObject {
    Q_OBJECT
private slots:
    void signalReachesEveryProviderOnce() {
        CancellationSignal signal;
        CountingProvider a, b, late;
        auto ba = signal.bindProvider(a);
        auto bb = signal.bindProvider(b);
        QVERIFY(!signal.cancelled());
        QVERIFY(signal.cancel());
        QVERIFY(!signal.cancel());  // only the first call requests the stop
        QCOMPARE(a.cancels.load(), 1);
        QCOMPARE(b.cancels.load(), 1);
        auto bl = signal.bindProvider(late);  // bound after the cancel: called at once
        QCOMPARE(late.cancels.load(), 1);
        QVERIFY(signal.cancelled());
    }

    void cancelMidStream() {
        Rig r;
        QVERIFY(r.move("form@song", TaskState::Ready).ok());
        QVERIFY(r.move("form@song", TaskState::Running).ok());
        const auto attempt = r.intent("form@song", 1);
        QVERIFY(r.journal->beginDispatch(attempt).ok());
        CancellationSignal signal;
        CountingProvider provider;
        auto binding = signal.bindProvider(provider);
        const auto chunks = sseChunks();
        std::size_t next = 0;
        ai::MessageStreamAccumulator acc;
        // The person cancels while the fourth chunk (second text delta) is being delivered.
        auto source = [&]() -> std::optional<std::string> {
            if (next == 4) signal.cancel();
            if (next >= chunks.size()) return std::nullopt;
            return chunks[next++];
        };
        const auto run = consumeStream(signal.token(), source, acc);
        QCOMPARE(run.outcome, StreamOutcome::Cancelled);
        QCOMPARE(run.events, std::size_t{4});  // nothing consumed after the cancel
        QCOMPARE(next, std::size_t{5});          // the source was not read again
        QCOMPARE(provider.cancels.load(), 1);
        QVERIFY(!acc.complete());
        QVERIFY(!acc.result().ok);  // partial text is never a result
        QVERIFY(recordCancelledStream(*r.journal, attempt, ws::Usage{}).ok());
        auto decisions = r.journal->pendingDecisions(10).take();
        QCOMPARE(decisions.size(), std::size_t{1});
        QCOMPARE(decisions.front().outcome, ws::Outcome::ResponseIncomplete);
        QCOMPARE(decisions.front().choices, (std::vector<ws::Resolution>{ws::Resolution::Retry, ws::Resolution::Abandon}));
        // The uncancelled stream completes (control).
        CancellationSignal other;
        std::size_t i = 0;
        ai::MessageStreamAccumulator full;
        auto all = consumeStream(other.token(), [&]() -> std::optional<std::string> {
            if (i >= chunks.size()) return std::nullopt;
            return chunks[i++];
        }, full);
        QCOMPARE(all.outcome, StreamOutcome::Complete);
    }

    void cancelDuringWait() {
        CancellationSignal signal;
        std::atomic<bool> result{false};
        std::atomic<long long> waitedMs{0};
        std::thread worker([&] {
            const auto t0 = std::chrono::steady_clock::now();
            result = waitCancellable(signal.token(), std::chrono::milliseconds(10000));
            waitedMs = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
        });
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        signal.cancel();
        worker.join();
        QVERIFY(result.load());
        QVERIFY2(waitedMs.load() < 1000, std::to_string(waitedMs.load()).c_str());
        CancellationSignal idle;
        QVERIFY(!waitCancellable(idle.token(), std::chrono::milliseconds(20)));
    }

    void completedWorkKeptInFlightFlaggedNoRetries() {
        Rig r;
        // form succeeded with a stored candidate; harmony waiting approval; rhythm@s01 running with a dispatched
        // request; rhythm@s02 running with a never-sent intent; the rest queued.
        QVERIFY(r.move("form@song", TaskState::Ready).ok());
        QVERIFY(r.move("form@song", TaskState::Running).ok());
        auto cand = mgtest::produceCandidate(*r.song, *r.sessions, r.sid, "form@song", "draft-1").take();
        QVERIFY(r.move("form@song", TaskState::WaitingApproval).ok());
        QVERIFY(r.move("form@song", TaskState::Succeeded, TaskActor::user()).ok());
        QVERIFY(r.move("harmony@song", TaskState::Ready).ok());
        QVERIFY(r.move("harmony@song", TaskState::Running).ok());
        QVERIFY(r.move("harmony@song", TaskState::WaitingApproval).ok());
        QVERIFY(r.move("rhythm@s01", TaskState::Ready).ok());
        QVERIFY(r.move("rhythm@s01", TaskState::Running).ok());
        const auto inFlight = r.intent("rhythm@s01", 1);
        QVERIFY(r.journal->beginDispatch(inFlight).ok());
        QVERIFY(r.move("rhythm@s02", TaskState::Ready).ok());
        QVERIFY(r.move("rhythm@s02", TaskState::Running).ok());
        const auto neverSent = r.intent("rhythm@s02", 2);
        const auto formHistory = r.sessions->load(r.sid).value().task("form@song")->history;
        const auto draft = r.song->snapshot("draft-1").take().token.str();

        CancellationSignal signal;
        CountingProvider provider;
        auto binding = signal.bindProvider(provider);
        QCOMPARE(r.canceller->cancel(r.sid, signal, TaskActor::agent("lead_composer"), "").error().code, std::string("orch.cancel.actor"));
        auto rec = r.canceller->cancel(r.sid, signal, TaskActor::user(), "not this one");
        QVERIFY2(rec.ok(), rec.ok() ? "" : rec.error().message.c_str());
        QCOMPARE(provider.cancels.load(), 1);
        QCOMPARE(rec.value().kept, std::size_t{1});
        QCOMPARE(rec.value().inFlight, std::vector<ws::AttemptId>{inFlight});
        QCOMPARE(rec.value().abandoned, std::vector<ws::AttemptId>{neverSent});
        QVERIFY(rec.value().pendingNeverSent.empty());
        QCOMPARE(rec.value().cancelled.size(), r.sessions->load(r.sid).value().tasks.size() - 1);
        // Completed work unchanged.
        const auto v = r.sessions->load(r.sid).take();
        QCOMPARE(v.record.status, ws::SessionStatus::Cancelled);
        QCOMPARE(v.task("form@song")->state, TaskState::Succeeded);
        QVERIFY(v.task("form@song")->history == formHistory);
        QCOMPARE(listCandidates(*r.song, cand.record.task).take().size(), std::size_t{1});
        QCOMPARE(r.song->snapshot("draft-1").take().token.str(), draft);
        // The in-flight request stays unresolved: never resolved or retried by the cancel.
        auto att = r.store.read().take()->attempt(inFlight).take();
        QCOMPARE(att->state, ws::DispatchState::Dispatched);
        QVERIFY(r.journal->recover().ok());
        bool pending = false;
        const auto decisions = r.journal->pendingDecisions(10).take();
        for (const auto& d : decisions)
            if (d.attempt.id == inFlight) pending = d.outcome == ws::Outcome::Unknown;
        QVERIFY(pending);
        // No request is admitted after the cancel; the attempt count does not grow.
        const auto before = r.attempts();
        QCOMPARE(r.canceller->admit(r.sid).error().code, std::string("orch.cancel.cancelled"));
        QCOMPARE(r.attempts(), before);
        // A second cancel returns the stored record.
        auto again = r.canceller->cancel(r.sid, signal, TaskActor::user(), "again");
        QVERIFY(again.ok());
        QVERIFY(again.value() == rec.value());
    }

    void lateResultKeptButNotApplied() {
        Rig r;
        QVERIFY(r.move("bass@s01", TaskState::Ready).ok());
        QVERIFY(r.move("bass@s01", TaskState::Running).ok());
        const auto draft = r.song->snapshot("draft-1").take().token.str();
        CancellationSignal signal;
        QVERIFY(r.canceller->cancel(r.sid, signal, TaskActor::user(), "stop").ok());
        // A worker that was already past the provider stores its validated result afterwards: it is kept, not applied.
        auto late = mgtest::produceCandidate(*r.song, *r.sessions, r.sid, "bass@s01", "draft-1");
        QVERIFY(late.ok());
        QCOMPARE(listCandidates(*r.song, late.value().record.task).take().size(), std::size_t{1});
        QCOMPARE(r.sessions->load(r.sid).value().task("bass@s01")->state, TaskState::Cancelled);
        QCOMPARE(r.song->snapshot("draft-1").take().token.str(), draft);
        QCOMPARE(r.canceller->admit(r.sid).error().code, std::string("orch.cancel.cancelled"));
    }

    void pausedSessionCanBeCancelled() {
        Rig r;
        QVERIFY(r.sessions->pause(r.sid, TaskActor::user()).ok());
        CancellationSignal signal;
        auto rec = r.canceller->cancel(r.sid, signal, TaskActor::user(), "abandon the draft");
        QVERIFY2(rec.ok(), rec.ok() ? "" : rec.error().message.c_str());
        QCOMPARE(r.sessions->load(r.sid).value().record.status, ws::SessionStatus::Cancelled);
    }

    void systemCancelLeavesNeverSentRequestsToThePerson() {
        Rig r;
        QVERIFY(r.move("form@song", TaskState::Ready).ok());
        QVERIFY(r.move("form@song", TaskState::Running).ok());
        const auto neverSent = r.intent("form@song", 3);
        CancellationSignal signal;
        auto rec = r.canceller->cancel(r.sid, signal, TaskActor::systemActor(), "persistence failure");
        QVERIFY(rec.ok());
        QCOMPARE(rec.value().pendingNeverSent, std::vector<ws::AttemptId>{neverSent});
        QVERIFY(rec.value().abandoned.empty());
        QVERIFY(signal.cancelled());
        auto ds = r.journal->pendingDecisions(10).take();
        QCOMPARE(ds.size(), std::size_t{1});
        QCOMPARE(ds.front().outcome, ws::Outcome::NeverSent);
    }
};

MG_QTEST_GUILESS_MAIN(test_cancellation, TestCancellation)
#include "test_cancellation.moc"
