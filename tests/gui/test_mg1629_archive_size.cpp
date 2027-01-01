// MG-1629: File > Export Portable Archive says how large the archive would be, and what takes the most room, in the title of the
// save dialog, before anything is written. A size that can't be worked out does not stop the export: the dialog still comes, and
// the status line gives the reason. Offscreen, songs in a temporary folder, nothing sent.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QDir>
#include <QFileDialog>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/workspace_qt/project_lock.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition song() {
    Composition c;
    c.title = "Size";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 40; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 240;
        n.duration = 240;
        n.pitch = 60 + i % 12;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
void makeSong(const QString& folder) {
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(folder).ok());
    doc.setComposition(song(), "take");
    QVERIFY(doc.saveDraft("mgl.source", QString(1000000, QLatin1Char('x'))).ok());
    QVERIFY(doc.shutdown().ok());
}
// Overwrites the stored drafts of the closed song.
void damageDrafts(const QString& folder) {
    int rows = 0;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg1629"));
        db.setDatabaseName(QDir(folder).filePath(QString::fromLatin1(ws::kDatabaseFileName)));
        QVERIFY(db.open());
        QSqlQuery q(db);
        QVERIFY(q.exec(QStringLiteral("UPDATE blobs SET data = CAST('{damaged' AS BLOB), size = 8 WHERE kind = 'draft'")));
        rows = q.numRowsAffected();
        q = QSqlQuery();
        db.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("mg1629"));
    QVERIFY(rows > 0);
}
}  // namespace

class TestMg1629ArchiveSize : public QObject {
    Q_OBJECT
    // Presses the menu entry, closes the save dialog with Escape and returns its title; `status` is the status line meanwhile.
    static QString titleOfSaveDialog(const QTemporaryDir& d, const QString& folder, QString* status) {
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.workspaceDir = folder;
        MainWindow w(o);
        QString title;
        QTimer look;
        connect(&look, &QTimer::timeout, &w, [&] {
            auto* dialog = qobject_cast<QFileDialog*>(QApplication::activeModalWidget());
            if (!dialog) return;
            title = dialog->windowTitle();
            *status = w.statusText();
            look.stop();
            dialog->reject();
        });
        look.start(10);
        QTest::qWait(50);  // the opening says its own words first (MG-4049, MG-4743: a damaged song is announced once the window runs)
        if (auto* action = w.findChild<QAction*>("actionExportArchive")) action->trigger();
        w.setCloseDecider([] { return 1; });
        w.close();
        return title;
    }
private slots:
    void initTestCase() { QApplication::setAttribute(Qt::AA_DontUseNativeDialogs); }

    void theSizeStandsInTheTitle() {
        QTemporaryDir d;
        const QString folder = d.filePath("size.mgworkspace");
        makeSong(folder);
        if (QTest::currentTestFailed()) return;
        QString status;
        const QString title = titleOfSaveDialog(d, folder, &status);
        QVERIFY2(title.startsWith("Export portable archive - About 1.") && title.contains("most of it: Unsaved drafts (1.0 MB)"), qPrintable(title));
        QVERIFY(QDir(d.path()).entryList({"*.mgarchive"}, QDir::Files).isEmpty());
    }

    void withoutASizeTheExportGoesOn() {
        QTemporaryDir d;
        const QString folder = d.filePath("damaged.mgworkspace");
        makeSong(folder);
        damageDrafts(folder);
        if (QTest::currentTestFailed()) return;
        QString status;
        QCOMPARE(titleOfSaveDialog(d, folder, &status), QString("Export portable archive"));
        QVERIFY2(status.startsWith("The size could not be worked out: "), qPrintable(status));
    }
};

MG_QTEST_MAIN(test_mg1629_archive_size, TestMg1629ArchiveSize)
#include "test_mg1629_archive_size.moc"
