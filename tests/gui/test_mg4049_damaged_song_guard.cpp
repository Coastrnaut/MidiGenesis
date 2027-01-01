// MG-4049 (MG-564 G1): the studio does not save into a song folder known to be damaged. The person's way: the studio
// window (offscreen) makes a song of three versions, the test changes one byte of one version's stored music through its
// own database connection (as tests/workspace_qt/test_fault_corruption.cpp does), and a new window opens the folder. The
// notice center and the status bar are read, an edit is tried, and the database bytes are compared before the open and
// after the window is closed. Nothing is contacted.
// Lead recheck (reader of ae3ccc4efe): a song file of an older schema (the committed version-10 archive) and an empty
// file are not damage: they open writable, upgraded after their safety copy, checked after the upgrade (ac04, ac05); an
// old file that is also damaged is refused, neither upgraded nor changed (ac06). A recent song opened from the start
// screen takes the same way and shows the same notice, and a second open while one runs is refused (ac07).
// Round 3 (reader K): a New Song way (the document's attach) is refused too while an open's check runs (ac09); once an
// older file has been upgraded no Cancel is shown or honoured, and the open is never reported cancelled (ac10).
#include "mg_test_main.h"
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QListWidget>
#include <QProgressDialog>
#include <QPushButton>
#include <QSqlDatabase>
#include <QSettings>
#include <QSqlQuery>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/core/score.h"
#include "midigenesis/shell/start_screen.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/migration_safety.h"
#include "midigenesis/shell/notifications.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "notification_area.h"
#include "opening_progress.h"
#include "start_screen.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d, const QString& song) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.workspaceDir = song;
    o.shell = QStringLiteral("studio2");  // the studio the app starts by default; its notice center holds the notice
    return o;
}
QString dbOf(const QString& song) { return QDir(song).filePath(QString::fromLatin1(ws::kDatabaseFileName)); }

// The bytes of the database file and its write-ahead journal (when present), as one value.
QByteArray songBytes(const QString& song) {
    QByteArray all;
    for (const QString& p : {dbOf(song), dbOf(song) + QStringLiteral("-wal")}) {
        QFile f(p);
        all += p.toUtf8() + ':';
        if (f.open(QIODevice::ReadOnly)) all += f.readAll();
        all += '\n';
    }
    return all;
}

Composition seed(int pitch) {
    Composition c;
    Track t;
    t.id = c.allocateId();
    t.name = "Keys";
    t.notes.push_back({c.allocateId(), 0, 480, pitch, 90});
    c.tracks.push_back(t);
    return c;
}

// The versions of the song, oldest first (read-only; nothing written).
std::vector<ws::RevisionSummary> versions(const QString& song) {
    ws::SqliteOptions ro;
    ro.readOnly = true;
    auto store = ws::SqliteWorkspaceStore::open(dbOf(song).toStdString(), ro);
    if (!store.ok()) return {};
    auto svc = ws::WorkspaceService::open(*store.value());
    if (!svc.ok()) return {};
    auto h = svc.value().history("main", 100);
    if (!h.ok()) return {};
    auto out = h.value();
    std::sort(out.begin(), out.end(), [](const auto& a, const auto& b) { return a.record.sequence < b.record.sequence; });
    return out;
}
std::string scoreText(const QString& song, const std::string& revision) {
    ws::SqliteOptions ro;
    ro.readOnly = true;
    auto store = ws::SqliteWorkspaceStore::open(dbOf(song).toStdString(), ro);
    if (!store.ok()) return {};
    auto svc = ws::WorkspaceService::open(*store.value());
    if (!svc.ok()) return {};
    auto s = svc.value().snapshotAt(revision);
    return s.ok() ? toJson(s.value().envelope.score).dump() : std::string();
}

// A song of three versions made through the studio window, then closed.
void makeSong(QTemporaryDir& d, const QString& song) {
    MainWindow w(opts(d, song));
    for (int pitch : {60, 62, 64}) {
        QVERIFY(w.document()->apply(QStringLiteral("edit %1").arg(pitch), [pitch](Composition& c) {
            c = seed(pitch);
            return okStatus();
        }));
        QVERIFY(w.document()->flushAutosave());
    }
}

