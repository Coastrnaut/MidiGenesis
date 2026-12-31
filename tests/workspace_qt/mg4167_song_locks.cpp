// MG-4167 (extends MG-2784): looking at an open song file never makes the program lose its locks on it. On Linux
// closing any handle of a file drops every record lock the process holds on that file (on macOS it depends on
// the SQLite that Qt uses: Apple's own keeps the lock, the Mac's probe of 2026-12-22 19:23); before MG-4167 every
// read-only open read the song's header with a plain handle first, also while this process had the song open for
// writing. The planted parts can only turn red on Linux: Windows locks are not dropped that way, so the two
// lock cases say "skipped" there; the list and the close compaction cases run everywhere.
// ac01: a second program (song_lock_probe lock) finds the writer's shared lock on the song file before and after a
//       read-only open in the writer's program (POSIX); with the planted order (headerReadFirstForTest, the order
//       before MG-4167) the lock is gone afterwards on Linux: the planted fault is caught; on macOS it is held
//       with Apple's SQLite (Homebrew's Qt) and gone with a Qt that brings its own SQLite: both pass, and the line says which.
// ac01_save: Linux: another program has the song open and closes it after a read-only open here; both journal helper
//       files are still there and a third program reads the next save. With the planted order the save is lost or
//       the helper files are gone (caught). macOS's engine keeps the helper files anyway, so this case runs on Linux.
// ac02: the open-songs list (open, another spelling of the path, a relative path, two stores, close, close compaction, the unchangeable
//       fallback not counted); the MG-2784 fallback still opens a song nobody has open; a failed read-only open of a
//       song this program has open keeps the first error and never reaches the fallback.
// ac03: the source check (the SQLite header signature is looked for in src/ only in the guarded check) and the close
//       compaction's helper-file removal under the exclusive lock (a writer opening at that moment is refused).
// Contract: specs/4167-mg-4167-song-file-read-keeps-locks/contracts/song-locks.md. Made-up songs, offline, test-time only.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QTemporaryDir>

#include <cstdio>
#include <memory>
#include <string>

#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_OK(r) do { if (!(r).ok()) { std::fprintf(stderr, "CHECK failed: %s.ok(): %s %s (%s:%d)\n", #r, (r).error().code.c_str(), (r).error().message.c_str(), __FILE__, __LINE__); return 1; } } while (0)

