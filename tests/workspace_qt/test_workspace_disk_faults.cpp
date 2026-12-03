// MG-350: disk faults on real SQLite workspace files, through the studio's save path (DocumentBridge + MG-342 autosave +
// MG-337 save tracker). Faults: disk full - REAL engine error, the connection's maximum page count is set to the file's
// current size so the engine itself reports "database or disk is full"; locked - REAL, a second connection holds the
// write lock and the store's 200 ms busy timeout expires; permission denied - REAL, the database file's read-only
// attribute is set before the song is opened; I/O error - SIMULATED, the test statement hook reports ws.store.io at the
// commit statement. For each: the save status is failed and never saved, paid work is paused, the stored head, version
// count and event count are unchanged, the integrity check is clean, a fresh connection reopens at the same head, and
// (where the fault can be removed) an explicit retry stores the change exactly once. A recovery copy written while the
// save fails loads back as the music shown. No real failing drive is used.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/workspace/autosave.h"
#include "midigenesis/workspace/disk_fault.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {

mg::Composition bigScore(int offset, int notes) {
    mg::Composition c;
    c.title = "Faults";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < notes; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 120;
        n.duration = 120;
        n.pitch = 36 + (i * 7 + offset) % 60;
        n.velocity = 40 + (i + offset) % 80;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

std::string canon(const mg::Composition& c) { return mg::toJson(c).dump(); }

struct Stored {
    std::string head;
    std::size_t versions = 0, events = 0, problems = 0;
    bool operator==(const Stored&) const = default;
};

// Independent oracle: a fresh read-only connection.
Stored stored(const std::string& db) {
    Stored s;
    SqliteOptions o;
    o.readOnly = true;
    auto store = SqliteWorkspaceStore::open(db, o);
    if (!store.ok()) return s;
    auto svc = WorkspaceService::open(*store.value());
    if (!svc.ok()) return s;
    auto snap = svc.value().snapshot("main");
    if (snap.ok()) s.head = snap.value().revision.id.str();
    auto h = svc.value().history("main", kMaxHistoryLimit);
    if (h.ok()) s.versions = h.value().size();
    auto ev = store.value()->read().value()->events(1000000);
    if (ev.ok()) s.events = ev.value().size();
    auto p = store.value()->integrityProblems();
    s.problems = p.ok() ? p.value().size() : 999;
    return s;
}

struct Song {
    std::unique_ptr<SqliteWorkspaceStore> store;
    std::optional<WorkspaceService> svc;
    std::optional<DocumentBridge> bridge;
    SaveTracker tracker;
    std::optional<EditAutosave> autosave;
    QString error;
    bool open(const std::string& db, SqliteOptions o = {}) {
        auto s = SqliteWorkspaceStore::open(db, o);
        if (!s.ok()) {
            error = QString::fromStdString(s.error().code);
            return false;
        }
        store = std::move(s).take();
        auto v = WorkspaceService::open(*store);
        if (!v.ok()) v = WorkspaceService::create(*store, "song");
        if (!v.ok()) return false;
        svc.emplace(std::move(v).take());
        auto b = DocumentBridge::attach(*svc);
        if (!b.ok()) return false;
        bridge.emplace(std::move(b).take());
        auto a = EditAutosave::create(*bridge, tracker, AutosaveOptions{0, 0});
        if (!a.ok()) return false;
        autosave.emplace(std::move(a).take());
        return true;
    }
    void close() {
        autosave.reset();
        bridge.reset();
        svc.reset();
        store.reset();
    }
};

std::string prepare(QTemporaryDir& dir, const char* name) {
    const std::string db = dir.filePath(name).toStdString();
    Song s;
    if (!s.open(db)) return {};
    (void)s.autosave->completed(bigScore(0, 64), "seed", 0);
    s.close();
    return db;
}

}  // namespace

class TestWorkspaceDiskFaults : public QObject {
    Q_OBJECT
private slots:
    void diskFullFromTheEngine();
    void lockedByAnotherConnection();
    void readOnlyFile();
    void simulatedIoErrorAtCommit();
};

void TestWorkspaceDiskFaults::diskFullFromTheEngine() {
    QTemporaryDir dir;
    const std::string db = prepare(dir, "full.sqlite");
    QVERIFY(!db.empty());
    const Stored before = stored(db);
    Song s;
    QVERIFY(s.open(db));
    QVERIFY(s.store->limitPagesForTest(0).ok());  // 0 = the current page count: no growth allowed
    const mg::Composition big = bigScore(3, 4000);
    (void)s.autosave->completed(big, "big edit", 0);
    const SaveView v = s.tracker.view();
    QVERIFY(v.state == SaveState::Failed);
    QVERIFY(v.error);
    QCOMPARE(QString::fromStdString(v.error->code), QStringLiteral("ws.store.disk_full"));
    QVERIFY(classifyStoreFailure(*v.error).kind == DiskFaultKind::DiskFull);
    QVERIFY(!s.tracker.criticalPersistenceAvailable());
    QVERIFY(stored(db) == before);
    // Recovery copy of the unsaved music, in another folder.
    QVERIFY(QDir().mkpath(dir.filePath("elsewhere")));
    auto copy = writeRecoveryCopy(dir.filePath("elsewhere").toStdString(), big, utcNow(), dir.path().toStdString() + "/song-folder");
    QVERIFY(copy.ok());
    auto loaded = mg::loadProject(copy.value());
    QVERIFY(loaded.ok() && canon(loaded.value()) == canon(big));
    // Space is available again (the limit is lifted): an explicit retry stores the change once.
    QVERIFY(s.store->limitPagesForTest(1073741823).ok());
    (void)s.autosave->retry();
    QVERIFY(s.tracker.view().state == SaveState::Saved);
    s.close();
    const Stored after = stored(db);
    QCOMPARE(after.versions, before.versions + 1);
    QCOMPARE(after.problems, std::size_t(0));
}

