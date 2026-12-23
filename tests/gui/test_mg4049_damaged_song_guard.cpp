// MG-4049 (MG-564 G1): the studio does not save into a song folder known to be damaged. The person's way: the studio
// window (offscreen) makes a song of three versions, the test changes one byte of one version's stored music through its
// own database connection (as tests/workspace_qt/test_fault_corruption.cpp does), and a new window opens the folder. The
// notice center and the status bar are read, an edit is tried, and the database bytes are compared before the open and
// after the window is closed. Nothing is contacted.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>
#include <algorithm>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/core/score.h"
#include "midigenesis/shell/notifications.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "notification_area.h"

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
};

MG_QTEST_MAIN(test_mg4049_damaged_song_guard, TestMg4049DamagedSongGuard)
#include "test_mg4049_damaged_song_guard.moc"