namespace {

mg::Composition score(int offset) {
    mg::Composition c;
    c.title = "Locks";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 32; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 120;
        n.duration = 120;
        n.pitch = 48 + (i * 3 + offset) % 36;
        n.velocity = 60 + (i + offset) % 40;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

// One saved edit; returns the new head revision id (empty on failure, with the error printed).
std::string save(SqliteWorkspaceStore& store, int offset) {
    auto svc = WorkspaceService::open(store);
    if (!svc.ok()) { std::fprintf(stderr, "open service: %s\n", svc.error().message.c_str()); return {}; }
    auto snap = svc.value().snapshot("main");
    if (!snap.ok()) { std::fprintf(stderr, "snapshot: %s\n", snap.error().message.c_str()); return {}; }
    auto env = applyManualEdit(snap.value().envelope, score(offset), "edit");
    if (!env.ok()) return {};
    ChangeRequest r;
    r.branch = "main";
    r.baseToken = snap.value().token.str();
    r.proposed = std::move(env).take();
    r.reason = "edit";
    auto c = svc.value().commit(r, Actor::user());
    if (!c.ok()) { std::fprintf(stderr, "save: %s %s\n", c.error().code.c_str(), c.error().message.c_str()); return {}; }
    auto after = svc.value().snapshot("main");
    return after.ok() ? after.value().revision.id.str() : std::string();
}

// A new song with one saved edit; the store stays open for writing (write-ahead logging, helper files present).
mg::Result<std::unique_ptr<SqliteWorkspaceStore>> seed(const std::string& db) {
    auto s = SqliteWorkspaceStore::open(db, SqliteOptions{});
    if (!s.ok()) return s.error();
    auto svc = WorkspaceService::create(*s.value(), "song");
    if (!svc.ok()) return svc.error();
    if (save(*s.value(), 1).empty()) return mg::Error{"test.seed", "the first save failed"};
    return s;
}

bool sidecar(const std::string& db, const char* suffix) { return QFileInfo::exists(QString::fromStdString(db) + suffix); }

#ifndef _WIN32
// Runs the probe program once and returns its first output line.
QString probe(const char* mode, const std::string& db) {
    QProcess p;
    p.start(QStringLiteral(MG_SONG_LOCK_PROBE), {QStringLiteral(MG_SONG_LOCK_PROBE_PROGRAM), QString::fromLatin1(mode),
                                                 QString::fromStdString(db)});
    if (!p.waitForFinished(60000)) return QStringLiteral("timeout");
    return QString::fromUtf8(p.readAllStandardOutput()).trimmed().section(QLatin1Char('\n'), 0, 0);
}

QString heldByMe() { return QStringLiteral("held %1").arg(QCoreApplication::applicationPid()); }

// Another program that has the song open for writing until told to close it.
struct Holder {
    QProcess p;
    bool start(const std::string& db) {
        p.setProcessChannelMode(QProcess::SeparateChannels);
        p.start(QStringLiteral(MG_SONG_LOCK_PROBE), {QStringLiteral(MG_SONG_LOCK_PROBE_PROGRAM), QStringLiteral("hold"),
                                                     QString::fromStdString(db)});
        if (!p.waitForStarted(10000)) return false;
        QByteArray out;
        for (int i = 0; i < 300 && !out.contains("open") && !out.contains("failed"); ++i) {
            p.waitForReadyRead(200);
            out += p.readAllStandardOutput();
        }
        return out.contains("open");
    }
    bool close() {
        p.write("\n");
        return p.waitForFinished(30000) && p.exitCode() == 0;
    }
};
#endif

int caseAc01(const QString& root) {
#ifdef _WIN32
    (void)root;
    std::printf("mg4167_song_locks ac01: OK skipped: Windows locks are not dropped by closing another handle\n");
    return 0;
#else
    // Today's order: the writer's shared lock survives a read-only open in its own program.
#ifdef __APPLE__
    bool plantedKept = false;
#endif
    {
        const std::string db = (root + "/kept.sqlite").toStdString();
        auto w = seed(db);
        CHECK_OK(w);
        CHECK(probe("lock", db) == heldByMe());  // before
        {
            SqliteOptions ro;
            ro.readOnly = true;
            auto r = SqliteWorkspaceStore::open(db, ro);
            CHECK_OK(r);
        }
        CHECK(probe("lock", db) == heldByMe());  // after
        CHECK(!save(*w.value(), 2).empty());
    }
    // The planted order (the header read with a plain handle first, as before MG-4167): the lock is gone afterwards.
    {
        const std::string db = (root + "/planted.sqlite").toStdString();
        auto w = seed(db);
        CHECK_OK(w);
        CHECK(probe("lock", db) == heldByMe());
        {
            SqliteOptions ro;
            ro.readOnly = true;
            ro.headerReadFirstForTest = true;
            auto r = SqliteWorkspaceStore::open(db, ro);
            CHECK_OK(r);
        }
#ifdef __APPLE__
        // Whether the planted order drops the lock depends on the SQLite that Qt uses: Apple's own (Homebrew's Qt, the Mac's probe of
        // 2026-12-22 19:23) keeps it, the macos-ci runner of 31 December dropped it. Either is fine; the order above is what is checked.
        const QString planted = probe("lock", db);
        plantedKept = planted == heldByMe();
        if (!plantedKept && planted != QStringLiteral("free")) {
            std::fprintf(stderr, "planted order: %s\n", qPrintable(planted));
            return 1;
        }
#else
        CHECK(probe("lock", db) == QStringLiteral("free"));  // planted fault caught
#endif
    }
#ifdef __APPLE__
    std::printf("mg4167_song_locks ac01: OK the writer's shared lock was held before and after a read-only open in its own "
                "program (1 of 1 each); in the planted order this Mac's SQLite %s it\n", plantedKept ? "kept" : "dropped");
#else
    std::printf("mg4167_song_locks ac01: OK the writer's shared lock was held before and after a read-only open in its own "
                "program (1 of 1 each); the planted order dropped it (caught)\n");
#endif
    return 0;
#endif
}

#ifndef _WIN32
// Program B has the song open; A (this program) has it open for writing and opens it read-only once; B closes; then
// A saves and program C reads the head. Returns 1 when both helper files survived and C read the save.
[[maybe_unused]] int lostSave(const QString& root, const char* name, bool planted, bool& kept) {
    const std::string db = (root + "/" + name).toStdString();
    auto w = seed(db);
    CHECK_OK(w);
    Holder b;
    CHECK(b.start(db));
    {
        SqliteOptions ro;
        ro.readOnly = true;
        ro.headerReadFirstForTest = planted;
        auto r = SqliteWorkspaceStore::open(db, ro);
        CHECK_OK(r);
    }
    CHECK(b.close());
    const bool both = sidecar(db, "-wal") && sidecar(db, "-shm");
    const std::string head = save(*w.value(), 7);
    const QString seen = probe("head", db);
    kept = both && !head.empty() && seen == QStringLiteral("head %1").arg(QString::fromStdString(head));
    std::printf("  %s: helper files kept %s, save %s, third program read: %s\n", planted ? "planted" : "today",
                both ? "yes" : "no", head.empty() ? "failed" : "ok", seen.toUtf8().constData());
    return 0;
}
#endif

int caseAc01Save(const QString& root) {
#if !defined(__linux__)
    (void)root;
    std::printf("mg4167_song_locks ac01_save: OK skipped: only Linux removes the helper files at the other program's close "
                "(Windows does not drop locks that way; macOS keeps the helper files)\n");
    return 0;
#else
    bool kept = false;
    CHECK(lostSave(root, "save.sqlite", false, kept) == 0);
    CHECK(kept);
    bool plantedKept = true;
    CHECK(lostSave(root, "save-planted.sqlite", true, plantedKept) == 0);
    CHECK(!plantedKept);  // planted fault caught
    std::printf("mg4167_song_locks ac01_save: OK both helper files kept after the other program closed (2 of 2) and a third "
                "program read the next save (1 of 1); the planted order lost it (caught)\n");
    return 0;
#endif
}

int caseAc02(const QString& root) {
    const std::string db = (root + "/list.sqlite").toStdString();
    CHECK(!songOpenInThisProcess(db));  // missing file
    {
        auto a = seed(db);
        CHECK_OK(a);
        CHECK(songOpenInThisProcess(db));
        CHECK(songOpenInThisProcess((root + "/./list.sqlite").toStdString()));
        const QString cwd = QDir::currentPath();
        CHECK(QDir::setCurrent(root));
        const bool relative = songOpenInThisProcess("list.sqlite");
        CHECK(QDir::setCurrent(cwd));
        CHECK(relative);
        auto b = SqliteWorkspaceStore::open(db, SqliteOptions{});
        CHECK_OK(b);
        a.value().reset();
        CHECK(songOpenInThisProcess(db));  // b still has it
        b.value().reset();
        CHECK(!songOpenInThisProcess(db));
    }
    {
        auto c = SqliteWorkspaceStore::open(db, SqliteOptions{});
        CHECK_OK(c);
        CHECK(songOpenInThisProcess(db));
        auto cc = c.value()->closeCompacted();
        CHECK_OK(cc);
        CHECK(!songOpenInThisProcess(db));
    }
    // A write-ahead song nobody has open and without helper files: the MG-2784 fallback still opens it, and the
    // unchangeable view is not counted (it holds no locks).
    const std::string wal = (root + "/fallback.sqlite").toStdString();
    {
        auto s = seed(wal);
        CHECK_OK(s);
    }
    QFile::remove(QString::fromStdString(wal) + "-wal");
    QFile::remove(QString::fromStdString(wal) + "-shm");
    CHECK(!sidecar(wal, "-wal") && !sidecar(wal, "-shm"));
    {
        SqliteOptions ro;
        ro.readOnly = true;
        ro.simulateMissingSidecarFailureForTest = true;
        auto r = SqliteWorkspaceStore::open(wal, ro);
        CHECK_OK(r);
        auto d = r.value()->diagnostics();
        CHECK_OK(d);
        CHECK(d.value().readOnlyFallback);
        CHECK(!songOpenInThisProcess(wal));
    }
    // The same song open here for writing, its helper files gone by name (a stand-in for the moment after a writer's
    // open and before its first read): a failed read-only open keeps its first error and never reaches the fallback.
    {
        auto w = SqliteWorkspaceStore::open(wal, SqliteOptions{});
        CHECK_OK(w);
        QFile::remove(QString::fromStdString(wal) + "-wal");
        QFile::remove(QString::fromStdString(wal) + "-shm");
        if (sidecar(wal, "-wal") || sidecar(wal, "-shm")) {
            std::printf("  (the helper files cannot be removed while open here, so this step is shown by name only)\n");
        } else {
            int checks = 0;
            SqliteOptions ro;
            ro.readOnly = true;
            ro.simulateMissingSidecarFailureForTest = true;
            ro.beforeReadOnlyFallbackCheckForTest = [&checks] { ++checks; };
            auto r = SqliteWorkspaceStore::open(wal, ro);
            CHECK(!r.ok());
            CHECK(r.error().code == "ws.store.open");
            CHECK(checks == 0);
        }
    }
    std::printf("mg4167_song_locks ac02: OK the open-songs list follows every open and close (other spellings, two stores, "
                "close compaction, unchangeable view not counted); the fallback still opens a song nobody has open; a "
                "failed read-only open of a song open here keeps its first error\n");
    return 0;
}

int caseAc03(const QString& root) {
    // Source check: the SQLite header signature is looked for in src/ only in the guarded check.
    int hits = 0;
    QString where;
    QDirIterator it(QStringLiteral(MG_SOURCE_ROOT "/src"), {QStringLiteral("*.cpp"), QStringLiteral("*.h")}, QDir::Files,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString file = it.next();
        QFile f(file);
        if (!f.open(QIODevice::ReadOnly)) continue;
        const QByteArray text = f.readAll();
        const int n = static_cast<int>(text.count(QByteArrayLiteral("SQLite format 3")));
        if (n > 0) {
            hits += n;
            where = file;
            const qsizetype at = text.indexOf(QByteArrayLiteral("SQLite format 3"));
            const qsizetype fn = text.lastIndexOf(QByteArrayLiteral("\nbool "), at);
            CHECK(fn >= 0 && text.mid(fn, 20).startsWith(QByteArrayLiteral("\nbool walHeader(")));
        }
    }
    CHECK(hits == 1);
    CHECK(where.endsWith(QStringLiteral("src/workspace_qt/sqlite_store.cpp")));
    // The close compaction removes the left-over index while it holds the song to itself: a writer opening at that
    // moment is refused, and afterwards the song opens and saves normally.
    const std::string db = (root + "/compact.sqlite").toStdString();
    {
        auto s = seed(db);
        CHECK_OK(s);
    }
    int inside = 0, refused = 0;
    {
        SqliteOptions o;
        o.closeCompactionRemovalForTest = [&] {
            ++inside;
            SqliteOptions other;
            other.busyTimeoutMs = 0;
            auto w = SqliteWorkspaceStore::open(db, other);
            if (!w.ok()) ++refused;
        };
        auto s = SqliteWorkspaceStore::open(db, o);
        CHECK_OK(s);
        auto cc = s.value()->closeCompacted();
        CHECK_OK(cc);
        CHECK(cc.value().outcome == CloseCompactionOutcome::Done);
        CHECK(cc.value().sidecarsRemoved);
    }
    CHECK(inside == 1);
    CHECK(refused == 1);
    CHECK(!sidecar(db, "-wal") && !sidecar(db, "-shm"));
    {
        auto s = SqliteWorkspaceStore::open(db, SqliteOptions{});
        CHECK_OK(s);
        CHECK(!save(*s.value(), 3).empty());
    }
    std::printf("mg4167_song_locks ac03: OK the header signature is looked for only in the guarded check (1 place); the "
                "close compaction removed the index under the exclusive lock (a writer opening then was refused, 1 of 1) "
                "and the song saves normally afterwards\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg4167_song_locks, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc != 2) {
        std::fprintf(stderr, "usage: mg4167_song_locks ac01|ac01_save|ac02|ac03\n");
        return 2;
    }
    QTemporaryDir dir;
    if (!dir.isValid()) return 1;
    const std::string c = argv[1];
    if (c == "ac01") return caseAc01(dir.path());
    if (c == "ac01_save") return caseAc01Save(dir.path());
    if (c == "ac02") return caseAc02(dir.path());
    if (c == "ac03") return caseAc03(dir.path());
    std::fprintf(stderr, "unknown case %s\n", c.c_str());
    return 2;
}
