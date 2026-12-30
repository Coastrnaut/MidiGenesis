// MG-4856, ruling 298: opening never creates a song. The person's ways to open (a recent song on the start screen, a start
// with --workspace) on folders without a finished song: refused in words, and the folder stays byte for byte as it was.
// New Song still creates, and the refused folder opens once its song file has arrived. Offscreen; synthetic songs in a
// temporary folder; MainWindow::launch() is what the program itself calls.
#include "mg_test_main.h"
#include <QApplication>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSettings>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>
#include <functional>
#include <map>
#include <memory>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "midigenesis/shell/start_screen.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "start_screen.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
const QString kNotHere = QStringLiteral("The song file isn't in this folder (yet). If the folder is synchronised, wait until it is complete.");
const QString kUnfinished = QStringLiteral("holds no finished song");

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
QString dbOf(const QString& song) { return QDir(song).filePath(QString::fromLatin1(ws::kDatabaseFileName)); }

// Every file of the folder with its bytes; a folder that is not there has one entry that says so.
std::map<QString, QByteArray> contents(const QString& folder) {
    std::map<QString, QByteArray> all;
    if (!QFileInfo::exists(folder)) return {{QStringLiteral("(no folder)"), {}}};
    QDirIterator it(folder, QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        QFile f(it.next());
        all[f.fileName()] = f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("(not a file)");
    }
    return all;
}
void put(const QString& file, const QByteArray& bytes) {
    QFile f(file);
    QVERIFY(f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size());
}
Composition seed() {
    Composition c;
    Track t;
    t.id = c.allocateId();
    t.name = "Keys";
    t.notes.push_back({c.allocateId(), 0, 480, 64, 90});
    c.tracks.push_back(t);
    return c;
}
void finishedSong(const QString& folder) {
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(folder, "Arrived").ok());
    QVERIFY(doc.setComposition(seed(), "work"));
    QVERIFY(doc.shutdown().ok());
}
// The database with its tables but no song in it: a creation that stopped in between.
void tablesOnly(const QString& folder) {
    QVERIFY(QDir().mkpath(folder));
    QVERIFY(ws::SqliteWorkspaceStore::open(dbOf(folder).toStdString()).ok());
}
// The files of `from` as a power cut leaves them while `from` is still open: the newest changes are in the journal.
void copyAsAfterCrash(const QString& from, const QString& to) {
    QVERIFY(QDir().mkpath(to));
    QVERIFY(QFile::copy(dbOf(from), dbOf(to)));
    QVERIFY(QFileInfo(dbOf(from) + "-wal").size() > 0);
    QVERIFY(QFile::copy(dbOf(from) + "-wal", dbOf(to) + "-wal"));
}

struct Case {
    const char* name;
    std::function<void(const QString&)> make;
};
const std::vector<Case>& withoutFile() {
    static const std::vector<Case> cases{
        {"empty folder", [](const QString& f) { QVERIFY(QDir().mkpath(f)); }},
        {"only the journal has arrived", [](const QString& f) {
             QVERIFY(QDir().mkpath(f));
             put(dbOf(f) + "-wal", "journal that came first");
         }},
        {"the file has another name", [](const QString& f) {
             finishedSong(f);
             QVERIFY(QFile::rename(dbOf(f), QDir(f).filePath("workspace-PC2.sqlite")));
         }},
    };
    return cases;
}
const std::vector<Case>& unfinished() {
    static const std::vector<Case> cases{
        {"file of 0 bytes", [](const QString& f) {
             QVERIFY(QDir().mkpath(f));
             put(dbOf(f), {});
         }},
        {"0 bytes beside a journal", [](const QString& f) {
             QVERIFY(QDir().mkpath(f));
             put(dbOf(f), {});
             put(dbOf(f) + "-wal", "journal that came first");
         }},
        {"database without tables", [](const QString& f) {
             QVERIFY(QDir().mkpath(f));
             {
                 QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", "mg4856");
                 db.setDatabaseName(dbOf(f));
                 QVERIFY(db.open());
                 QVERIFY(QSqlQuery(db).exec("PRAGMA user_version = 0"));
                 QVERIFY(QSqlQuery(db).exec("VACUUM"));
                 db.close();
             }
             QSqlDatabase::removeDatabase("mg4856");
             QVERIFY(QFileInfo(dbOf(f)).size() > 0);
         }},
        {"tables without a song", tablesOnly},
        {"tables without a song, after a crash", [](const QString& f) {
             QTemporaryDir live;
             auto store = ws::SqliteWorkspaceStore::open(dbOf(live.path()).toStdString());
             QVERIFY(store.ok());
             copyAsAfterCrash(live.path(), f);
         }},
    };
    return cases;
}