// Changes one byte of the stored music of `scoreHash` through the test's own connection.
bool damage(const QString& song, const std::string& scoreHash) {
    bool updated = false;
    {
        QSqlDatabase c = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg4049_damage"));
        c.setDatabaseName(dbOf(song));
        if (!c.open()) return false;
        QSqlQuery get(c);
        get.prepare(QStringLiteral("SELECT data FROM blobs WHERE hash = ?"));
        get.addBindValue(QString::fromStdString(scoreHash));
        if (get.exec() && get.next()) {
            QByteArray data = get.value(0).toByteArray();
            get.finish();
            data[data.size() / 2] = static_cast<char>(data[data.size() / 2] ^ 0x01);
            QSqlQuery q(c);
            q.prepare(QStringLiteral("UPDATE blobs SET data = ? WHERE hash = ?"));
            q.addBindValue(data);
            q.addBindValue(QString::fromStdString(scoreHash));
            updated = q.exec() && q.numRowsAffected() == 1;
            q.finish();
        }
        QSqlQuery ck(c);
        (void)ck.exec(QStringLiteral("PRAGMA wal_checkpoint(TRUNCATE)"));
        ck.finish();
        c.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("mg4049_damage"));
    return updated;
}

std::vector<std::string> damageNotices(MainWindow& w) {
    std::vector<std::string> out;
    if (auto* hub = w.findChild<NotificationHub*>())
        for (const auto& n : hub->center().notices()) {
            const std::string t = n.title + " " + n.happened + " " + n.safe + " " + n.notSaved + " " + n.details;
            if (t.find("The song file is damaged") != std::string::npos) out.push_back(t);
        }
    return out;
}
bool has(const std::string& s, const char* part) { return s.find(part) != std::string::npos; }

// The song file of an older MidiGenesis (the committed cross-version archive, file version 10), as `song`'s song file.
bool plantOldSong(const QString& song) {
    QTemporaryDir unpack;
    auto a = ws::inspectArchive(MG_FIXTURE_DIR "/r6/archive/v1-main-01.mgarchive", unpack.filePath("a").toStdString(), ws::sqliteStoreOpener());
    if (!a.ok()) return false;
    return QDir().mkpath(song) && QFile::copy(QString::fromStdString(a->backupDirectory) + "/backup.sqlite", dbOf(song)) &&
           QFile::setPermissions(dbOf(song), QFile::ReadOwner | QFile::WriteOwner);
}
int userVersion(const QString& song) {
    int v = -1;
    {
        QSqlDatabase c = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg4049_version"));
        c.setDatabaseName(dbOf(song));
        c.setConnectOptions(QStringLiteral("QSQLITE_OPEN_READONLY"));
        if (c.open()) {
            QSqlQuery q(c);
            if (q.exec(QStringLiteral("PRAGMA user_version")) && q.next()) v = q.value(0).toInt();
            q.finish();
            c.close();
        }
    }
    QSqlDatabase::removeDatabase(QStringLiteral("mg4049_version"));
    return v;
}
std::string firstScoreHash(const QString& song) {
    std::string h;
    {
        QSqlDatabase c = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg4049_hash"));
        c.setDatabaseName(dbOf(song));
        c.setConnectOptions(QStringLiteral("QSQLITE_OPEN_READONLY"));
        if (c.open()) {
            QSqlQuery q(c);
            if (q.exec(QStringLiteral("SELECT hash FROM blobs WHERE kind = 'score' ORDER BY hash LIMIT 1")) && q.next())
                h = q.value(0).toString().toStdString();
            q.finish();
            c.close();
        }
    }
    QSqlDatabase::removeDatabase(QStringLiteral("mg4049_hash"));
    return h;
}
QStringList safetyCopies(const QString& song) {
    return QDir(QDir(song).filePath(QString::fromLatin1(ws::kMigrationBackupDirectoryName))).entryList(QDir::AllEntries | QDir::NoDotAndDotDot);
}
bool editStored(MainWindow& w, int pitch) {
    return w.document()->apply(QStringLiteral("edit %1").arg(pitch), [pitch](Composition& c) {
        c = seed(pitch);
        return okStatus();
    }) && w.document()->flushAutosave();
}
void settle() {
    for (int i = 0; i < 10; ++i) QCoreApplication::processEvents();
}
}  // namespace

