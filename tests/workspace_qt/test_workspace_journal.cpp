// MG-344: journal maintenance of the SQLite workspace store on real files. Many versions are written; a maintainer on
// its own thread and connection (busy timeout 50 ms) folds the write-ahead journal back (passive) and resets it
// (truncate) when no reader holds an old snapshot; with a reader holding one it reports "deferred", the reader keeps its
// snapshot, a writer commit during maintenance succeeds and the request returns at once; after the reader closes the next
// run completes. History is never deleted: the content hash of every version and the counts of branches and events are
// equal before and after, read through an independent read-only connection. journal_size_limit reads back 64 MiB;
// read-only opens report the journal as not maintainable. Process-level evidence only: no power-cut claim.
#include "mg_test_main.h"
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>

#include <chrono>
#include <string>
#include <vector>

#include "midigenesis/workspace/journal_maintenance.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {

mg::Composition scoreWith(int offset) {
    mg::Composition c;
    c.title = "Journal";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 16; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 240;
        n.duration = 240;
        n.pitch = 48 + (i + offset) % 36;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

bool commitVersions(WorkspaceService& svc, int count, int from) {
    for (int i = 0; i < count; ++i) {
        auto head = svc.snapshot("main");
        if (!head.ok()) return false;
        ChangeRequest r;
        r.branch = "main";
        r.baseToken = head->token.str();
        r.proposed = envelopeFromScore(scoreWith(from + i)).value();
        r.reason = "edit " + std::to_string(from + i);
        if (!svc.commit(r, Actor::user()).ok()) return false;
        if (i % 25 == 0 && !svc.checkpoint("main", CheckpointReason::Timer, std::string("draft ") + std::to_string(i), Actor::user()).ok())
            return false;
    }
    return true;
}

struct History {
    std::vector<std::string> versionHashes;
    std::size_t branches = 0, events = 0;
    bool operator==(const History&) const = default;
};

// Independent oracle: a fresh read-only connection; every version's content is read and verified.
History readHistory(const std::string& db) {
    History h;
    SqliteOptions o;
    o.readOnly = true;
    auto store = SqliteWorkspaceStore::open(db, o);
    if (!store.ok()) return h;
    auto svc = WorkspaceService::open(*store.value());
    if (!svc.ok()) return h;
    auto list = svc->history("main", kMaxHistoryLimit);
    if (!list.ok()) return h;
    for (const auto& v : list.value()) {
        auto snap = svc->snapshotAt(v.record.id.str());  // verified read of the stored content
        h.versionHashes.push_back(snap.ok() ? snap->revision.envelopeHash : std::string("unreadable"));
    }
    auto br = svc->branches();
    if (br.ok()) h.branches = br->size();
    auto reader = store.value()->read();
    if (reader.ok()) {
        auto ev = reader.value()->events(1000000);
        if (ev.ok()) h.events = ev->size();
    }
    return h;
}

StoreFactory maintenanceFactory(const std::string& db) {
    return [db]() -> mg::Result<std::shared_ptr<WorkspaceStore>> {
        SqliteOptions o;
        o.busyTimeoutMs = 50;  // a reset fold never holds the writer lock waiting for readers
        auto s = SqliteWorkspaceStore::open(db, o);
        if (!s.ok()) return s.error();
        return std::shared_ptr<WorkspaceStore>(std::move(s).take());
    };
}

std::int64_t walBytes(const std::string& db) {
    QFileInfo f(QString::fromStdString(db + "-wal"));
    return f.exists() ? f.size() : 0;
}

}  // namespace

class TestWorkspaceJournal : public QObject {
    Q_OBJECT
private slots:
    void foldAndResetKeepHistory();
    void readersDeferWithoutBlocking();
    void readOnlyAndPragma();
};

void TestWorkspaceJournal::foldAndResetKeepHistory() {
    QTemporaryDir dir;
    const std::string db = dir.filePath("workspace.sqlite").toStdString();
    auto store = SqliteWorkspaceStore::open(db);
    QVERIFY(store.ok());
    auto svc = WorkspaceService::create(*store.value(), "journal");
    QVERIFY(svc.ok());
    QVERIFY(commitVersions(svc.value(), 300, 0));
    const History before = readHistory(db);
    QCOMPARE(before.versionHashes.size(), std::size_t(301));
    QVERIFY(walBytes(db) > 0);

    auto m = JournalMaintainer::start(maintenanceFactory(db), JournalPolicy{1, 1LL << 40, 1LL << 41, 1000});
    QVERIFY(m.ok());
    auto passive = m.value()->run(0).get();
    QVERIFY2(passive.ok(), passive.ok() ? "" : passive.error().message.c_str());
    QCOMPARE(passive->action, MaintenanceAction::Passive);
    QVERIFY(passive->result && passive->result->supported);
    QVERIFY(!passive->deferred);
    QCOMPARE(passive->result->foldedFrames, passive->result->logFrames);  // every committed page copied back
    QCOMPARE(readHistory(db), before);                                    // nothing deleted
    m.value()->stop();

    QVERIFY(commitVersions(svc.value(), 50, 1000));
    const History before2 = readHistory(db);
    auto t = JournalMaintainer::start(maintenanceFactory(db), JournalPolicy{1, 1, 1LL << 41, 1000});
    QVERIFY(t.ok());
    auto reset = t.value()->run(0).get();
    QVERIFY(reset.ok());
    QCOMPARE(reset->action, MaintenanceAction::Truncate);
    QVERIFY(!reset->deferred);
    QCOMPARE(reset->result->walBytesAfter, std::int64_t(0));  // the journal file is reset to zero bytes
    QCOMPARE(walBytes(db), std::int64_t(0));
    QCOMPARE(readHistory(db), before2);
    QVERIFY(commitVersions(svc.value(), 1, 2000));  // writing continues normally after a reset
}