// The start screen: the first recent song, opened with its button. What the dialog then says.
QString openRecent(MainWindow& w) {
    StartScreenDialog start(&w, w.studioShell());
    if (start.recentList()->count() < 1) return QStringLiteral("no recent song");
    start.recentList()->setCurrentRow(0);
    if (!start.openRecentButton()->isEnabled()) return QStringLiteral("the recent song cannot be chosen");
    start.openRecentButton()->click();
    return start.announcementLabel()->text();
}
void remember(QTemporaryDir& d, const QString& song) {
    QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
    shell::RecentSongs list;
    list.add(song.toStdString());
    s.setValue(QString::fromUtf8(shell::kStartRecentKey.data(), int(shell::kStartRecentKey.size())), QString::fromStdString(list.encode()));
}
void refusedAsRecent(const Case& c, const QString& words) {
    QTemporaryDir d;
    const QString song = d.filePath("song");
    c.make(song);
    if (QTest::currentTestFailed()) return;
    const auto before = contents(song);
    remember(d, song);
    {
        MainWindow w(opts(d));
        const QString said = openRecent(w);
        QVERIFY2(said.contains(words), qPrintable(QString::fromLatin1(c.name) + ": " + said));
        QVERIFY2(!w.document()->attached(), c.name);
    }
    QVERIFY2(contents(song) == before, c.name);
}
void refusedAtStart(const Case& c, const QString& words) {
    QTemporaryDir d;
    const QString song = d.filePath("song");
    c.make(song);
    if (QTest::currentTestFailed()) return;
    const auto before = contents(song);
    {
        const auto w = MainWindow::launch(opts(d, song), true);
        const QString said = w->statusBar()->currentMessage();
        QVERIFY2(said.contains(words), qPrintable(QString::fromLatin1(c.name) + ": " + said));
        QVERIFY2(!w->document()->attached(), c.name);
        QVERIFY(w->close());
    }
    QVERIFY2(contents(song) == before, c.name);
}
}  // namespace

class TestMg4856OpeningIsSafe : public QObject {
    Q_OBJECT
private slots:
    void recentSongRefused() {
        for (const Case& c : withoutFile()) {
            refusedAsRecent(c, kNotHere);
            if (QTest::currentTestFailed()) return;
        }
    }
    void startWithFolderRefused() {
        for (const Case& c : withoutFile()) {
            refusedAtStart(c, kNotHere);
            if (QTest::currentTestFailed()) return;
        }
        refusedAtStart({"no folder", [](const QString&) {}}, QStringLiteral("This song folder does not exist. Nothing was created."));
    }
    void unfinishedFileRefused() {
        for (const Case& c : unfinished()) {
            refusedAsRecent(c, kUnfinished);
            if (QTest::currentTestFailed()) return;
            refusedAtStart(c, kUnfinished);
            if (QTest::currentTestFailed()) return;
        }
    }
    // FR-001's exception: a half-made file above 8 MB whose journal isn't empty is not looked into before the open. The open
    // finds no song in it and stops; no song is made.
    void bigUnfinishedFileIsNotFilled() {
        QTemporaryDir d, live;
        const QString song = d.filePath("song");
        tablesOnly(live.path());
        {
            QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", "mg4856big");
            db.setDatabaseName(dbOf(live.path()));
            QVERIFY(db.open());
            QVERIFY(QSqlQuery(db).exec("PRAGMA journal_mode = WAL"));
            QVERIFY(QSqlQuery(db).exec("PRAGMA wal_autocheckpoint = 0"));
            QVERIFY(QSqlQuery(db).exec("CREATE TABLE half_made(bytes BLOB)"));
            QVERIFY(QSqlQuery(db).exec("INSERT INTO half_made VALUES(randomblob(9000000))"));
            copyAsAfterCrash(live.path(), song);
            db.close();
        }
        QSqlDatabase::removeDatabase("mg4856big");
        QVERIFY(ws::requireSong(song.toStdString()).ok());  // the exception
        {
            const auto w = MainWindow::launch(opts(d, song), true);
            QVERIFY(!w->document()->attached());
            QVERIFY(w->close());
        }
        ws::SqliteOptions look;
        look.readOnly = true;
        look.integrityCheckOnly = true;
        auto store = ws::SqliteWorkspaceStore::open(dbOf(song).toStdString(), look);
        QVERIFY2(store.ok(), store.ok() ? "" : store.error().message.c_str());
        const auto none = store.value()->withoutSong();
        QVERIFY(none.ok() && none.value());
    }
    void newSongStillCreates() {
        QTemporaryDir d;
        const QString song = d.filePath("new song");
        MainWindow w(opts(d));
        QVERIFY(w.document()->attachWorkspace(song, "New").ok());  // what the New Song page calls
        QVERIFY(w.document()->attached() && !w.document()->workspaceReadOnly());
        QVERIFY(QFileInfo(dbOf(song)).size() > 0);
    }
    // The same window, the same recent song: refused while the file is on its way, opened with its notes when it is there.
    void opensWhenItArrives() {
        QTemporaryDir d, other;
        const QString song = d.filePath("song"), source = other.filePath("song");
        finishedSong(source);
        QVERIFY(QDir().mkpath(song));
        remember(d, song);
        MainWindow w(opts(d));
        QVERIFY(openRecent(w).contains(kNotHere));
        QVERIFY(QFile::copy(dbOf(source), dbOf(song)));
        (void)openRecent(w);
        QVERIFY(w.document()->attached());
        QCOMPARE(w.document()->comp().tracks.size(), std::size_t(1));
    }
    // A finished song whose newest changes are still in the journal is a song: the check never refuses it.
    void songAfterCrashOpens() {
        QTemporaryDir d, live;
        const QString song = d.filePath("song");
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(live.path(), "Crashed").ok());
        QVERIFY(doc.setComposition(seed(), "work"));
        copyAsAfterCrash(live.path(), song);
        QVERIFY(ws::requireSong(song.toStdString()).ok());
        const auto w = MainWindow::launch(opts(d, song), true);
        QVERIFY(w->document()->attached());
        QCOMPARE(w->document()->comp().tracks.size(), std::size_t(1));
        QVERIFY(w->close());
    }
};

MG_QTEST_MAIN(test_mg4856_opening_is_safe, TestMg4856OpeningIsSafe)
#include "test_mg4856_opening_is_safe.moc"
