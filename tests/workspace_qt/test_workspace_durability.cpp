// MG-337: durability policy of the SQLite workspace store on real files: effective modes recorded as a
// durability.verified event (equal to the read-back report; appended when the modes differ from the latest record), read-only opens write nothing, the
// in-memory target (no write-ahead logging) is refused, a simulated WAL refusal is refused by default and opened as an
// explicit, recorded rollback-journal fallback when chosen, refusal messages carry no path, the save tracker is still
// "saving" when the final COMMIT statement is reached (a second connection cannot see the change yet), and a fault
// injected at COMMIT leaves the tracker failed (sticky) and the previous head intact.
// Process-level evidence only: no power-cut or hardware durability is claimed.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/durability.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {

mg::Composition scoreWith(int offset) {
    mg::Composition c;
    c.title = "Durability";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 3; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i + offset;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

ChangeRequest change(const Snapshot& base, mg::Composition score) {
    ChangeRequest r;
    r.branch = base.branch.name;
    r.baseToken = base.token.str();
    r.proposed = envelopeFromScore(std::move(score)).value();
    r.reason = "edit";
    return r;
}

QByteArray fileHash(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256);
}

std::vector<EventRecord> durabilityEvents(WorkspaceStore& store) {
    std::vector<EventRecord> out;
    auto rd = store.read();
    if (!rd.ok()) return out;
    auto ev = rd.value()->events(1000);
    if (!ev.ok()) return out;
    for (const auto& e : ev.value())
        if (e.kind == kDurabilityEventKind) out.push_back(e);
    return out;  // newest first
}

std::uint64_t maxSeq(WorkspaceStore& store) {
    auto rd = store.read();
    if (!rd.ok()) return 0;
    auto m = rd.value()->maxSequence();
    return m.ok() ? m.value() : 0;
}

}  // namespace

class TestWorkspaceDurability : public QObject {
    Q_OBJECT

