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
    QVERIFY(QDir().mkpath(b) && QDir().mkpath(c));  // the song folders exist, as the open dialog gives them
    const auto attach = [](MainWindow& win, const QString& dir, const QString& title) {
        const auto st = win.document()->attachWorkspace(dir, title);
        if (!st.ok()) qWarning("attach %s: %s", qPrintable(title), st.error().message.c_str());
        return st.ok();
    };
    MainWindow w(opts(d.path(), a));  // song A is the first song of the window
    w.resize(1200, 800);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    settle();
    QVERIFY(w.document()->attached());
    auto notes = locationNotices(w);
    QCOMPARE(int(notes.size()), 1);
    const shell::Notice first = notes[0];
    QVERIFY(first.severity == shell::Severity::Warning);
    QCOMPARE(first.count, std::uint64_t(1));
    QVERIFY2(first.happened.find("'OneDrive' is a synchronised folder") != std::string::npos, first.happened.c_str());
    // It names the File menu action that exists.
    auto* exportAction = w.findChild<QAction*>(QStringLiteral("actionExportArchive"));
    QVERIFY(exportAction);
    QVERIFY2(first.safe.find(plain(exportAction->text()).toStdString()) != std::string::npos, first.safe.c_str());
    QCOMPARE(int(first.actions.size()), 1);
    QCOMPARE(QString::fromStdString(first.actions[0].label), plain(exportAction->text()));
    // The banner shows it (the studio's notice center), and the song opened (nothing blocked).
    QVERIFY(w.studioShell()->notifications()->center().banner().has_value());

    // A opened again: no second post (repeat count stays 1).
    QVERIFY(attach(w, c, QStringLiteral("C")));
    settle();
    QVERIFY(attach(w, a, QStringLiteral("A")));
    settle();
    notes = locationNotices(w);
    QCOMPARE(int(notes.size()), 1);
    QCOMPARE(notes[0].count, std::uint64_t(1));
    // B gets its own warning; the local song C none.
    QVERIFY(attach(w, b, QStringLiteral("B")));
    settle();
    notes = locationNotices(w);
    QCOMPARE(int(notes.size()), 2);
    for (const auto& n : notes) QCOMPARE(n.count, std::uint64_t(1));

    // The notice's action runs File > Export Portable Archive... (its own dialog is closed without a target).
    QSignalSpy triggered(exportAction, &QAction::triggered);
    QTimer closer;
    QObject::connect(&closer, &QTimer::timeout, [] {
        if (QWidget* m = QApplication::activeModalWidget()) m->close();
    });
    closer.start(200);
    w.studioShell()->notifications()->runAction(QStringLiteral("exportArchive"), notes[0].id);
    closer.stop();
    QCOMPARE(triggered.count(), 1);
    w.close();
}

MG_QTEST_MAIN(test_mg1315_synced_open_notice, TestMg1315SyncedOpenNotice)
#include "test_mg1315_synced_open_notice.moc"
