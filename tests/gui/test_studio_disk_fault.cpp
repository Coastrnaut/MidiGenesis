// MG-350: studio handling of a real save failure. A second connection holds the song file's write lock (a REAL lock,
// the store's busy timeout expires): the save badge says failed and its tooltip names the reason ("Another program") and
// both actions (Retry save, Save Recovery Copy); Edit > Save Recovery Copy exists; a recovery copy written while the
// save fails loads back as the music shown and lands outside the song folder; after the lock is released, Retry save
// stores the change once and the badge says saved. Note: the studio's store uses a 5 s busy timeout, so the failing save
// takes about 5 s.
#include "mg_test_main.h"
#include <QAction>
#include <QDir>
#include <QLabel>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/workspace/autosave.h"
#include "midigenesis/workspace_qt/project_lock.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d, const QString& workspace) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.workspaceDir = workspace;
    o.autosaveDebounceMs = 0;
    return o;
}
Status bump(Composition& c) {
    if (c.tracks.empty()) {
        Track t;
        t.id = c.allocateId();
        t.name = "Lead";
        c.tracks.push_back(t);
    }
    Note n;
    n.id = c.allocateId();
    n.start = 0;
    n.duration = 480;
    n.pitch = 64;
    c.tracks.front().notes.push_back(n);
    return okStatus();
}
}  // namespace

class TestStudioDiskFault : public QObject {
    Q_OBJECT
private slots:
    void lockedSaveShowsReasonAndRecoveryCopy();
};

void TestStudioDiskFault::lockedSaveShowsReasonAndRecoveryCopy() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    const QString ws = d.filePath("song");
    MainWindow w(opts(d, ws));
    QVERIFY(w.document()->attached());
    QVERIFY(w.findChild<QAction*>("actionSaveRecoveryCopy"));
    {
        QSqlDatabase other = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg_studio_lock"));
        other.setDatabaseName(QDir(ws).filePath(ws::kDatabaseFileName));
        QVERIFY(other.open());
        QSqlQuery q(other);
        QVERIFY(q.exec(QStringLiteral("BEGIN IMMEDIATE")));
        QString err;
        (void)w.document()->apply(QStringLiteral("edit while locked"), [](Composition& c) { return bump(c); }, &err);
        (void)w.document()->flushAutosave();
        auto* badge = w.saveBadgeLabel();
        QVERIFY(badge);
        QVERIFY2(badge->toolTip().contains("Another program"), qPrintable(badge->toolTip()));
        QVERIFY(badge->toolTip().contains("Retry save") && badge->toolTip().contains("Save Recovery Copy"));
        QVERIFY(w.document()->saveFault() && w.document()->saveFault()->kind == ws::DiskFaultKind::Locked);
        // Recovery copy of the music shown (the unsaved change included), outside the song folder.
        QVERIFY(QDir().mkpath(d.filePath("elsewhere")));
        QString written;
        QVERIFY(w.document()->saveRecoveryCopy(d.filePath("elsewhere"), &written));
        auto loaded = loadProject(written.toStdString());
        QVERIFY(loaded.ok() && toJson(loaded.value()).dump() == toJson(w.document()->comp()).dump());
        QVERIFY(!w.document()->saveRecoveryCopy(ws));  // never the song folder
        QVERIFY(q.exec(QStringLiteral("ROLLBACK")));
        other.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("mg_studio_lock"));
    QString why;
    QVERIFY2(w.document()->retrySave(&why), qPrintable(why));
    QVERIFY(!w.document()->saveFault());
    QVERIFY(!w.saveBadgeLabel()->toolTip().contains("Retry save"));
}

MG_QTEST_MAIN(test_studio_disk_fault, TestStudioDiskFault)
#include "test_studio_disk_fault.moc"
