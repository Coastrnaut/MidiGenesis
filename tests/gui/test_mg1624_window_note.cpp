// MG-1624 (CAP-0225 AC-6) in the studio window (offscreen, real song folders in a temporary folder): a project copy of one
// version, by Save As, by Export in the recovery question and by Edit > Save Recovery Copy, is followed by one notice that says what stays only in the song
// folder. A copy that was not written, and a song without a song folder, get none. No model, no network, no provider.
#include "mg_test_main.h"
#include <QDir>
#include <QFileInfo>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/shell/notifications.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "notification_area.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options options(const QDir& d, const QString& song) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.autosaveDebounceMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = song;
    return o;
}

Composition music(int pitch) {
    Composition c;
    c.title = "Notes";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 4; ++i) t.notes.push_back({c.allocateId(), i * 480, 480, pitch + i, 90});
    c.tracks.push_back(t);
    return c;
}

// A closed song folder with three versions (the first one is empty).
void makeSong(const QString& song) {
    QVERIFY(QDir().mkpath(song));
    auto store = ws::SqliteWorkspaceStore::open(QDir(song).filePath(QString::fromLatin1(ws::kDatabaseFileName)).toStdString());
    QVERIFY(store.ok());
    auto service = ws::WorkspaceService::create(*store.value(), "Notes");
    QVERIFY(service.ok());
    auto bridge = ws::DocumentBridge::attach(service.value());
    QVERIFY(bridge.ok() && bridge->edit(music(60), "first").ok() && bridge->edit(music(64), "second").ok());
}

// The notices with this text, after the window has said what it says.
int notices(MainWindow& w, const char* text) {
    QTest::qWait(50);
    int n = 0;
    if (auto* hub = w.findChild<NotificationHub*>())
        for (const auto& notice : hub->center().notices())
            if (notice.happened.find(text) != std::string::npos || notice.title.find(text) != std::string::npos) ++n;
    return n;
}
const char* kNote = "This file holds only this version's music. 2 other versions stay only in the song workspace;";
const char* kAnyNote = "in the song workspace;";
}  // namespace

class TestMg1624WindowNote : public QObject {
    Q_OBJECT
private slots:
    void savedCopySaysWhatStays() {
        QTemporaryDir tmp;
        const QDir d(tmp.path());
        const QString song = d.filePath("song.mgworkspace"), file = d.filePath("copy.mgproj");
        makeSong(song);
        MainWindow w(options(d, song));
        w.show();
        QVERIFY(w.document()->attached());
        QVERIFY(!w.saveProjectAs(d.filePath("no such folder/copy.mgproj")).ok());
        QCOMPARE(notices(w, kAnyNote), 0);
        QVERIFY(w.saveProjectAs(file).ok());
        const QString said = w.statusBar()->currentMessage();
        QVERIFY2(said.startsWith(QStringLiteral("Saved %1. ").arg(file)) && said.contains(QLatin1String(kNote)), qPrintable(said));
        QCOMPARE(notices(w, kNote), 1);
        QVERIFY(QFileInfo::exists(file));
    }

    // The notice about a damaged song points people to this command.
    void recoveryCopySaysWhatStays() {
        QTemporaryDir tmp;
        const QDir d(tmp.path());
        const QString song = d.filePath("song.mgworkspace"), folder = d.filePath("recovery");
        QVERIFY(d.mkpath(folder));
        makeSong(song);
        MainWindow w(options(d, song));
        w.show();
        QVERIFY(w.document()->attached());
        w.setRecoveryFolderChooser([] { return QString(); });  // the folder question is cancelled
        QVERIFY(!w.saveRecoveryCopyInteractive());
        QCOMPARE(notices(w, kAnyNote), 0);
        w.setRecoveryFolderChooser([&] { return folder; });
        QString file;
        QVERIFY(w.saveRecoveryCopyInteractive(&file));
        const QString said = w.statusBar()->currentMessage();
        QVERIFY2(said.startsWith(QStringLiteral("Recovery copy written: %1. ").arg(QFileInfo(file).fileName())) && said.contains(QLatin1String(kNote)),
                 qPrintable(said));
        QCOMPARE(notices(w, kNote), 1);
        QVERIFY(QFileInfo::exists(file));
    }

    void songWithoutAFolderSaysNothing() {
        QTemporaryDir tmp;
        const QDir d(tmp.path());
        const QString file = d.filePath("plain.mgproj");
        MainWindow w(options(d, QString()));
        w.show();
        QVERIFY(!w.document()->attached());
        QVERIFY(w.saveProjectAs(file).ok());
        QCOMPARE(w.statusBar()->currentMessage(), QStringLiteral("Saved %1").arg(file));
        w.setRecoveryFolderChooser([&] { return d.path(); });
        QVERIFY(w.saveRecoveryCopyInteractive());
        QVERIFY2(w.statusBar()->currentMessage().startsWith("Recovery copy written: "), qPrintable(w.statusBar()->currentMessage()));
        QCOMPARE(notices(w, kAnyNote), 0);
    }

    void recoveryExportSaysWhatStays() {
        QTemporaryDir tmp;
        const QDir d(tmp.path());
        const QString song = d.filePath("song.mgworkspace"), file = d.filePath("rescued.mgproj");
        makeSong(song);
        {
            StudioDocument doc;  // a session that stops without its close sequence
            QVERIFY(doc.attachWorkspace(song).ok());
            QVERIFY(doc.setComposition(music(67), QStringLiteral("third")));
        }
        MainWindow w(options(d, QString()));
        w.show();
        int asked = 0;
        w.document()->setRecoveryDecider([&](const ws::RecoveryScan&) {
            ++asked;
            return StudioDocument::RecoveryChoice{ws::RecoveryAction::Export, file};
        });
        QVERIFY(w.openSongWorkspace(song, QStringLiteral("Song")).ok());
        QCOMPARE(asked, 1);
        QVERIFY(QFileInfo::exists(file) && w.document()->workspaceReadOnly());
        QCOMPARE(notices(w, "The song was exported. This file holds only this version's music. 3 other versions stay"), 1);
        // The same choice with a file that exists writes nothing: the failure is said, no note.
        MainWindow again(options(d, QString()));
        again.show();
        again.document()->setRecoveryDecider([&](const ws::RecoveryScan&) { return StudioDocument::RecoveryChoice{ws::RecoveryAction::Export, file}; });
        QVERIFY(w.close());
        QVERIFY(again.openSongWorkspace(song, QStringLiteral("Song")).ok());
        QCOMPARE(notices(again, "The song was not exported"), 1);
        QCOMPARE(notices(again, kAnyNote), 0);
    }
};

MG_QTEST_MAIN(test_mg1624_window_note, TestMg1624WindowNote)
#include "test_mg1624_window_note.moc"
