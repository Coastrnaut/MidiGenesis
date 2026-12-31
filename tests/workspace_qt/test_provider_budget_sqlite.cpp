// MG-485: provider budget ledger on real SQLite workspace files (mg_workspace_qt). Restart retains budgets, attempts,
// states and totals; interrupted attempts recover as uncertain and stay charged; two store handles on two threads (each
// its own connection, exclusive write transactions) cannot together overspend; a version-1 workspace upgrades to the
// current schema in place.
#include "mg_test_main.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <atomic>
#include <thread>
#include <vector>

#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/provider_pause.h"
#include "midigenesis/workspace/schema.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/writer_queue.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {
BudgetLimitValues requestsOnly(std::int64_t n) {
    BudgetLimitValues l;
    l.maxRequests = n;
    return l;
}
ReservationRequest req(const std::string& label, const std::string& role, std::int64_t in = 100) {
    ReservationRequest r;
    r.sessionLabel = label;
    r.role = role;
    r.providerProfile = "prof_local_qwen";
    r.model = "local-model";
    r.inputTokens = in;
    r.outputTokens = 32;
    r.costMicros = 0;
    return r;
}
std::string newWorkspace(const QTemporaryDir& dir, const char* name = "workspace.sqlite") {
    const std::string path = dir.filePath(QString::fromUtf8(name)).toUtf8().toStdString();
    auto store = SqliteWorkspaceStore::open(path);
    if (!store.ok() || !WorkspaceService::create(*store.value(), "budget").ok()) return {};
    return path;
}
}  // namespace

class TestProviderBudgetSqlite : public QObject {
    Q_OBJECT
private slots:
    void restartRetainsUsageAndStates() {
        QTemporaryDir dir;
        const std::string path = newWorkspace(dir);
        QVERIFY(!path.empty());
        BudgetUsage before;
        std::vector<ProviderAttemptRecord> attemptsBefore;
        {
            auto store = SqliteWorkspaceStore::open(path);
            QVERIFY(store.ok());
            ProviderBudgetLedger l(*store.value());
            QVERIFY(l.openSession("song-1", requestsOnly(10)).ok());
            QVERIFY(l.setRoleBudget("song-1", "arranger", requestsOnly(3)).ok());
            auto a = l.reserve(req("song-1", "arranger"));
            QVERIFY(a.ok());
            QVERIFY(l.markDispatched(a->id).ok());
            QVERIFY(l.settle(a->id, Settlement{SettleOutcome::Completed, true, 40, 20, 7, ""}).ok());
            auto b = l.reserve(req("song-1", "melody"));
            QVERIFY(b.ok());
            QVERIFY(l.settle(b->id, Settlement{SettleOutcome::FailedUnsent, false, 0, 0, std::nullopt, "consent.denied"}).ok());
            auto c = l.reserve(req("song-1", "melody", 300));
            QVERIFY(c.ok());
            QVERIFY(l.markDispatched(c->id).ok());
            QVERIFY(l.settle(c->id, Settlement{SettleOutcome::FailedSent, false, 0, 0, std::nullopt, "http.529"}).ok());
            auto refused = l.reserve(req("song-1", "melody", 0));
            QVERIFY(refused.ok());  // 3rd request of 10
            QVERIFY(l.settle(refused->id, Settlement{SettleOutcome::Completed, false, 0, 0, std::nullopt, ""}).ok());
            before = l.usage("song-1").value();
            attemptsBefore = l.attempts("song-1").value();
        }
        auto store = SqliteWorkspaceStore::open(path);
        QVERIFY(store.ok());
        ProviderBudgetLedger l(*store.value());
        const auto after = l.usage("song-1").value();
        QCOMPARE(after.requests, before.requests);
        QCOMPARE(after.requests, std::int64_t{3});
        QCOMPARE(after.inputTokens, before.inputTokens);
        QCOMPARE(after.inputTokens, std::int64_t{40 + 300 + 0});
        QCOMPARE(after.knownCostMicros, before.knownCostMicros);
        QCOMPARE(after.attempts, 4);
        const auto attemptsAfter = l.attempts("song-1").value();
        QCOMPARE(attemptsAfter.size(), attemptsBefore.size());
        for (std::size_t i = 0; i < attemptsAfter.size(); ++i) {
            QVERIFY(attemptsAfter[i].id == attemptsBefore[i].id);
            QVERIFY(attemptsAfter[i].state == attemptsBefore[i].state);
            QCOMPARE(attemptsAfter[i].failureCode, attemptsBefore[i].failureCode);
            QVERIFY(attemptsAfter[i].inputTokens == attemptsBefore[i].inputTokens);
            QVERIFY(attemptsAfter[i].reservedCostMicros == attemptsBefore[i].reservedCostMicros);
        }
        QCOMPARE(l.usage("song-1", "arranger").value().requests, std::int64_t{1});
        QCOMPARE(l.roleBudgets("song-1").value().size(), std::size_t{1});
        auto problems = store.value()->integrityProblems();
        QVERIFY(problems.ok() && problems.value().empty());
    }

