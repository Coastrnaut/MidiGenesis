// MG-343 periodic checkpoint in the studio, on a real SQLite song workspace in a temporary directory: attaching writes a
// stage checkpoint (start of the session); MGL editor text is kept by the timer without pressing Save draft (2 s
// interval, real elapsed time) and restored on reopen; nothing is written while nothing changed; composer persist
// points are stage checkpoints; closing the window writes the close checkpoint; checkpoints never add versions; reserved
// AI-outcome keys are refused. Oracle: the workspace opened independently (read-only) after each step.
#include "mg_test_main.h"
#include <QFile>
#include <QSignalSpy>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include "document.h"
#include "mainwindow.h"
#include "mgl_editor.h"
#include "midigenesis/workspace/checkpoint_scheduler.h"
#include "midigenesis/workspace/journal_maintenance.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::gui;

namespace {
struct Stored {
    std::optional<ws::CheckpointReason> reason;
    std::optional<std::string> mgl;
    std::optional<std::string> view;
    std::size_t versions = 0;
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
    auto cp = svc->latestCheckpoint("main");
    if (cp.ok() && cp.value()) {
        s.reason = cp.value()->record.reason;
        s.checkpointId = cp.value()->record.id.str();
    }
    auto b = ws::latestDrafts(svc.value(), "main");
    if (b.ok()) {
        s.mgl = b->get("mgl.source");
        s.view = b->get("session.view");
    }
    auto h = svc->history("main", ws::kMaxHistoryLimit);
    if (h.ok()) s.versions = h->size();
    return s;
}
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.checkpointIntervalMs = 2000;
    return o;
}
const char* kPlan = "MGL 1\nCOMPOSITION \"Checkpoint fixture\"\nPPQ 96\nTEMPO 100\n";
}  // namespace

class TestStudioCheckpoint : public QObject {
    Q_OBJECT
private slots:
    void documentStageTimerAndReservedKeys();
    void windowKeepsEditorDraftAndClosesCleanly();
    void journalMaintenanceRunsOffTheStudioThread();
    void journalIsLookedAtByTheTimerAndALargeOneIsTold();
};

void TestStudioCheckpoint::documentStageTimerAndReservedKeys() {
    QTemporaryDir dir;
    const QString ws = dir.filePath("song.mgworkspace");
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(ws).ok());
    Stored s0 = readStored(ws);
    QCOMPARE(s0.reason, std::optional<ws::CheckpointReason>(ws::CheckpointReason::Stage));  // session start marker
    QVERIFY(doc.setCheckpointInterval(2000).ok());
    QVERIFY(!doc.setCheckpointInterval(500).ok());
    QTest::qWait(2600);  // clean: nothing written
    QCOMPARE(readStored(ws).checkpointId, s0.checkpointId);
    QVERIFY(doc.setDraftDirty("mgl.source", kPlan).ok());
    QVERIFY(doc.checkpointView()->dirty);
    QCOMPARE(readStored(ws).mgl, std::nullopt);  // nothing written at the change
    QTRY_VERIFY_WITH_TIMEOUT(readStored(ws).mgl == std::optional<std::string>(kPlan), 6000);
    const Stored s1 = readStored(ws);
    QCOMPARE(s1.reason, std::optional<ws::CheckpointReason>(ws::CheckpointReason::Timer));
    QCOMPARE(s1.versions, s0.versions);  // checkpoints never add versions
    QVERIFY(!doc.checkpointView()->dirty);
    const auto refused = doc.setDraftDirty("candidate.lead", "{}");
    QVERIFY(!refused.ok() && refused.error().code == "ws.checkpoint.kind");
    QVERIFY(doc.saveDraft("composer.session", "{}", true).ok());  // composer persist point = stage checkpoint
    QCOMPARE(readStored(ws).reason, std::optional<ws::CheckpointReason>(ws::CheckpointReason::Stage));
    QVERIFY(doc.saveDraft("mgl.source", "MGL 1\n").ok());  // explicit Save draft = manual checkpoint
    QCOMPARE(readStored(ws).reason, std::optional<ws::CheckpointReason>(ws::CheckpointReason::Manual));
    QVERIFY(doc.checkpointStage().ok());
    QCOMPARE(readStored(ws).reason, std::optional<ws::CheckpointReason>(ws::CheckpointReason::Stage));
}

void TestStudioCheckpoint::windowKeepsEditorDraftAndClosesCleanly() {
    QTemporaryDir dir;
    auto o = opts(dir);
    o.workspaceDir = dir.filePath("win.mgworkspace");
    {
        MainWindow w(o);
        w.show();
        auto* editor = w.findChild<MglEditorPanel*>();
        QVERIFY(editor);
        editor->setPlanText(QString::fromUtf8(kPlan));  // typed, never "Save draft"
        QTRY_VERIFY_WITH_TIMEOUT(readStored(o.workspaceDir).mgl == std::optional<std::string>(kPlan), 6000);
        QVERIFY(w.close());
        const Stored closed = readStored(o.workspaceDir);
        QCOMPARE(closed.reason, std::optional<ws::CheckpointReason>(ws::CheckpointReason::Close));
        QVERIFY(closed.view && closed.view->rfind("{\"track\":", 0) == 0);  // studio view kept as session data
    }
    MainWindow again(o);  // the draft is restored into the editor on reopen
    auto* editor = again.findChild<MglEditorPanel*>();
    QVERIFY(editor);
    QCOMPARE(editor->planText(), QString::fromUtf8(kPlan));
    QVERIFY(again.close());
}