class TestMg4049DamagedSongGuard : public QObject {
    Q_OBJECT
private slots:
    // AC-1: one damaged older version: named with the ways on, edits refused with the reason, bytes unchanged.
    void damagedOlderVersion() {
        QTemporaryDir d;
        const QString song = d.filePath("song.mgworkspace");
        makeSong(d, song);
        const auto vs = versions(song);
        QVERIFY(vs.size() >= 3);
        QVERIFY(damage(song, vs[vs.size() - 2].record.scoreHash));  // an older version, not the newest
        const QByteArray before = songBytes(song);
        const QString rescue = d.filePath("rescue");
        QVERIFY(QDir().mkpath(rescue));
        {
            MainWindow w(opts(d, song));
            settle();
            QVERIFY(w.document()->workspaceReadOnly());
            QVERIFY(!w.document()->songDamage().problems.isEmpty());
            const QString status = w.statusBar()->currentMessage();
            QVERIFY2(status.contains(QStringLiteral("the song file is damaged")), qPrintable(status));
            const auto notes = damageNotices(w);
            QCOMPARE(notes.size(), std::size_t(1));
            QVERIFY2(has(notes[0], "Nothing is stored into it") && has(notes[0], "read-only") &&
                         has(notes[0], "Restore Backup as New Workspace") && has(notes[0], "Save Recovery Copy"),
                     notes[0].c_str());
            QString why;
            QVERIFY(!w.document()->apply(QStringLiteral("edit after damage"), [](Composition& c) {
                c = seed(67);
                return okStatus();
            }, &why));
            QCOMPARE(w.document()->lastErrorCode(), QStringLiteral("ws.health.corrupt"));
            QVERIFY2(why.contains(QStringLiteral("Not stored: the song file is damaged")), qPrintable(why));
            QString written;
            QVERIFY(w.document()->saveRecoveryCopy(rescue, &written).ok());
            QVERIFY(QFileInfo::exists(written));
            QVERIFY(!written.startsWith(song));
            qInfo("mg4049 ac01: %s", notes[0].c_str());
        }
        QCOMPARE(songBytes(song), before);
    }

    // AC-2: a damaged newest version is shown read-only on the newest version that reads, and named.
    void damagedNewestReadOnly() {
        QTemporaryDir d;
        const QString song = d.filePath("song.mgworkspace");
        makeSong(d, song);
        const auto vs = versions(song);
        QVERIFY(vs.size() >= 3);
        const std::string expected = scoreText(song, vs[vs.size() - 2].record.id.str());
        QVERIFY(!expected.empty());
        QVERIFY(damage(song, vs.back().record.scoreHash));
        const QByteArray before = songBytes(song);
        {
            MainWindow w(opts(d, song));
            settle();
            QVERIFY(w.document()->workspaceReadOnly());
            QVERIFY(w.document()->songDamage().damagedNewest);
            QCOMPARE(toJson(w.document()->comp()).dump(), expected);
            const auto notes = damageNotices(w);
            QCOMPARE(notes.size(), std::size_t(1));
            QVERIFY2(has(notes[0], "The newest version is damaged; showing version"), notes[0].c_str());
            QVERIFY2(has(notes[0], "File > Salvage Damaged Song"), notes[0].c_str());  // MG-5385
        }
        QCOMPARE(songBytes(song), before);
    }

    // AC-3: an intact song opens writable after a check off the window's thread, and an edit is stored as one version.
    void intactSongSaves() {
        QTemporaryDir d;
        const QString song = d.filePath("song.mgworkspace");
        makeSong(d, song);
        const std::size_t count = versions(song).size();
        {
            MainWindow w(opts(d, song));
            settle();
            QVERIFY(!w.document()->workspaceReadOnly());
            QVERIFY(w.document()->songDamage().problems.isEmpty());
            QVERIFY(w.document()->songDamage().checkRan);
            QVERIFY(w.document()->songDamage().checkedOffWindowThread);
            QCOMPARE(damageNotices(w).size(), std::size_t(0));
            QVERIFY(w.document()->apply(QStringLiteral("edit 65"), [](Composition& c) {
                c = seed(65);
                return okStatus();
            }));
            QVERIFY(w.document()->flushAutosave());
        }
        QCOMPARE(versions(song).size(), count + 1);
    }