    void interruptedAttemptsRecoverAsUncertain() {
        QTemporaryDir dir;
        const std::string path = newWorkspace(dir);
        QVERIFY(!path.empty());
        {
            auto store = SqliteWorkspaceStore::open(path);
            ProviderBudgetLedger l(*store.value());
            QVERIFY(l.openSession("s", requestsOnly(2)).ok());
            auto a = l.reserve(req("s", "r"));
            QVERIFY(a.ok() && l.markDispatched(a->id).ok());
            QVERIFY(l.reserve(req("s", "r")).ok());
            // The process "stops" here: both attempts are open when the store closes.
        }
        auto store = SqliteWorkspaceStore::open(path);
        ProviderBudgetLedger l(*store.value());
        auto recovered = l.recoverInterrupted();
        QVERIFY(recovered.ok());
        QCOMPARE(recovered.value(), 2);
        const auto u = l.usage("s").value();
        QCOMPARE(u.uncertainAttempts, 2);
        QCOMPARE(u.requests, std::int64_t{2});
        auto more = l.reserve(req("s", "r"));
        QVERIFY(!more.ok());
        QCOMPARE(QString::fromStdString(more.error().code), QStringLiteral("ws.budget.exceeded"));
    }

    void twoHandlesCannotOverspend() {
        QTemporaryDir dir;
        const std::string path = newWorkspace(dir);
        QVERIFY(!path.empty());
        constexpr int kLimit = 12, kThreads = 4, kPerThread = 10;
        {
            auto store = SqliteWorkspaceStore::open(path);
            QVERIFY(ProviderBudgetLedger(*store.value()).openSession("race", requestsOnly(kLimit)).ok());
        }
        std::atomic<int> admitted{0}, exceeded{0}, other{0};
        std::vector<std::thread> threads;
        for (int t = 0; t < kThreads; ++t)
            threads.emplace_back([&] {
                auto store = SqliteWorkspaceStore::open(path);  // own connection on this thread
                if (!store.ok()) { ++other; return; }
                ProviderBudgetLedger l(*store.value());
                for (int i = 0; i < kPerThread; ++i) {
                    auto r = l.reserve(req("race", "r"));
                    if (r.ok()) ++admitted;
                    else if (r.error().code == "ws.budget.exceeded") ++exceeded;
                    else ++other;
                }
            });
        for (auto& th : threads) th.join();
        QCOMPARE(other.load(), 0);
        QCOMPARE(admitted.load(), kLimit);
        QCOMPARE(exceeded.load(), kThreads * kPerThread - kLimit);
        auto store = SqliteWorkspaceStore::open(path);
        QCOMPARE(ProviderBudgetLedger(*store.value()).usage("race").value().requests, std::int64_t{kLimit});
    }

    void writerQueuePortOnSqlite() {
        QTemporaryDir dir;
        const std::string path = newWorkspace(dir);
        QVERIFY(!path.empty());
        {
            auto store = SqliteWorkspaceStore::open(path);
            QVERIFY(ProviderBudgetLedger(*store.value()).openSession("q", requestsOnly(5)).ok());
        }
        auto q = WriterQueue::start([path]() -> mg::Result<std::shared_ptr<WorkspaceStore>> {
            auto s = SqliteWorkspaceStore::open(path);
            if (!s.ok()) return s.error();
            return std::shared_ptr<WorkspaceStore>(std::move(s).take());
        });
        QVERIFY(q.ok());
        QueuedBudgetPort port(*q.value());
        std::atomic<int> admitted{0};
        std::vector<std::thread> threads;
        for (int t = 0; t < 4; ++t)
            threads.emplace_back([&] {
                for (int i = 0; i < 4; ++i)
                    if (port.reserve(req("q", "r")).ok()) ++admitted;
            });
        for (auto& th : threads) th.join();
        q.value()->stop();
        QCOMPARE(admitted.load(), 5);
    }

