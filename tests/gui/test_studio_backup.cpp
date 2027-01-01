// MG-348: studio backup commands on a real song workspace (SQLite files). Back Up Now writes a verified MG-347 backup
// and updates the status label (with an accessible name); a named backup keeps its label in the manifest; a file in
// place of the backup folder makes the backup fail and the failure stays visible in the label and the status text
// until a later backup succeeds; the commands are File menu actions found by object name; the first scheduled backup
// is created when the song is opened. MG-349 adds restore and MG-353 the portable archive export. Real files, no network; the multi-day schedule itself is covered by the Qt-free
// core check with a simulated clock.
#include "mg_test_main.h"
#include <QAction>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d, const QString& workspace) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.workspaceDir = workspace;
    return o;
}
}  // namespace

class TestStudioBackup : public QObject {
    Q_OBJECT
private slots:
    void backupNowNamedAndStatus();
    void failureStaysVisible();
    void restoreFromTheStudio();  // MG-349
    void exportArchiveFromTheStudio();  // MG-353
    void importArchiveFromTheStudio();  // MG-354
    void exportNamesBranchesWithoutCopies();  // MG-4921
};

// MG-4921: a song with 70 branches, opened in the window and exported there: the message names the 6 without readable copies.
void TestStudioBackup::exportNamesBranchesWithoutCopies() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    const QString ws = d.filePath("song");
    QVERIFY(QDir().mkpath(ws));
    {
        auto opened = mg::ws::openWorkspaceDirectory(ws.toUtf8().toStdString(), "test-studio-backup");
        QVERIFY(opened.ok() && !opened->readOnly);
        auto svc = mg::ws::WorkspaceService::create(*opened->store, "Many branches");
        QVERIFY(svc.ok());
        for (int i = 0; i < 70; ++i) {
            const std::string name = i ? "b" + std::to_string(100 + i) : "main";
            if (i) QVERIFY(svc->createBranch(name, mg::ws::BranchKind::Alternative, "main", mg::ws::Actor::user()).ok());
            Composition score;
            score.title = name;
            mg::ws::ChangeRequest change;
            change.branch = name;
            change.baseToken = svc->snapshot(name)->token.str();
            change.proposed = mg::ws::envelopeFromScore(score).value();
            change.reason = name;
            QVERIFY(svc->commit(change, mg::ws::Actor::user()).ok());
        }
    }
    MainWindow w(opts(d, ws));
    QVERIFY(w.document()->attached());
    const QString msg = w.exportArchive(d.filePath("many.mgarchive"));
    QVERIFY2(msg.contains("Also left out: the readable copies (MIDI file and list of notes) of 6 branches, because an archive has room for 64: 'b"), qPrintable(msg));
    QVERIFY2(!msg.contains("'main'"), qPrintable(msg));
}

// MG-354: File > Import Portable Archive as New Workspace... creates a new song folder from an exported archive; an
// existing folder is refused with nothing changed; messages carry no paths; the open song is unchanged.
void TestStudioBackup::importArchiveFromTheStudio() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    const QString ws = d.filePath("song");
    MainWindow w(opts(d, ws));
    QVERIFY(w.document()->attached());
    QVERIFY(w.findChild<QAction*>("actionImportArchive"));
    const QString archive = d.filePath("song.mgarchive");
    QVERIFY2(w.exportArchive(archive).startsWith("Exported"), "export failed");
    const std::string before = w.document()->bridge()->head().revision.id.str();
    const QString target = d.filePath("received");
    const QString msg = w.importArchive(archive, target);
    QVERIFY2(msg.startsWith("Imported"), qPrintable(msg));
    QVERIFY(QFile::exists(target + "/" + ws::kDatabaseFileName));
    QVERIFY(!msg.contains(QDir::toNativeSeparators(d.path())) && !msg.contains(d.path()));
    const QString again = w.importArchive(archive, target);
    QVERIFY2(again.contains("ws.import.exists"), qPrintable(again));
    const std::string after = w.document()->bridge()->head().revision.id.str();
    QVERIFY(after == before);
}

// MG-353: File > Export Portable Archive... writes one verified .mgarchive of the open song; an existing file is never
// replaced; messages carry no paths; the open song is unchanged.
void TestStudioBackup::exportArchiveFromTheStudio() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    const QString ws = d.filePath("song");
    MainWindow w(opts(d, ws));
    QVERIFY(w.document()->attached());
    QVERIFY(w.findChild<QAction*>("actionExportArchive"));
    const std::string before = w.document()->bridge()->head().revision.id.str();
    const QString target = d.filePath("song-copy.mgarchive");
    const QString msg = w.exportArchive(target);
    QVERIFY2(msg.startsWith("Exported"), qPrintable(msg));
    QVERIFY(QFile::exists(target));
    // MG-4921: everything that the archive never holds is named, the unaccepted drafts too; no branch lacks its files here.
    QVERIFY2(msg.contains("left out: stored AI transcripts, the records of AI exchanges, and AI drafts that were refused or not accepted)"), qPrintable(msg));
    QVERIFY(!msg.contains("Also left out"));
    QVERIFY(!msg.contains(QDir::toNativeSeparators(d.path())) && !msg.contains(d.path()));
    const qint64 size = QFileInfo(target).size();
    const QString again = w.exportArchive(target);
    QVERIFY2(again.contains("ws.archive.exists"), qPrintable(again));
    QCOMPARE(QFileInfo(target).size(), size);
    const std::string after = w.document()->bridge()->head().revision.id.str();
    QVERIFY(after == before);
}