    // ac04: a song of an older schema is not damage: it opens writable, upgraded after its safety copy, and the whole
    // report runs after the upgrade (clean here).
    void olderSongUpgraded() {
        QTemporaryDir d;
        const QString song = d.filePath("old.mgworkspace");
        QVERIFY(plantOldSong(song));
        QCOMPARE(userVersion(song), 10);
        {
            MainWindow w(opts(d, QString()));
            w.document()->setUpgradeDecider([](const QString&) { return true; });  // MG-5235: the person says yes
            QVERIFY(w.openSongWorkspace(song, QStringLiteral("Old")).ok());
            settle();
            QVERIFY(w.document()->attached());
            QVERIFY(!w.document()->workspaceReadOnly());
            QVERIFY2(w.document()->songDamage().problems.isEmpty(), qPrintable(w.document()->songDamage().problems.join("; ")));
            QVERIFY(w.document()->songDamage().checkRan);
            QCOMPARE(damageNotices(w).size(), std::size_t(0));
            QVERIFY(editStored(w, 66));
        }
        QVERIFY(userVersion(song) > 10);
        QCOMPARE(safetyCopies(song).size(), 1);
        qInfo("mg4049 ac04: schema 10 opened writable, upgraded to %d, safety copy %s", userVersion(song), qPrintable(safetyCopies(song).front()));
    }

    // ac05: a song file without tables yet opens writable as a new song.
    void emptyFileRefused() {
        QTemporaryDir d;
        const QString song = d.filePath("empty.mgworkspace");
        QVERIFY(QDir().mkpath(song));
        {
            QFile f(dbOf(song));
            QVERIFY(f.open(QIODevice::WriteOnly));
        }
        {
            // MG-4856 (ruling 298) replaces amendment 001's rule "an empty file becomes a new song": it is refused.
            MainWindow::Options o = opts(d, song);
            o.workspaceMustExist = true;  // as MainWindow::launch() sets it
            MainWindow w(o);
            settle();
            QVERIFY(!w.document()->attached());
            QVERIFY(w.statusBar()->currentMessage().contains(QStringLiteral("ws.open.unfinished")));
        }
        QCOMPARE(QFileInfo(dbOf(song)).size(), qint64(0));
        QCOMPARE(QDir(song).entryList(QDir::Files | QDir::Hidden).size(), 1);
    }

    // ac06: an old song file that is also damaged is refused: neither upgraded nor changed, no safety copy, and the
    // reason is said.
    void oldAndDamagedRefused() {
        QTemporaryDir d;
        const QString song = d.filePath("old-damaged.mgworkspace");
        QVERIFY(plantOldSong(song));
        const std::string hash = firstScoreHash(song);
        QVERIFY(!hash.empty());
        QVERIFY(damage(song, hash));
        const QByteArray before = songBytes(song);
        {
            MainWindow w(opts(d, song));
            settle();
            QVERIFY(!w.document()->attached());
            const QString status = w.statusBar()->currentMessage();
            QVERIFY2(status.contains(QStringLiteral("ws.health.corrupt")) && status.contains(QStringLiteral("neither upgraded nor changed")) &&
                         status.contains(QStringLiteral("midigenesis_ws export")),
                     qPrintable(status));
            bool noticed = false;  // and one notice in the window's notice center says the same
            if (auto* hub = w.findChild<NotificationHub*>())
                for (const auto& n : hub->center().notices()) {
                    const std::string t = n.title + " " + n.happened + " " + n.safe + " " + n.notSaved + " " + n.details;
                    noticed = noticed || (has(t, "ws.health.corrupt") && has(t, "neither upgraded nor changed"));
                }
            QVERIFY(noticed);
            qInfo("mg4049 ac06: %s", qPrintable(status));
        }
        QCOMPARE(songBytes(song), before);
        QCOMPARE(userVersion(song), 10);
        QVERIFY(safetyCopies(song).isEmpty());
    }

    // MG-4947: an old song whose record of earlier upgrades was altered is refused in the same way.
    void oldWithAlteredStepsRefused() {
        QTemporaryDir d;
        const QString song = d.filePath("old-altered.mgworkspace");
        QVERIFY(plantOldSong(song));
        {
            QSqlDatabase c = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg4947_steps"));
            c.setDatabaseName(dbOf(song));
            QVERIFY(c.open());
            QSqlQuery q(c);
            QVERIFY(q.exec(QStringLiteral("UPDATE schema_migrations SET sha256 = '%1' WHERE version = 1").arg(QString(64, QLatin1Char('0')))));
            q.finish();
            c.close();
        }
        QSqlDatabase::removeDatabase(QStringLiteral("mg4947_steps"));
        const QByteArray before = songBytes(song);
        {
            MainWindow w(opts(d, song));
            settle();
            QVERIFY(!w.document()->attached());
            const QString status = w.statusBar()->currentMessage();
            QVERIFY2(status.contains(QStringLiteral("record of earlier upgrades was changed")), qPrintable(status));
            QVERIFY2(status.contains(QStringLiteral("neither upgraded nor changed")) && !status.contains(QStringLiteral("midigenesis_ws export")),
                     qPrintable(status));
        }
        QCOMPARE(songBytes(song), before);
        QCOMPARE(userVersion(song), 10);
        QVERIFY(safetyCopies(song).isEmpty());
    }