    // MG-493: a pending pause survives reopen and is not resolved automatically.
    void pendingPauseSurvivesRestart() {
        QTemporaryDir dir;
        const std::string path = newWorkspace(dir);
        QVERIFY(!path.empty());
        ProviderAttemptId attempt;
        {
            auto store = SqliteWorkspaceStore::open(path);
            ProviderBudgetLedger l(*store.value());
            QVERIFY(l.openSession("p", requestsOnly(5)).ok());
            auto a = l.reserve(req("p", "r"));
            QVERIFY(a.ok() && l.markDispatched(a->id).ok());
            QVERIFY(l.settle(a->id, Settlement{SettleOutcome::FailedSent, false, 0, 0, std::nullopt, "http.429"}).ok());
            attempt = a->id;
            const auto f = mg::ai::makeFailure(mg::ai::FailureKind::RateLimited, "http.429", "limited", 429, 3000);
            QVERIFY(ProviderPauseLog(*store.value()).record(attempt, mg::ai::decideFailover(f, false), f).ok());
        }
        auto store = SqliteWorkspaceStore::open(path);
        ProviderPauseLog log(*store.value());
        auto pending = log.pending();
        QVERIFY(pending.ok());
        QCOMPARE(pending.value().size(), std::size_t(1));
        QVERIFY(pending.value().front().attempt == attempt);
        QCOMPARE(pending.value().front().retryAfterMs, 3000);
        PauseResolution again{mg::ai::PauseChoice::WaitAndRetry, "", false, {}};  // MG-5239: with the price of today, here nothing
        mg::ai::ModelPrice free;
        free.model = "local-model";
        free.inputPerMTok = free.outputPerMTok = 0;
        QVERIFY(again.prices.set(free).ok());
        auto retry = log.resolve(attempt, again, Actor::user());
        QVERIFY(retry.ok() && retry.value().newAttempt);
        QCOMPARE(ProviderBudgetLedger(*store.value()).usage("p").value().requests, std::int64_t{2});
        QVERIFY(log.pending().value().empty());
    }

    void versionOneWorkspaceUpgrades() {
        QTemporaryDir dir;
        const QString file = dir.filePath(QStringLiteral("v1.sqlite"));
        {
            QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("v1_builder"));
            db.setDatabaseName(file);
            QVERIFY(db.open());
            QSqlQuery q(db);
            QVERIFY(q.exec(QStringLiteral("PRAGMA journal_mode = WAL")));
            QVERIFY(q.exec(QStringLiteral("BEGIN")));
            const auto& v1 = migrations().front();
            for (const auto& stmt : splitSqlStatements(std::string(v1.sql))) QVERIFY2(q.exec(QString::fromStdString(stmt)), stmt.c_str());
            QVERIFY(q.prepare(QStringLiteral("INSERT INTO schema_migrations (version, name, sha256, applied_at) VALUES (1, ?, ?, ?)")));
            q.addBindValue(QString::fromUtf8(v1.name.data(), static_cast<qsizetype>(v1.name.size())));
            q.addBindValue(QString::fromUtf8(v1.sha256.data(), static_cast<qsizetype>(v1.sha256.size())));
            q.addBindValue(QStringLiteral("2026-11-30T00:00:00.000Z"));
            QVERIFY(q.exec());
            QVERIFY(q.exec(QStringLiteral("COMMIT")));
            q = QSqlQuery();
            db.close();
        }
        QSqlDatabase::removeDatabase(QStringLiteral("v1_builder"));
        auto store = SqliteWorkspaceStore::open(file.toUtf8().toStdString());
        QVERIFY2(store.ok(), store.ok() ? "" : store.error().message.c_str());
        auto d = store.value()->diagnostics();
        QVERIFY(d.ok());
        QCOMPARE(d->userVersion, kSchemaVersion);
        QVERIFY(WorkspaceService::create(*store.value(), "upgraded").ok());
        ProviderBudgetLedger l(*store.value());
        QVERIFY(l.openSession("after-upgrade", requestsOnly(1)).ok());
        QVERIFY(l.reserve(req("after-upgrade", "r")).ok());
    }
};

MG_QTEST_GUILESS_MAIN(test_provider_budget_sqlite, TestProviderBudgetSqlite)
#include "test_provider_budget_sqlite.moc"
