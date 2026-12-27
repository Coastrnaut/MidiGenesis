// MG-346 startup recovery in the studio on real temporary workspaces. A "simulated stop" drops the document without the
// MG-345 close sequence (as after a crash). Reopening scans before the new session writes anything: the decider is asked
// once with condition dirty; Recover shows the same score, drafts and pending proposal; Open read-only leaves the
// database file byte-identical and the document read-only; Export writes a .mgproj equal to the stored version, refuses
// an existing file and then opens read-only; a normal close followed by reopen never asks. No provider exists in these
// tests at all.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/startup_recovery.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition seed(int offset = 0) {
    Composition c;
    c.title = "Recovery";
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
QByteArray fileHash(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256);
}

// Writes a session that did not close normally: a stored edit, a draft and a pending proposal; then "stops".
void crashedSession(const QString& ws, const Composition& stored) {
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(ws).ok());
    doc.setComposition(stored, "work");
    QVERIFY(doc.saveDraft("mgl.source", "MGL 1\n").ok());
    // A received assistant result waiting for review (MG-339 receipt), recorded through the journal.
    auto& store = doc.workspaceService()->store();
    ws::RequestJournal journal(store);
    auto head = doc.workspaceService()->snapshot("main").value();
    ws::IdGenerator& ids = ws::processIdGenerator();
    auto tx = std::move(store.write()).take();
    const ws::UtcTime t = ws::utcNow();
    ws::WorkspaceSessionRecord s{ids.next<ws::IdKind::Session>().value(), head.branch.id, ws::SessionMode::Guided, std::nullopt, "{}",
                                 ws::SessionStatus::Completed, t, t};
    ws::TaskRecord task{ids.next<ws::IdKind::Task>().value(), s.id, "melody", "", head.revision.id, "[]", "[]", "local", 1, 1,
                        ws::TaskStatus::Queued, "", t, t};
    QVERIFY(tx->insertSession(s).ok());
    QVERIFY(tx->insertTask(task).ok());
    QVERIFY(tx->commit().ok());
    tx.reset();  // close the write transaction before the journal opens its own
    ws::IntentInput in;
    in.task = task.id;
    in.requestDigest = std::string(64, 'c');
    auto intent = journal.recordIntent(in);
    QVERIFY2(intent.ok(), intent.ok() ? "" : (intent.error().code + " " + intent.error().message).c_str());
    QVERIFY(journal.dispatch(intent->attempt, [](ws::DispatchPermit) { return okStatus(); }).ok());
    ws::ReceiptInput rin;
    rin.attempt = intent->attempt;
    rin.proposed = ws::envelopeFromScore(seed(9)).value();
    QVERIFY(journal.recordReceipt(rin).ok());
    // simulated stop: the document goes away without shutdown()
}
}  // namespace

class TestStudioRecovery : public QObject {
    Q_OBJECT
private slots:
    void recoverShowsTheSameSong();
    void openReadOnlyWritesNothing();
    void exportThenReadOnly();
    void normalCloseOpensSilently();
};

void TestStudioRecovery::recoverShowsTheSameSong() {
    QTemporaryDir dir;
    const QString ws = dir.filePath("song.mgworkspace");
    const Composition stored = seed(3);
    crashedSession(ws, stored);
    StudioDocument doc;
    int asked = 0;
    ws::SessionCondition seen = ws::SessionCondition::Clean;
    doc.setRecoveryDecider([&](const ws::RecoveryScan& scan) {
        ++asked;
        seen = scan.condition;
        return StudioDocument::RecoveryChoice{ws::RecoveryAction::Recover, {}};
    });
    QVERIFY(doc.attachWorkspace(ws).ok());
    QCOMPARE(asked, 1);
    QCOMPARE(seen, ws::SessionCondition::Dirty);
    QVERIFY(!doc.workspaceReadOnly());
    QCOMPARE(canon(doc.comp()), canon(stored));                           // same score
    QCOMPARE(doc.draft("mgl.source"), std::optional<QString>("MGL 1\n"));  // same drafts
    QVERIFY(doc.recoveryScan() && doc.recoveryScan()->pendingProposals.size() == 1);  // same proposal
    QVERIFY(doc.recoverySummary().contains("proposal"));
    QVERIFY(doc.shutdown().ok());
}

void TestStudioRecovery::openReadOnlyWritesNothing() {
    QTemporaryDir dir;
    const QString ws = dir.filePath("song.mgworkspace");
    crashedSession(ws, seed(1));
    const QString db = ws + "/" + ws::kDatabaseFileName;
    const QByteArray before = fileHash(db);
    {
        StudioDocument doc;
        doc.setRecoveryDecider([](const ws::RecoveryScan&) { return StudioDocument::RecoveryChoice{ws::RecoveryAction::OpenReadOnly, {}}; });
        QVERIFY(doc.attachWorkspace(ws).ok());
        QVERIFY(doc.workspaceReadOnly());
        QCOMPARE(canon(doc.comp()), canon(seed(1)));
        QVERIFY(doc.shutdown().ok());  // read-only: nothing written
    }
    QCOMPARE(fileHash(db), before);
}

void TestStudioRecovery::exportThenReadOnly() {
    QTemporaryDir dir;
    const QString ws = dir.filePath("song.mgworkspace");
    crashedSession(ws, seed(2));
    const QString existing = dir.filePath("existing.mgproj");
    {
        QFile f(existing);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("keep");
    }
    {
        StudioDocument doc;
        doc.setRecoveryDecider([&](const ws::RecoveryScan&) { return StudioDocument::RecoveryChoice{ws::RecoveryAction::Export, existing}; });
        // MG-4350: the song opens read-only all the same, and the reason is kept for the window to say
        QVERIFY(doc.attachWorkspace(ws).ok());
        QVERIFY(doc.workspaceReadOnly());
        QVERIFY(doc.recoveryExportFailure().contains("never overwritten"));
        QCOMPARE(QFile(existing).size(), qint64(4));  // never overwritten
    }
    const QString target = dir.filePath("copy.mgproj");
    StudioDocument doc;
    doc.setRecoveryDecider([&](const ws::RecoveryScan&) { return StudioDocument::RecoveryChoice{ws::RecoveryAction::Export, target}; });
    QVERIFY(doc.attachWorkspace(ws).ok());
    QVERIFY(doc.workspaceReadOnly());
    auto loaded = loadProject(target.toStdString());
    QVERIFY(loaded.ok());
    QCOMPARE(canon(loaded.value()), canon(seed(2)));
}

void TestStudioRecovery::normalCloseOpensSilently() {
    QTemporaryDir dir;
    const QString ws = dir.filePath("song.mgworkspace");
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(ws).ok());
        doc.setComposition(seed(), "work");
        QVERIFY(doc.shutdown().ok());
    }
    StudioDocument doc;
    int asked = 0;
    doc.setRecoveryDecider([&](const ws::RecoveryScan&) {
        ++asked;
        return StudioDocument::RecoveryChoice{ws::RecoveryAction::Recover, {}};
    });
    QVERIFY(doc.attachWorkspace(ws).ok());
    QCOMPARE(asked, 0);
    QVERIFY(doc.recoveryScan() && doc.recoveryScan()->condition == ws::SessionCondition::Clean);
}

MG_QTEST_MAIN(test_studio_recovery, TestStudioRecovery)
#include "test_studio_recovery.moc"