// MG-344 smoke: a writable workspace has a maintainer; a request returns at once and a report arrives later; legacy and
// read-only documents have none.
void TestStudioCheckpoint::journalMaintenanceRunsOffTheStudioThread() {
    QTemporaryDir dir;
    const QString ws = dir.filePath("song.mgworkspace");
    StudioDocument legacy;
    QVERIFY(!legacy.requestJournalMaintenance());
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(ws).ok());
    QVERIFY(!doc.journalReport());
    QElapsedTimer t;
    t.start();
    QVERIFY(doc.requestJournalMaintenance());
    QVERIFY(t.elapsed() < 50);
    QTRY_VERIFY_WITH_TIMEOUT(doc.journalReport().has_value(), 5000);
    QVERIFY(doc.journalReport()->before.supported);
    QVERIFY(!doc.journalReport()->journalLarge);
    StudioDocument second;  // the project lock is held: the second document is read-only and never maintains
    QVERIFY(second.attachWorkspace(ws).ok() && second.workspaceReadOnly());
    QVERIFY(!second.requestJournalMaintenance());
}

// MG-344 FR-008: a writable song workspace asks for maintenance by itself every 30 s, and the status bar tells of a journal that
// stays large. The timer is only made to end sooner here; what it does is the studio's own.
void TestStudioCheckpoint::journalIsLookedAtByTheTimerAndALargeOneIsTold() {
    QTemporaryDir dir;
    auto o = opts(dir);
    o.workspaceDir = dir.filePath("win.mgworkspace");
    MainWindow w(o);
    StudioDocument* doc = w.document();
    QVERIFY(doc->attached() && !doc->workspaceReadOnly());
    QList<QTimer*> halfMinute;
    for (auto* t : doc->findChildren<QTimer*>(Qt::FindDirectChildrenOnly))
        if (t->interval() == ws::kDefaultMaintenanceIntervalMs && t->isActive() && !t->isSingleShot()) halfMinute << t;
    QCOMPARE(halfMinute.size(), 1);
    QVERIFY(!doc->journalReport());
    halfMinute.front()->setInterval(20);
    QTRY_VERIFY_WITH_TIMEOUT(doc->journalReport().has_value(), 10000);
    halfMinute.front()->stop();
    // A journal that really stays large: another reader keeps an old version open, so that the journal can't be folded back, and
    // the file is made longer than the warning size (SQLite reads nothing behind its last entry).
    const QString db = o.workspaceDir + "/" + ws::kDatabaseFileName;
    auto readerStore = ws::SqliteWorkspaceStore::open(db.toStdString());
    QVERIFY(readerStore.ok());
    auto held = readerStore.value()->read();
    QVERIFY(held.ok() && held.value()->maxSequence().ok());
    Composition c;
    Track keys;
    keys.id = c.allocateId();
    keys.notes.push_back({c.allocateId(), 0, 480, 60, 90});
    c.tracks.push_back(keys);
    doc->setComposition(c, "seed");
    QVERIFY(doc->flushAutosave());
    const qint64 large = ws::kDefaultWarnAtBytes + 4 * 1024 * 1024;
    QFile journal(db + "-wal");
    QVERIFY(journal.open(QIODevice::ReadWrite | QIODevice::ExistingOnly));
    QVERIFY(journal.size() > 0 && journal.size() < large);
    QVERIFY(journal.resize(large));
    journal.close();
    QSignalSpy sent(doc, &StudioDocument::journalLarge);
    halfMinute.front()->start();
    QTRY_VERIFY_WITH_TIMEOUT(w.statusBar()->currentMessage().contains("journal is large"), 20000);
    halfMinute.front()->stop();
    QVERIFY(sent.count() > 0);
    QVERIFY(sent.last().at(0).toLongLong() >= large);
    const QString told = w.statusBar()->currentMessage();
    QVERIFY2(told.contains(QString("journal is large (%1 MB)").arg(large / (1024 * 1024))) && told.contains("Saved versions are not affected"), qPrintable(told));
    held.value().reset();  // the reader closes
    StudioDocument classic;  // no song workspace: nothing to look after
    for (auto* t : classic.findChildren<QTimer*>(Qt::FindDirectChildrenOnly)) QVERIFY(t->interval() != ws::kDefaultMaintenanceIntervalMs || !t->isActive());
}

MG_QTEST_MAIN(test_studio_checkpoint, TestStudioCheckpoint)
#include "test_studio_checkpoint.moc"