    // MG-4909: an old song that another program holds is not called damaged: the open is refused, nothing changes, no
    // backup is offered, and once the file is free the song opens.
    void oldAndBusyNotDamaged() {
        QTemporaryDir d;
        const QString song = d.filePath("old-busy.mgworkspace");
        QVERIFY(plantOldSong(song));
        QByteArray before;
        {
            QSqlDatabase c = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg4909_busy"));
            c.setDatabaseName(dbOf(song));
            QVERIFY(c.open());
            QSqlQuery q(c);
            QVERIFY(q.exec(QStringLiteral("PRAGMA journal_mode = DELETE")));  // a writer then keeps readers out
            q.finish();
            before = songBytes(song);
            QVERIFY(q.exec(QStringLiteral("BEGIN EXCLUSIVE")));
            {
                MainWindow w(opts(d, song));
                settle();
                QVERIFY(!w.document()->attached());
                const QString status = w.statusBar()->currentMessage();
                QVERIFY2(status.contains(QStringLiteral("could not be checked (ws.store.busy")), qPrintable(status));
                QVERIFY2(status.contains(QStringLiteral("Nothing was changed")), qPrintable(status));
                QVERIFY2(!status.contains(QStringLiteral("damaged")) && !status.contains(QStringLiteral("backup")), qPrintable(status));
                QVERIFY(damageNotices(w).empty());
            }
            QVERIFY(q.exec(QStringLiteral("ROLLBACK")));
            q.finish();
            c.close();
        }
        QSqlDatabase::removeDatabase(QStringLiteral("mg4909_busy"));
        QCOMPARE(songBytes(song), before);
        QCOMPARE(userVersion(song), 10);
        QVERIFY(safetyCopies(song).isEmpty());
        MainWindow w(opts(d, QString()));
        w.document()->setUpgradeDecider([](const QString&) { return true; });  // MG-5235: the person says yes
        const auto opened = w.openSongWorkspace(song, QStringLiteral("Old"));
        QVERIFY2(opened.ok(), opened.ok() ? "" : opened.error().message.c_str());
        settle();
        QVERIFY(w.document()->attached());
        QVERIFY(w.document()->songDamage().problems.isEmpty());
    }

    // ac07: a recent song from the start screen opens the same way as one given at program start: the damage notice
    // with its ways, read-only; a second open started while it runs is refused and touches nothing.
    void recentSongShowsNotice() {
        QTemporaryDir d;
        const QString song = d.filePath("song.mgworkspace");
        makeSong(d, song);
        const auto vs = versions(song);
        QVERIFY(vs.size() >= 3);
        QVERIFY(damage(song, vs[vs.size() - 2].record.scoreHash));
        const QByteArray before = songBytes(song);
        {
            QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
            s.setValue(QString::fromUtf8(shell::kStartRecentKey.data(), int(shell::kStartRecentKey.size())), song);
        }
        const QString other = d.filePath("second-open");
        {
            MainWindow w(opts(d, QString()));
            QVERIFY(w.studioShell());
            Status second = okStatus();
            QObject::connect(w.document(), &StudioDocument::projectOpened, &w, [&] { second = w.openSongWorkspace(other, QStringLiteral("x")); });
            StartScreenDialog start(&w, w.studioShell());
            QVERIFY(start.recentList()->count() >= 1);
            start.recentList()->setCurrentRow(0);
            QVERIFY(start.openSelectedRecent());
            settle();
            QVERIFY(w.document()->attached());
            QVERIFY(w.document()->workspaceReadOnly());
            const auto notes = damageNotices(w);
            QCOMPARE(notes.size(), std::size_t(1));
            QVERIFY2(has(notes[0], "Restore Backup as New Workspace"), notes[0].c_str());
            QVERIFY(!second.ok());
            QCOMPARE(QString::fromStdString(second.error().code), QStringLiteral("doc.open.busy"));
            QVERIFY(!QFileInfo::exists(other));
            qInfo("mg4049 ac07: start screen open: %s; second open: %s", notes[0].c_str(), second.error().message.c_str());
        }
        QCOMPARE(songBytes(song), before);
    }