    QString dbPath(const QTemporaryDir& d, const char* name = "workspace.sqlite") const { return d.filePath(QString::fromLatin1(name)); }
    std::string utf8(const QString& s) const { return s.toUtf8().toStdString(); }

private slots:
    void recordsEffectiveModes() {
        QTemporaryDir dir;
        {
            auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
            QVERIFY2(store.ok(), store.ok() ? "" : store.error().message.c_str());
            const DurabilityReport& rep = store.value()->durability();
            QCOMPARE(rep.cls, DurabilityClass::Durable);
            QCOMPARE(rep.modes.journalMode, std::string("wal"));
            QCOMPARE(rep.modes.synchronous, 2);
            QVERIFY(rep.modes.foreignKeys);
            QVERIFY(!rep.modes.readOnly);
            QVERIFY(rep.warnings.empty());
            auto diag = store.value()->diagnostics();
            QVERIFY(diag.ok());
            QCOMPARE(rep.modes.sqliteVersion, diag->sqliteVersion);
            QCOMPARE(rep.modes.journalMode, diag->journalMode);
            QCOMPARE(rep.modes.synchronous, diag->synchronous);
            QVERIFY(WorkspaceService::create(*store.value(), "durability").ok());
            auto ev = durabilityEvents(*store.value());
            QCOMPARE(ev.size(), std::size_t(1));
            QCOMPARE(ev[0].payload, durabilityEventPayload(rep));
            QVERIFY(!ev[0].subject);
            auto j = mg::Json::parse(ev[0].payload);
            QVERIFY(j.ok());
            QCOMPARE(j.value()["class"].asString(), std::string("durable"));
            QCOMPARE(j.value()["engine"].asString(), diag->sqliteVersion);
            QVERIFY(ev[0].payload.find(utf8(dir.path())) == std::string::npos);
        }
        {
            auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
            QVERIFY(store.ok());
            // Identical effective modes: the latest record already describes this open; no write lock taken.
            QCOMPARE(durabilityEvents(*store.value()).size(), std::size_t(1));
        }
        const QByteArray before = fileHash(dbPath(dir));
        {
            SqliteOptions o;
            o.readOnly = true;
            auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)), o);
            QVERIFY(store.ok());
            QCOMPARE(store.value()->durability().cls, DurabilityClass::ReadOnly);
            QCOMPARE(store.value()->durability().modes.journalMode, std::string("wal"));
            QVERIFY(store.value()->durability().modes.readOnly);
            QCOMPARE(durabilityEvents(*store.value()).size(), std::size_t(1));
        }
        QCOMPARE(fileHash(dbPath(dir)), before);
    }

    void memoryTargetRefused() {
        for (bool fallback : {false, true}) {
            SqliteOptions o;
            o.allowRollbackFallback = fallback;
            auto store = SqliteWorkspaceStore::open(":memory:", o);
            QVERIFY(!store.ok());
            QCOMPARE(store.error().code, std::string("ws.store.durability"));
            QVERIFY(store.error().message.find("journal_mode=memory") != std::string::npos);
        }
    }

    void simulatedWalRefusal() {
        QTemporaryDir dir;
        SqliteOptions o;
        o.simulateWalUnavailableForTest = true;
        auto refused = SqliteWorkspaceStore::open(utf8(dbPath(dir)), o);
        QVERIFY(!refused.ok());
        QCOMPARE(refused.error().code, std::string("ws.store.durability"));
        QVERIFY(refused.error().message.find("journal_mode=delete") != std::string::npos);
        QVERIFY(refused.error().message.find(utf8(dir.path())) == std::string::npos);  // FR-012: no path
        QVERIFY(refused.error().message.find("workspace.sqlite") == std::string::npos);
        o.allowRollbackFallback = true;
        auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)), o);
        QVERIFY2(store.ok(), store.ok() ? "" : store.error().message.c_str());
        const DurabilityReport& rep = store.value()->durability();
        QCOMPARE(rep.cls, DurabilityClass::Fallback);
        QCOMPARE(rep.modes.journalMode, std::string("delete"));
        QCOMPARE(rep.modes.synchronous, 2);
        QVERIFY(rep.modes.foreignKeys);
        auto svc = WorkspaceService::create(*store.value(), "fallback");
        QVERIFY(svc.ok());
        QVERIFY(svc->commit(change(svc->snapshot("main").value(), scoreWith(1)), Actor::user()).ok());
        auto ev = durabilityEvents(*store.value());
        QCOMPARE(ev.size(), std::size_t(1));
        QCOMPARE(mg::Json::parse(ev[0].payload).value()["class"].asString(), std::string("fallback"));
        QCOMPARE(mg::Json::parse(ev[0].payload).value()["journal_mode"].asString(), std::string("delete"));
        QVERIFY(!QFile::exists(dbPath(dir) + QStringLiteral("-wal")));
        store = mg::Result<std::unique_ptr<SqliteWorkspaceStore>>::fail("closed", "closed");
        // A later normal open switches to WAL: the modes changed, so a new record is appended (newest first).
        auto normal = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
        QVERIFY(normal.ok());
        QCOMPARE(normal.value()->durability().cls, DurabilityClass::Durable);
        auto ev2 = durabilityEvents(*normal.value());
        QCOMPARE(ev2.size(), std::size_t(2));
        QCOMPARE(mg::Json::parse(ev2[0].payload).value()["class"].asString(), std::string("durable"));
        QCOMPARE(mg::Json::parse(ev2[1].payload).value()["class"].asString(), std::string("fallback"));
    }

    void networkPathsFlaggedByTextOnly() {
        QTemporaryDir dir;
        QVERIFY(!isNetworkPath(utf8(dbPath(dir))));
        QVERIFY(isNetworkPath("\\\\fileserver\\songs\\workspace.sqlite"));
    }

    void savedOnlyAfterCommit() {
        QTemporaryDir dir;
        auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
        QVERIFY(store.ok());
        auto svc = WorkspaceService::create(*store.value(), "saved");
        QVERIFY(svc.ok());
        SqliteOptions ro;
        ro.readOnly = true;
        auto observer = SqliteWorkspaceStore::open(utf8(dbPath(dir)), ro);
        QVERIFY(observer.ok());
        const std::uint64_t seqBefore = maxSeq(*observer.value());
        SaveTracker tracker;
        int commitIndex = 0, lastIndex = 0, statements = 0;
        std::optional<SaveView> atCommit;
        std::uint64_t observedAtCommit = 0;
        store.value()->setStatementHookForTest([&](const StatementInfo& s) -> std::optional<mg::Error> {
            if (s.phase != StatementPhase::Before) return std::nullopt;  // MG-338 adds an after-execution call
            ++statements;
            if (s.index != lastIndex + 1) qWarning() << "non-consecutive statement index" << s.index;
            lastIndex = s.index;
            if (s.sql == "COMMIT") {
                commitIndex = s.index;
                atCommit = tracker.view();
                observedAtCommit = maxSeq(*observer.value());
            }
            return std::nullopt;
        });
        tracker.markPending();
        tracker.beginSave();
        auto res = svc->commit(change(svc->snapshot("main").value(), scoreWith(2)), Actor::user());
        tracker.finish(res);
        QVERIFY(res.ok());
        QVERIFY(atCommit.has_value());
        QCOMPARE(atCommit->state, SaveState::Saving);  // never "saved" before the commit statement ran
        QCOMPARE(observedAtCommit, seqBefore);         // nothing visible to another connection before COMMIT
        QVERIFY(commitIndex > 1 && commitIndex == lastIndex && statements == lastIndex);
        QCOMPARE(tracker.view().state, SaveState::Saved);
        QCOMPARE(tracker.view().token->str(), res->token.str());
        QCOMPARE(maxSeq(*observer.value()), seqBefore + 1);
        store.value()->setStatementHookForTest({});
    }

    void faultAtCommitIsSticky() {
        QTemporaryDir dir;
        std::string headBefore;
        {
            auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
            QVERIFY(store.ok());
            auto svc = WorkspaceService::create(*store.value(), "fault");
            QVERIFY(svc.ok());
            SqliteOptions ro;
            ro.readOnly = true;
            auto observer = SqliteWorkspaceStore::open(utf8(dbPath(dir)), ro);
            QVERIFY(observer.ok());
            headBefore = svc->snapshot("main").value().token.str();
            SaveTracker tracker;
            store.value()->setStatementHookForTest([](const StatementInfo& s) -> std::optional<mg::Error> {
                if (s.sql == "COMMIT" && s.phase == StatementPhase::Before)
                    return mg::Error{"ws.store.io", "simulated I/O fault at COMMIT (test hook)"};
                return std::nullopt;
            });
            tracker.beginSave();
            auto res = svc->commit(change(svc->snapshot("main").value(), scoreWith(3)), Actor::user());
            tracker.finish(res);
            QVERIFY(!res.ok());
            QCOMPARE(res.error().code, std::string("ws.store.io"));
            QCOMPARE(tracker.view().state, SaveState::Failed);
            QVERIFY(!tracker.criticalPersistenceAvailable());
            QCOMPARE(svc->snapshot("main").value().token.str(), headBefore);
            QCOMPARE(maxSeq(*observer.value()), std::uint64_t(1));
            // Sticky until a real commit succeeds.
            tracker.markPending();
            QCOMPARE(tracker.view().state, SaveState::Failed);
            store.value()->setStatementHookForTest({});
            tracker.beginSave();
            auto ok = svc->commit(change(svc->snapshot("main").value(), scoreWith(4)), Actor::user());
            tracker.finish(ok);
            QVERIFY(ok.ok());
            QCOMPARE(tracker.view().state, SaveState::Saved);
            QCOMPARE(ok->sequence, std::uint64_t(2));
        }
        auto reopened = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
        QVERIFY(reopened.ok());
        auto svc = WorkspaceService::open(*reopened.value());
        QVERIFY(svc.ok());
        QCOMPARE(svc->history("main", 10).value().size(), std::size_t(2));  // initial + the successful commit only
        auto problems = reopened.value()->integrityProblems();
        QVERIFY(problems.ok() && problems->empty());
    }
};

MG_QTEST_GUILESS_MAIN(test_workspace_durability, TestWorkspaceDurability)
#include "test_workspace_durability.moc"