void TestWorkspaceJournal::readersDeferWithoutBlocking() {
    QTemporaryDir dir;
    const std::string db = dir.filePath("workspace.sqlite").toStdString();
    auto store = SqliteWorkspaceStore::open(db);
    QVERIFY(store.ok());
    auto svc = WorkspaceService::create(*store.value(), "journal");
    QVERIFY(svc.ok());
    QVERIFY(commitVersions(svc.value(), 20, 0));

    // A reader holding an old snapshot (a second connection with an open read transaction).
    auto readerStore = SqliteWorkspaceStore::open(db);
    QVERIFY(readerStore.ok());
    auto readerSvc = WorkspaceService::open(*readerStore.value());
    QVERIFY(readerSvc.ok());
    const std::string oldHead = readerSvc->snapshot("main")->token.str();
    std::optional<std::unique_ptr<StoreReader>> held;
    {
        auto r = readerStore.value()->read();
        QVERIFY(r.ok());
        held = std::move(r).take();
    }
    auto oldMax = held.value()->maxSequence();
    QVERIFY(oldMax.ok());
    QVERIFY(commitVersions(svc.value(), 100, 100));  // pages the reader's snapshot does not include
    const History before = readHistory(db);

    auto m = JournalMaintainer::start(maintenanceFactory(db), JournalPolicy{1, 1, 1, 1000});
    QVERIFY(m.ok());
    const auto t0 = std::chrono::steady_clock::now();
    auto fut = m.value()->run(0);
    const auto requestMs = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    QVERIFY2(requestMs < 50, qPrintable(QString("request took %1 ms").arg(requestMs)));
    QVERIFY(commitVersions(svc.value(), 1, 500));  // an edit during maintenance commits normally
    auto r = fut.get();
    QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
    QCOMPARE(r->action, MaintenanceAction::Truncate);
    QVERIFY(r->deferred);      // readers on an old snapshot: deferred, not an error
    QVERIFY(r->journalLarge);  // warning size 1 byte: the journal stayed above it
    auto stillOld = held.value()->maxSequence();
    QVERIFY(stillOld.ok() && stillOld.value() == oldMax.value());  // the reader still sees its snapshot
    held.reset();  // the reader closes
    QCOMPARE(readerSvc->snapshot("main")->token.str() == oldHead, false);

    auto again = m.value()->run(2000).get();
    QVERIFY(again.ok());
    QVERIFY(!again->deferred);
    QCOMPARE(again->walBytesAfter, std::int64_t(0));
    History after = readHistory(db);
    QCOMPARE(after.versionHashes.size(), before.versionHashes.size() + 1);  // only the edit made during maintenance was added
    after.versionHashes.erase(after.versionHashes.begin());
    QCOMPARE(after.versionHashes, before.versionHashes);
}

void TestWorkspaceJournal::readOnlyAndPragma() {
    QTemporaryDir dir;
    const std::string db = dir.filePath("workspace.sqlite").toStdString();
    {
        auto store = SqliteWorkspaceStore::open(db);
        QVERIFY(store.ok());
        QVERIFY(WorkspaceService::create(*store.value(), "journal").ok());
        auto st = store.value()->journalStatus();
        QVERIFY(st.ok() && st->supported);
        QCOMPARE(QString::fromStdString(st->journalMode), QStringLiteral("wal"));
        QCOMPARE(st->journalSizeLimit, kJournalSizeLimitBytes);
        QVERIFY(st->autoCheckpointPages > 0);
        // Not inside a transaction: refused while one is open on this connection.
        auto tx = store.value()->read();
        QVERIFY(tx.ok());
        auto busy = store.value()->checkpointJournal(JournalCheckpointMode::Passive);
        QVERIFY(!busy.ok() && busy.error().code == "ws.store.busy");
    }
    SqliteOptions ro;
    ro.readOnly = true;
    auto r = SqliteWorkspaceStore::open(db, ro);
    QVERIFY(r.ok());
    auto st = r.value()->journalStatus();
    QVERIFY(st.ok() && !st->supported);  // a read-only opener never maintains the journal
    auto c = r.value()->checkpointJournal(JournalCheckpointMode::Truncate);
    QVERIFY(c.ok() && !c->supported);
}

MG_QTEST_MAIN(test_workspace_journal, TestWorkspaceJournal)
#include "test_workspace_journal.moc"
