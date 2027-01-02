// MG-4859: the studio and a song file that another program (a virus scanner, a sync program) holds. Held for a moment, the song opens
// normally; held for longer or only online, it isn't opened, the reason is said, and no text calls it damaged or offers a backup.
// Offscreen; made-up songs in a temporary folder.
#include "mg_test_main.h"
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <chrono>
#include <memory>

#include "document.h"
#include "held_file.h"
#include "mainwindow.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/shell/notifications.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "notification_area.h"

using namespace mg;
using namespace mg::gui;
using mg::test::HeldFile;
using mg::test::Shares;

namespace {
MainWindow::Options opts(QTemporaryDir& d, const QString& song = {}) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = song;
    return o;
}
Composition seed(int pitch = 64) {
    Composition c;
    Track t;
    t.id = c.allocateId();
    t.name = "Keys";
    t.notes.push_back({c.allocateId(), 0, 480, pitch, 90});
    c.tracks.push_back(t);
    return c;
}
QString dbOf(const QString& song) { return QDir(song).filePath(QString::fromLatin1(ws::kDatabaseFileName)); }
std::filesystem::path pathOf(const QString& file) { return pathFromUtf8(file.toStdString()); }
QByteArray bytesOf(const QString& file) {
    QFile f(file);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
void makeSong(const QString& folder) {
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(folder, "Held").ok());
    QVERIFY(doc.setComposition(seed(), "work"));
    QVERIFY(doc.shutdown().ok());
}
// Everything the window says: the status line and every notice.
QString words(MainWindow& w) {
    QCoreApplication::processEvents();
    QString all = w.statusBar()->currentMessage();
    if (auto* hub = w.findChild<NotificationHub*>())
        for (const auto& n : hub->center().notices()) all += QLatin1Char('\n') + QString::fromStdString(n.title + " " + n.happened + " " + n.safe + " " + n.notSaved + " " + n.details);
    return all;
}
bool blamesTheSong(const QString& text) {
    return text.contains(QLatin1String("damaged"), Qt::CaseInsensitive) || text.contains(QLatin1String("backup"), Qt::CaseInsensitive);
}
}  // namespace

class TestMg4859HeldFiles : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        if (!mg::test::kHoldsBlock) QSKIP("only on Windows can a program keep a file for itself");
    }
    void cleanup() { platform::setOnlineOnlyForTest({}); }

    // Longer than the database engine's own tries (about 1.4 s), shorter than the wait.
    void heldForAMoment() {
        QTemporaryDir d;
        const QString song = d.filePath("song");
        makeSong(song);
        const HeldFile held(pathOf(dbOf(song)), Shares::Nothing, std::chrono::milliseconds(3000));
        QVERIFY(held.held());
        const auto w = MainWindow::launch(opts(d, song), true);
        QVERIFY2(w->document()->attached(), qPrintable(words(*w)));
        QVERIFY(!w->document()->workspaceReadOnly());
        QCOMPARE(w->document()->comp().tracks.size(), std::size_t(1));
        QVERIFY2(!blamesTheSong(words(*w)), qPrintable(words(*w)));
        QVERIFY(w->close());
    }

    // The check waits beside the window's thread, so the window's events run meanwhile.
    void heldForLonger() {
        QTemporaryDir d;
        const QString song = d.filePath("song");
        makeSong(song);
        const QByteArray before = bytesOf(dbOf(song));
        const auto w = MainWindow::launch(opts(d), true);
        int ticks = 0;
        QTimer timer;
        connect(&timer, &QTimer::timeout, this, [&ticks] { ++ticks; });
        {
            const HeldFile held(pathOf(dbOf(song)), Shares::Nothing, std::chrono::seconds(60));
            QVERIFY(held.held());
            timer.start(20);
            const Status st = w->openSongWorkspace(song, "Held");
            timer.stop();
            const QString said = words(*w);
            QVERIFY(!st.ok());
            QCOMPARE(QString::fromStdString(st.error().code), QStringLiteral("ws.open.held"));
            QVERIFY2(!w->document()->attached(), qPrintable(said));
            QVERIFY2(said.contains("Another program") && said.contains("Nothing was changed"), qPrintable(said));
            QVERIFY2(!blamesTheSong(said), qPrintable(said));
            QVERIFY2(ticks >= 20, qPrintable(QStringLiteral("the window handled %1 timer events").arg(ticks)));
        }
        QCOMPARE(bytesOf(dbOf(song)), before);
        const Status later = w->openSongWorkspace(song, "Held");  // the same window, a moment later
        QVERIFY2(later.ok(), later.ok() ? "" : later.error().message.c_str());
        QVERIFY(w->close());
    }

    // A save in the window gives up after a quarter of a second. It says so, the old file is whole, and the work is there for the next try.
    void aSaveThatGivesUpLosesNothing() {
        QTemporaryDir d;
        const QString file = d.filePath("mine.mgproj");
        const auto w = MainWindow::launch(opts(d), true);
        QVERIFY(w->document()->loadSong(seed(64), "first").ok());
        QVERIFY(w->saveProjectAs(file).ok());
        const QByteArray old = bytesOf(file);
        QVERIFY(w->document()->loadSong(seed(71), "second").ok());
        QVERIFY(w->document()->dirty());
        {
            const HeldFile held(pathOf(file), Shares::Read, std::chrono::seconds(60));
            QVERIFY(held.held());
            const Status st = w->saveProjectAs(file);
            const QString said = w->statusBar()->currentMessage();
            if (st.ok()) QSKIP("this system lets a held file be replaced");
            QVERIFY2(said.contains(QString::fromUtf8(platform::kHeldText.data(), qsizetype(platform::kHeldText.size()))), qPrintable(said));
            QVERIFY(w->document()->dirty());
            QCOMPARE(w->document()->comp().tracks[0].notes[0].pitch, 71);
        }
        QCOMPARE(bytesOf(file), old);
        const Status later = w->saveProjectAs(file);  // the same window, a moment later
        QVERIFY2(later.ok(), later.ok() ? "" : later.error().message.c_str());
        const auto stored = loadProject(file.toStdString());
        QVERIFY(stored.ok());
        QCOMPARE(stored.value().tracks[0].notes[0].pitch, 71);
        QVERIFY(!w->document()->dirty());
        QVERIFY(w->close());
    }

    void onlyOnline() {
        QTemporaryDir d;
        const QString song = d.filePath("song");
        makeSong(song);
        platform::setOnlineOnlyForTest(pathOf(dbOf(song)));
        const HeldFile held(pathOf(dbOf(song)), Shares::Nothing, std::chrono::seconds(60));  // the content can't be fetched
        QVERIFY(held.held());
        const auto w = MainWindow::launch(opts(d, song), true);
        const QString said = words(*w);
        QVERIFY2(!w->document()->attached(), qPrintable(said));
        QVERIFY2(said.contains("only online") && said.contains("Connect to the internet"), qPrintable(said));
        QVERIFY2(!blamesTheSong(said), qPrintable(said));
        QVERIFY(w->close());
    }
};

MG_QTEST_MAIN(test_mg4859_held_files, TestMg4859HeldFiles)
#include "test_mg4859_held_files.moc"