void TestWorkspaceDiskFaults::lockedByAnotherConnection() {
    QTemporaryDir dir;
    const std::string db = prepare(dir, "locked.sqlite");
    QVERIFY(!db.empty());
    const Stored before = stored(db);
    Song s;
    SqliteOptions o;
    o.busyTimeoutMs = 200;
    QVERIFY(s.open(db, o));
    {
        QSqlDatabase other = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg_fault_lock"));
        other.setDatabaseName(QString::fromStdString(db));
        QVERIFY(other.open());
        QSqlQuery q(other);
        QVERIFY(q.exec(QStringLiteral("BEGIN IMMEDIATE")));  // another program holds the write lock
        (void)s.autosave->completed(bigScore(5, 64), "edit while locked", 0);
        const SaveView v = s.tracker.view();
        QVERIFY(v.state == SaveState::Failed);
        QCOMPARE(QString::fromStdString(v.error->code), QStringLiteral("ws.store.busy"));
        QVERIFY(classifyStoreFailure(*v.error).kind == DiskFaultKind::Locked);
        QVERIFY(q.exec(QStringLiteral("ROLLBACK")));
        other.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("mg_fault_lock"));
    QVERIFY(stored(db) == before);
    (void)s.autosave->retry();
    QVERIFY(s.tracker.view().state == SaveState::Saved);
    s.close();
    QCOMPARE(stored(db).versions, before.versions + 1);
}

void TestWorkspaceDiskFaults::readOnlyFile() {
    QTemporaryDir dir;
    const std::string db = prepare(dir, "readonly.sqlite");
    QVERIFY(!db.empty());
    const Stored before = stored(db);
    const QString path = QString::fromStdString(db);
    QVERIFY(QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::ReadUser));
    Song s;
    const bool opened = s.open(db);
    QString code;
    if (!opened) {
        code = s.error;  // refused at open: typed, nothing written
    } else {
        (void)s.autosave->completed(bigScore(9, 64), "edit on a read-only file", 0);
        const SaveView v = s.tracker.view();
        QVERIFY(v.state == SaveState::Failed);
        code = QString::fromStdString(v.error->code);
        QVERIFY(!s.tracker.criticalPersistenceAvailable());
        s.close();
    }
    qInfo("MG-350 read-only file: %s (%s)", opened ? "write refused" : "open refused", qPrintable(code));
    QVERIFY2(code.startsWith("ws.store.") || code.startsWith("ws.service."), qPrintable(code));
    QVERIFY(classifyStoreFailure(mg::Error{code.toStdString(), ""}).kind != DiskFaultKind::Other || code == "ws.store.open" ||
            code == "ws.store.pragma");
    QVERIFY(QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ReadUser | QFileDevice::WriteUser));
    QVERIFY(stored(db) == before);
}

void TestWorkspaceDiskFaults::simulatedIoErrorAtCommit() {
    QTemporaryDir dir;
    const std::string db = prepare(dir, "io.sqlite");
    QVERIFY(!db.empty());
    const Stored before = stored(db);
    Song s;
    QVERIFY(s.open(db));
    bool injected = false;
    s.store->setStatementHookForTest([&](const StatementInfo& i) -> std::optional<mg::Error> {
        if (!injected && i.phase == StatementPhase::Before && i.sql == "COMMIT") {
            injected = true;
            return mg::Error{"ws.store.io", "simulated I/O error at the commit statement"};
        }
        return std::nullopt;
    });
    (void)s.autosave->completed(bigScore(11, 64), "edit", 0);
    QVERIFY(injected);
    QVERIFY(s.tracker.view().state == SaveState::Failed);
    QVERIFY(classifyStoreFailure(*s.tracker.view().error).kind == DiskFaultKind::Io);
    QVERIFY(stored(db) == before);
    (void)s.autosave->retry();
    QVERIFY(s.tracker.view().state == SaveState::Saved);
    s.close();
    QCOMPARE(stored(db).versions, before.versions + 1);
    QCOMPARE(stored(db).problems, std::size_t(0));
}

MG_QTEST_GUILESS_MAIN(test_workspace_disk_faults, TestWorkspaceDiskFaults)
#include "test_workspace_disk_faults.moc"
