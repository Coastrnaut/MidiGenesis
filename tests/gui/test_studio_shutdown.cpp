// MG-345 graceful shutdown in the studio on real temporary workspaces and legacy journals: closing stores a pending edit
// and the drafts and records the close (reopen shows the same version and drafts; the last checkpoint is a close
// checkpoint at the stored head); a read-only second window writes nothing when it closes; a legacy window that never
// wrote the shared recovery journal leaves another window's journal byte-identical, while a window that wrote it clears
// it on a clean close; with an injected storage failure the close decider's "cancel" keeps the window open and "close
// anyway" leaves no close record (recovery offered on reopen). Oracle: the workspace reopened read-only, file bytes.
#include "mg_test_main.h"
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition seed(int offset = 0) {
    Composition c;
    c.title = "Shutdown";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    for (int i = 0; i < 4; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i + offset;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
std::string canon(const Composition& c) { return toJson(c).dump(); }

struct Stored {
    std::string score;
    std::size_t versions = 0;
    std::optional<ws::CheckpointReason> reason;
    bool closeAtHead = false;
    std::optional<std::string> mgl;
    std::string checkpointId;
};
Stored readStored(const QString& dir) {
    Stored s;
    ws::SqliteOptions o;
    o.readOnly = true;
    auto store = ws::SqliteWorkspaceStore::open((dir + "/" + ws::kDatabaseFileName).toStdString(), o);
    if (!store.ok()) return s;
    auto svc = ws::WorkspaceService::open(*store.value());
    if (!svc.ok()) return s;
    auto head = svc->snapshot("main");
    if (head.ok()) s.score = canon(head->envelope.score);
    auto h = svc->history("main", ws::kMaxHistoryLimit);
    if (h.ok()) s.versions = h->size();
    auto cp = svc->latestCheckpoint("main");
    if (cp.ok() && cp.value()) {
        s.reason = cp.value()->record.reason;
        s.checkpointId = cp.value()->record.id.str();
        s.closeAtHead = head.ok() && cp.value()->record.reason == ws::CheckpointReason::Close &&
                        cp.value()->record.revision == head->revision.id;
    }
    auto b = ws::latestDrafts(svc.value(), "main");
    if (b.ok()) s.mgl = b->get("mgl.source");
    return s;
}
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}
QByteArray bytes(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
}  // namespace

class TestStudioShutdown : public QObject {
    Q_OBJECT
private slots:
    void closeKeepsEditsAndDrafts();
    void readOnlySecondWindowWritesNothing();
    void legacyJournalOwnership();
    void failureCancelAndCloseAnyway();
};

void TestStudioShutdown::closeKeepsEditsAndDrafts() {
    QTemporaryDir dir;
    auto o = opts(dir);
    o.workspaceDir = dir.filePath("song.mgworkspace");
    const Composition edited = seed(7);
    {
        MainWindow w(o);
        w.show();
        QVERIFY(w.document()->apply("edit", [&](Composition& c) { c = edited; return okStatus(); }));
        QVERIFY(w.document()->hasPendingEdits());  // 500 ms debounce: not yet stored
        QVERIFY(w.document()->setDraftDirty("mgl.source", "MGL 1\n").ok());
        QVERIFY(w.close());
    }
    const Stored s = readStored(o.workspaceDir);
    QCOMPARE(s.score, canon(edited));
    QVERIFY(s.closeAtHead);
    QCOMPARE(s.mgl, std::optional<std::string>("MGL 1\n"));
    MainWindow again(o);  // reopen: the same version is shown
    QCOMPARE(canon(again.document()->comp()), canon(edited));
    QVERIFY(again.close());
}

void TestStudioShutdown::readOnlySecondWindowWritesNothing() {
    QTemporaryDir dir;
    const QString ws = dir.filePath("song.mgworkspace");
    StudioDocument first;
    QVERIFY(first.attachWorkspace(ws).ok());
    first.setComposition(seed(), "seed");
    const Stored before = readStored(ws);
    {
        StudioDocument second;  // the project lock is held: read-only
        QVERIFY(second.attachWorkspace(ws).ok() && second.workspaceReadOnly());
        QString summary;
        QVERIFY(second.shutdown({}, &summary).ok());
        QVERIFY(summary.contains("read-only"));
    }
    const Stored after = readStored(ws);
    QCOMPARE(after.checkpointId, before.checkpointId);  // no close record on behalf of the first window
    QCOMPARE(after.versions, before.versions);
    QVERIFY(after.reason != ws::CheckpointReason::Close);
}

void TestStudioShutdown::legacyJournalOwnership() {
    QTemporaryDir dir;
    const QString journal = dir.filePath("recovery.mgj");
    StudioDocument writer;  // window A: has unsaved work in the journal
    writer.setJournalPath(journal);
    writer.setComposition(seed(), "seed");
    QVERIFY(writer.autosave().ok());
    QVERIFY(writer.journalWrittenByThisWindow());
    const QByteArray original = bytes(journal);
    QVERIFY(!original.isEmpty());
    {
        auto o = opts(dir);  // window B: same journal path, never changed anything
        MainWindow other(o);
        QVERIFY(!other.document()->journalWrittenByThisWindow());
        QVERIFY(other.close());
    }
    QCOMPARE(bytes(journal), original);  // A's recovery is untouched
    QVERIFY(writer.hasRecovery());
    writer.clearJournal();  // the window that wrote it may clear it on a clean close
    QVERIFY(!writer.hasRecovery());
}

void TestStudioShutdown::failureCancelAndCloseAnyway() {
    QTemporaryDir dir;
    auto o = opts(dir);
    o.workspaceDir = dir.filePath("fail.mgworkspace");
    MainWindow w(o);
    w.show();
    QVERIFY(w.document()->apply("seed", [](Composition& c) { c = seed(); return okStatus(); }));
    QVERIFY(w.document()->flushAutosave());
    const Stored before = readStored(o.workspaceDir);
    QVERIFY(w.document()->apply("edit", [](Composition& c) { c = seed(4); return okStatus(); }));
    auto* sql = dynamic_cast<ws::SqliteWorkspaceStore*>(&w.document()->workspaceService()->store());
    QVERIFY(sql);
    sql->setStatementHookForTest([](const ws::StatementInfo& s) -> std::optional<Error> {
        if (s.phase == ws::StatementPhase::Before) return Error{"ws.store.io", "simulated I/O error"};
        return std::nullopt;
    });
    int asked = 0;
    w.setCloseDecider([&] { ++asked; return 2; });  // cancel
    QVERIFY(!w.close());
    QCOMPARE(asked, 1);
    QVERIFY(w.isVisible() && w.document()->hasPendingEdits());
    QCOMPARE(readStored(o.workspaceDir).checkpointId, before.checkpointId);  // no close record
    w.setCloseDecider([&] { ++asked; return 1; });  // close anyway
    QVERIFY(w.close());
    QCOMPARE(asked, 2);
    const Stored after = readStored(o.workspaceDir);
    QVERIFY(after.reason != ws::CheckpointReason::Close);  // startup recovery will see an unclean session
    QCOMPARE(after.versions, before.versions);              // nothing deleted, nothing partial
    sql->setStatementHookForTest({});
}

MG_QTEST_MAIN(test_studio_shutdown, TestStudioShutdown)
#include "test_studio_shutdown.moc"
