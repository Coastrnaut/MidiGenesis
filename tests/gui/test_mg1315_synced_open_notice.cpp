// MG-1315 (CAP-0029 AC-1, studio window): opening a song workspace kept in a synchronised folder posts one Warning notice in
// the studio's notice center, once per song per session, naming File > Export Portable Archive...; the notice's action runs
// that File menu action. Offscreen studio window (--shell=studio2); planted folders named "OneDrive" and "Dropbox" in a
// temporary folder; no sync client, share or network.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QDir>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTimer>
#include <memory>
#include <QtTest>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "midigenesis/shell/notifications.h"
#include "notification_area.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(const QString& dir, const QString& workspace) {
    MainWindow::Options o;
    o.settingsFile = dir + "/settings.ini";
    o.journalPath = dir + "/recovery.mgj";
    o.libraryPath = dir + "/library.sqlite";
    o.extensionDir = dir + "/extensions";
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = workspace;
    o.autosaveDebounceMs = 0;
    return o;
}
std::vector<shell::Notice> locationNotices(MainWindow& w) {
    std::vector<shell::Notice> out;
    for (const auto& n : w.studioShell()->notifications()->center().notices())
        if (n.key.rfind("location:", 0) == 0) out.push_back(n);
    return out;
}
void settle() {
    for (int i = 0; i < 6; ++i) QCoreApplication::processEvents();
}
QString plain(const QString& menuText) {
    QString t = menuText;
    return t.remove(QLatin1Char('&'));
}
}  // namespace

class TestMg1315SyncedOpenNotice : public QObject {
    Q_OBJECT
private slots:
    void warnedOncePerSongPerSession();
    void classicFileNotWarned();
};

void TestMg1315SyncedOpenNotice::warnedOncePerSongPerSession() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    QVERIFY(QDir(d.path()).mkpath("OneDrive/Songs"));
    QVERIFY(QDir(d.path()).mkpath("Dropbox"));
    QVERIFY(QDir(d.path()).mkpath("Local"));
    const QString a = d.filePath("OneDrive/Songs/A.mgworkspace");
    const QString b = d.filePath("Dropbox/B.mgworkspace");
    const QString c = d.filePath("Local/C.mgworkspace");
    // Each studio window opens one song (File > Open song folder opens it in a window of its own); the memory of warned
    // songs is the studio session's, across its windows.
    const auto open = [&](const QString& song) {
        auto w = std::make_unique<MainWindow>(opts(d.path(), song));
        w->resize(1200, 800);
        w->show();
        if (!QTest::qWaitForWindowExposed(w.get())) qWarning("the window did not open");
        settle();
        return w;
    };
    auto wa = open(a);
    QVERIFY(wa->document()->attached());
    auto notes = locationNotices(*wa);
    QCOMPARE(int(notes.size()), 1);
    const shell::Notice first = notes[0];
    QVERIFY(first.severity == shell::Severity::Warning);
    QCOMPARE(first.count, std::uint64_t(1));
    QVERIFY2(first.happened.find("'OneDrive' is a synchronised folder") != std::string::npos, first.happened.c_str());
    // It names the File menu action that exists.
    auto* exportAction = wa->findChild<QAction*>(QStringLiteral("actionExportArchive"));
    QVERIFY(exportAction);
    QVERIFY2(first.safe.find(plain(exportAction->text()).toStdString()) != std::string::npos, first.safe.c_str());
    QCOMPARE(int(first.actions.size()), 1);
    QCOMPARE(QString::fromStdString(first.actions[0].label), plain(exportAction->text()));
    // The banner shows it (the studio's notice center), and the song opened (nothing blocked).
    QVERIFY(wa->studioShell()->notifications()->center().banner().has_value());

    // The notice's action runs File > Export Portable Archive... (its own dialog is closed without a target).
    QSignalSpy triggered(exportAction, &QAction::triggered);
    QTimer closer;
    QObject::connect(&closer, &QTimer::timeout, [] {
        if (QWidget* m = QApplication::activeModalWidget()) m->close();
    });
    closer.start(200);
    wa->studioShell()->notifications()->runAction(QStringLiteral("exportArchive"), first.id);
    closer.stop();
    QCOMPARE(triggered.count(), 1);
    wa->close();
    wa.reset();

    // The local song C: no warning. A opened again in this session: no second warning.
    auto wc = open(c);
    QVERIFY(wc->document()->attached());
    QCOMPARE(int(locationNotices(*wc).size()), 0);
    wc->close();
    wc.reset();
    auto wa2 = open(a);
    QVERIFY(wa2->document()->attached());
    QCOMPARE(int(locationNotices(*wa2).size()), 0);
    wa2->close();
    wa2.reset();
    // B gets its own warning, naming its folder.
    auto wb = open(b);
    QVERIFY(wb->document()->attached());
    notes = locationNotices(*wb);
    QCOMPARE(int(notes.size()), 1);
    QCOMPARE(notes[0].count, std::uint64_t(1));
    QVERIFY2(notes[0].happened.find("'Dropbox' is a synchronised folder") != std::string::npos, notes[0].happened.c_str());
    wb->close();
}

// SC-004: a classic .mgproj file in the same synchronised folder opens without a warning: it is no live song database. The
// song folder beside it, opened afterwards, is warned about, so the place itself does count.
void TestMg1315SyncedOpenNotice::classicFileNotWarned() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    QVERIFY(QDir(d.path()).mkpath("OneDrive"));
    const QString file = d.filePath("OneDrive/classic.mgproj");
    Composition song;
    song.title = "Classic";
    QVERIFY(saveProject(file.toStdString(), song).ok());
    MainWindow w(opts(d.path(), QString()));
    w.show();
    settle();
    QSignalSpy opened(w.document(), &StudioDocument::projectOpened);
    const auto st = w.openProject(file);
    QVERIFY2(st.ok(), st ? "" : st.error().message.c_str());
    settle();
    QCOMPARE(opened.count(), 1);  // the signal that the warning listens to was sent
    QVERIFY(!w.document()->attached());
    QVERIFY(w.document()->path().contains(QStringLiteral("OneDrive")));  // the place the notice would name is a synchronised one
    QCOMPARE(int(locationNotices(w).size()), 0);
    w.close();

    MainWindow ws(opts(d.path(), d.filePath("OneDrive/Live.mgworkspace")));
    ws.show();
    settle();
    QVERIFY(ws.document()->attached());
    QCOMPARE(int(locationNotices(ws).size()), 1);
    ws.close();
}

MG_QTEST_MAIN(test_mg1315_synced_open_notice, TestMg1315SyncedOpenNotice)
#include "test_mg1315_synced_open_notice.moc"