    // ac08 (FR-007, SC-003, Clarification 1): while the check runs (held open by the test) the window answers: after
    // 500 ms the open's progress dialog shows "Checking the song file" with Cancel, events keep being handled, a second
    // open is refused (doc.open.busy), and Cancel pressed during the check ends the open as cancelled: the song file's
    // bytes and the folder's files are unchanged (no safety copy) and the window has no song attached.
    void checkShowsProgress() {
        QTemporaryDir d;
        const QString song = d.filePath("song.mgworkspace");
        makeSong(d, song);
        const QByteArray before = songBytes(song);
        auto files = [&] {
            QStringList out;
            // The lock file and the database's own journal files (-wal, -shm) come and go with any open; the safety copy
            // folder (migration-backups) or any other new file would show here.
            for (const QString& n : QDir(song).entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden))
                if (!n.contains(QStringLiteral("lock"), Qt::CaseInsensitive) && !n.endsWith(QStringLiteral("-wal")) &&
                    !n.endsWith(QStringLiteral("-shm")))
                    out << n;
            return out;
        };
        const QStringList filesBefore = files();
        std::mutex m;
        std::condition_variable cv;
        bool release = false;
        auto letGo = [&] {
            {
                std::lock_guard<std::mutex> g(m);
                release = true;
            }
            cv.notify_all();
        };
        StudioDocument::setSongCheckHoldForTest([&] {
            std::unique_lock<std::mutex> l(m);
            cv.wait_for(l, std::chrono::seconds(20), [&] { return release; });
        });
        struct Unhold {
            ~Unhold() { StudioDocument::setSongCheckHoldForTest({}); }
        } unhold;
        MainWindow w(opts(d, QString()));
        settle();
        QVERIFY(!w.document()->attached());
        QString label;
        QString cancelText;
        int ticks = 0;
        bool clicked = false;
        Status second = okStatus();
        QTimer poll;
        poll.setInterval(50);
        QObject::connect(&poll, &QTimer::timeout, &w, [&] {
            ++ticks;  // the window keeps handling events while the check runs
            if (clicked) return;
            for (QWidget* top : QApplication::topLevelWidgets()) {
                auto* dlg = qobject_cast<QProgressDialog*>(top);
                if (!dlg || !dlg->isVisible()) continue;
                label = dlg->labelText();
                QPushButton* cancel = dlg->findChild<QPushButton*>();
                if (!cancel || !cancel->isVisible()) continue;
                cancelText = cancel->text();
                second = w.openSongWorkspace(d.filePath("second-open"), QStringLiteral("x"));
                QTest::mouseClick(cancel, Qt::LeftButton);  // the person presses Cancel while the check still runs
                clicked = true;
                letGo();
                return;
            }
        });
        poll.start();
        const Status st = w.openSongWorkspace(song, QStringLiteral("Song"));
        poll.stop();
        letGo();
        QVERIFY2(clicked, "no progress dialog with Cancel appeared during the check");
        QVERIFY2(label.contains(QStringLiteral("Checking the song file")), qPrintable(label));
        QCOMPARE(cancelText, QStringLiteral("Cancel"));
        QVERIFY(ticks >= 1);  // the window handled events while the check ran (the click above came from one of them)
        QVERIFY(!second.ok());
        QCOMPARE(QString::fromStdString(second.error().code), QStringLiteral("doc.open.busy"));
        QVERIFY(!QFileInfo::exists(d.filePath("second-open")));
        QVERIFY(!st.ok());
        QCOMPARE(QString::fromStdString(st.error().code), QStringLiteral("doc.open.cancelled"));
        QVERIFY(!w.document()->attached());
        QVERIFY2(w.statusBar()->currentMessage().contains(QStringLiteral("cancelled")), qPrintable(w.statusBar()->currentMessage()));
        QCOMPARE(songBytes(song), before);
        QVERIFY2(files() == filesBefore, qPrintable(files().join(',') + QStringLiteral(" != ") + filesBefore.join(',')));
        QVERIFY(!QDir(song).exists(QString::fromLatin1(ws::kMigrationBackupDirectoryName)));  // no safety copy
        qInfo("mg4049 ac08: during the check: '%s' [%s], %d event ticks, second open: %s; open: %s", qPrintable(label),
              qPrintable(cancelText), ticks, second.error().code.c_str(), st.error().code.c_str());
    }

    // The window comes up by itself while the person may be typing: Space, Enter, a letter and an early Escape end nothing. Cancel is still
    // reached with Tab and Space, and an Escape later on ends the open.
    void strayKeysDoNotCancel() {
        for (const bool escape : {false, true}) {
            QTemporaryDir d;
            const QString song = d.filePath("song.mgworkspace");
            makeSong(d, song);
            std::atomic<bool> release{false};
            StudioDocument::setSongCheckHoldForTest([&] {
                for (int i = 0; i < 4000 && !release; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(5));
            });
            struct Unhold {
                ~Unhold() { StudioDocument::setSongCheckHoldForTest({}); }
            } unhold;
            MainWindow w(opts(d, QString()));
            settle();
            int ticks = 0;
            bool strayFocus = false, strayEnded = false, tabReached = false, ended = false;
            QTimer poll;
            poll.setInterval(50);
            QObject::connect(&poll, &QTimer::timeout, &w, [&] {
                OpeningProgress* dlg = nullptr;
                for (QWidget* top : QApplication::topLevelWidgets())
                    if (auto* p = dynamic_cast<OpeningProgress*>(top); p && p->isVisible()) dlg = p;
                auto* cancel = dlg ? dlg->findChild<QPushButton*>() : nullptr;
                if (!cancel || !cancel->isVisible()) return;
                ++ticks;
                if (ticks == 1) {
                    dlg->escapeWaitsMs = 600000;  // the second in which Escape doesn't count, however slow this computer is
                    strayFocus = dlg->focusWidget() == cancel;
                    for (const Qt::Key key : {Qt::Key_A, Qt::Key_Space, Qt::Key_Return, Qt::Key_Enter, Qt::Key_Escape}) {
                        QWidget* to = dlg->focusWidget();
                        QTest::keyClick(to ? to : dlg, key);
                    }
                    strayEnded = !dlg->isVisible() || dlg->wasCanceled();
                    if (strayEnded) release = true;
                } else if (ticks == 2) {
                    if (escape) {
                        dlg->escapeWaitsMs = 0;
                        QTest::keyClick(dlg, Qt::Key_Escape);
                    } else {
#ifdef Q_OS_MACOS
                        cancel->setFocus(Qt::TabFocusReason);  // Tab goes to buttons there only when the system is set to it
#else
                        QTest::keyClick(dlg, Qt::Key_Tab);
#endif
                        tabReached = dlg->focusWidget() == cancel;
                        QTest::keyClick(cancel, Qt::Key_Space);
                    }
                    ended = dlg->wasCanceled();
                    release = true;
                }
            });
            poll.start();
            const Status st = w.openSongWorkspace(song, QStringLiteral("Song"));
            poll.stop();
            QVERIFY2(!strayFocus, "Cancel has the focus when the window comes up");
            QVERIFY2(!strayEnded, "a stray key ended the open");
            QCOMPARE(ticks >= 2, true);
            QVERIFY2(escape || tabReached, "Tab doesn't reach Cancel");
            QVERIFY2(ended, escape ? "Escape later on doesn't cancel" : "Space on Cancel doesn't cancel");
            QVERIFY(!st.ok());
            QCOMPARE(QString::fromStdString(st.error().code), QStringLiteral("doc.open.cancelled"));
            QVERIFY(!w.document()->attached());
        }
    }

    // Reader K: the New Song ways (quick start, the AI new song window) attach a song through the document, not through
    // the window's open; while an open's check runs they are refused too, and nothing is created.
    void newSongWayBusy() {
        QTemporaryDir d;
        const QString song = d.filePath("song.mgworkspace");
        makeSong(d, song);
        std::mutex m;
        std::condition_variable cv;
        bool release = false;
        auto letGo = [&] {
            {
                std::lock_guard<std::mutex> g(m);
                release = true;
            }
            cv.notify_all();
        };
        StudioDocument::setSongCheckHoldForTest([&] {
            std::unique_lock<std::mutex> l(m);
            cv.wait_for(l, std::chrono::seconds(20), [&] { return release; });
        });
        struct Unhold {
            ~Unhold() { StudioDocument::setSongCheckHoldForTest({}); }
        } unhold;
        MainWindow w(opts(d, QString()));
        settle();
        const QString fresh = d.filePath("new-song");
        bool tried = false;
        Status during = okStatus();
        QTimer poll;
        poll.setInterval(50);
        QObject::connect(&poll, &QTimer::timeout, &w, [&] {
            if (tried) return;
            for (QWidget* top : QApplication::topLevelWidgets()) {
                auto* dlg = qobject_cast<QProgressDialog*>(top);
                if (!dlg || !dlg->isVisible()) continue;
                // The call a New Song way makes (quick_start_wizard.cpp, ai_new_song_window.cpp).
                during = w.document()->attachWorkspace(fresh, QStringLiteral("New"));
                tried = true;
                letGo();
                return;
            }
        });
        poll.start();
        const Status st = w.openSongWorkspace(song, QStringLiteral("Song"));
        poll.stop();
        letGo();
        QVERIFY2(tried, "no progress dialog appeared during the check");
        QVERIFY(!during.ok());
        QCOMPARE(QString::fromStdString(during.error().code), QStringLiteral("doc.open.busy"));
        QVERIFY2(!QFileInfo::exists(fresh), "the New Song way created a song while another was being opened");
        QVERIFY2(st.ok(), st.ok() ? "" : st.error().message.c_str());
        QVERIFY(w.document()->attached());
        QCOMPARE(QDir(w.document()->workspaceFolder()).absolutePath(), QDir(song).absolutePath());
        qInfo("mg4049 ac09: a New Song attach during the open's check: %s; the open went on and attached the song", during.error().code.c_str());
    }

    // Reader K: once the open has upgraded an older song file, Cancel is gone for the rest of the open: during the check
    // after the upgrade the dialog shows none, Escape and closing the dialog do not end the open, and it never says
    // "cancelled; nothing was changed" (the file was written).
    void upgradeNotCancelled() {
        QTemporaryDir d;
        const QString song = d.filePath("old.mgworkspace");
        QVERIFY(plantOldSong(song));
        std::mutex m;
        std::condition_variable cv;
        bool release = false;
        std::atomic<int> checks{0};
        auto letGo = [&] {
            {
                std::lock_guard<std::mutex> g(m);
                release = true;
            }
            cv.notify_all();
        };
        StudioDocument::setSongCheckHoldForTest([&] {
            if (++checks < 2) return;  // hold only the check after the upgrade
            std::unique_lock<std::mutex> l(m);
            cv.wait_for(l, std::chrono::seconds(20), [&] { return release; });
        });
        struct Unhold {
            ~Unhold() { StudioDocument::setSongCheckHoldForTest({}); }
        } unhold;
        MainWindow w(opts(d, QString()));
        w.document()->setUpgradeDecider([](const QString&) { return true; });  // MG-5235: the person says yes
        settle();
        bool acted = false, cancelShown = true;
        QString label;
        QTimer poll;
        poll.setInterval(50);
        QObject::connect(&poll, &QTimer::timeout, &w, [&] {
            if (acted || checks.load() < 2) return;
            for (QWidget* top : QApplication::topLevelWidgets()) {
                auto* dlg = qobject_cast<QProgressDialog*>(top);
                if (!dlg || !dlg->isVisible()) continue;
                label = dlg->labelText();
                QPushButton* cancel = dlg->findChild<QPushButton*>();
                cancelShown = cancel && cancel->isVisible();
                QTest::keyClick(dlg, Qt::Key_Escape);  // the person presses Escape ...
                dlg->cancel();                         // ... and closes the dialog (what its X and Cancel do)
                acted = true;
                letGo();
                return;
            }
        });
        poll.start();
        const Status st = w.openSongWorkspace(song, QStringLiteral("Old"));
        poll.stop();
        letGo();
        QVERIFY2(acted, "no progress dialog appeared during the check after the upgrade");
        QVERIFY2(!cancelShown, "Cancel was offered after the song file was upgraded");
        QVERIFY2(label.contains(QStringLiteral("Checking the song file")), qPrintable(label));
        QVERIFY2(st.ok(), st.ok() ? "" : (st.error().code + ": " + st.error().message).c_str());
        QVERIFY(w.document()->attached());
        QVERIFY(!w.document()->workspaceReadOnly());
        QVERIFY2(!w.statusBar()->currentMessage().contains(QStringLiteral("cancelled")), qPrintable(w.statusBar()->currentMessage()));
        QVERIFY(userVersion(song) > 10);
        qInfo("mg4049 ac10: after the upgrade no Cancel was offered; Escape and closing the dialog left the open going; "
              "opened writable at schema %d", userVersion(song));
    }
};

MG_QTEST_MAIN(test_mg4049_damaged_song_guard, TestMg4049DamagedSongGuard)
#include "test_mg4049_damaged_song_guard.moc"