// MG-349: the studio's restore command creates a new workspace folder from a verified backup; a damaged backup is refused
// with nothing created; the open song is unchanged.
void TestStudioBackup::restoreFromTheStudio() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    const QString ws = d.filePath("song");
    MainWindow w(opts(d, ws));
    QVERIFY(w.document()->attached());
    QVERIFY(w.findChild<QAction*>("actionRestoreBackup"));
    auto b = w.document()->backupNow(ws::BackupReason::Named, QStringLiteral("for restore"));
    QVERIFY(b.ok());
    const std::string before = w.document()->bridge()->head().revision.id.str();
    const QString target = d.filePath("restored-song");
    const QString msg = w.restoreBackup(QString::fromStdString(b.value().directory), target);
    QVERIFY2(msg.startsWith("Restored"), qPrintable(msg));
    QVERIFY(QFile::exists(target + "/" + ws::kDatabaseFileName));
    QVERIFY(!msg.contains(QDir::toNativeSeparators(d.path())) && !msg.contains(d.path()));
    // A damaged backup: refused, nothing created.
    {
        QFile f(QString::fromStdString(b.value().directory) + "/" + ws::kBackupDatabaseFile);
        QVERIFY(f.open(QIODevice::Append));
        f.write("x");
    }
    const QString refused = w.restoreBackup(QString::fromStdString(b.value().directory), d.filePath("second"));
    QVERIFY2(refused.contains("ws.backup.hash"), qPrintable(refused));
    QVERIFY(!QDir(d.filePath("second")).exists());
    const std::string after = w.document()->bridge()->head().revision.id.str();
    QVERIFY(after == before);
}

void TestStudioBackup::backupNowNamedAndStatus() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    const QString ws = d.filePath("song");
    MainWindow w(opts(d, ws));
    QVERIFY(w.document()->attached());
    const std::string root = QDir(ws).filePath("backups").toStdString();
    // The first scheduled backup is created when the song is opened.
    auto first = ws::listBackups(root);
    QVERIFY(first.ok());
    QCOMPARE(first->size(), std::size_t(1));
    QVERIFY(first->front().manifest && first->front().manifest->reason == ws::BackupReason::Scheduled);

    auto* now = w.findChild<QAction*>("actionBackupNow");
    auto* named = w.findChild<QAction*>("actionBackupNamed");
    auto* status = w.findChild<QAction*>("actionBackupStatus");
    QVERIFY(now && named && status);
    now->trigger();
    auto after = ws::listBackups(root);
    QVERIFY(after.ok());
    QCOMPARE(after->size(), std::size_t(2));
    for (const auto& b : after.value()) QVERIFY(ws::verifyBackupFolder(b.directory, ws::sqliteStoreOpener()).ok());
    auto* label = w.findChild<QLabel*>("backupStatusLabel");
    QVERIFY(label);
    QVERIFY(label->text().contains("Backup"));
    QVERIFY(label->accessibleName().startsWith("Backup status:"));
    QVERIFY(!label->toolTip().contains(QDir::toNativeSeparators(d.path())));

    auto r = w.document()->backupNow(ws::BackupReason::Named, QStringLiteral("before the bridge"));
    QVERIFY(r.ok());
    auto list = ws::listBackups(root);
    QVERIFY(list.ok());
    bool found = false;
    for (const auto& b : list.value())
        if (b.manifest && b.manifest->reason == ws::BackupReason::Named && b.manifest->label == "before the bridge") found = true;
    QVERIFY(found);
    QVERIFY(w.document()->backupStatusText().contains("3 backup(s)"));
}

void TestStudioBackup::failureStaysVisible() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    const QString ws = d.filePath("song");
    QVERIFY(QDir().mkpath(ws));
    {  // a file where the backup folder should be
        QFile f(QDir(ws).filePath("backups"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("not a folder");
    }
    MainWindow w(opts(d, ws));
    QVERIFY(w.document()->attached());
    auto* label = w.findChild<QLabel*>("backupStatusLabel");
    QVERIFY(label);
    QVERIFY2(label->text().contains("failed", Qt::CaseInsensitive), qPrintable(label->text()));
    w.findChild<QAction*>("actionBackupNow")->trigger();
    QVERIFY(label->text().contains("failed", Qt::CaseInsensitive));
    QVERIFY(w.document()->backupStatusText().contains("ws.backup.root"));
    const auto stepsAsideRank = [label] { return label->property("mgStatusStepsAsideRank"); };
    QVERIFY(stepsAsideRank().isValid());
    QCOMPARE(stepsAsideRank().toInt(), -1);  // MG-5359: a failure never makes room for a notice
    // Fix the location: the next backup succeeds and clears the failure.
    QVERIFY(QFile::remove(QDir(ws).filePath("backups")));
    w.findChild<QAction*>("actionBackupNow")->trigger();
    QVERIFY2(!label->text().contains("failed", Qt::CaseInsensitive), qPrintable(label->text()));
    QVERIFY(stepsAsideRank().isValid());
    QCOMPARE(stepsAsideRank().toInt(), 0);
}

MG_QTEST_MAIN(test_studio_backup, TestStudioBackup)
#include "test_studio_backup.moc"
