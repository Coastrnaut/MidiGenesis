// MG-2784 (extends MG-344): the explicit close compaction and the read-only fallback, on real SQLite workspace files.
// ac01: with a second connection open the close compaction is deferred and changes nothing (the file still says
//       write-ahead, counts unchanged, the other connection reads the head); alone it folds the journal and leaves
//       write-ahead logging (file header says rollback journal, no helper files), with the head, versions, checkpoints,
//       events and integrity unchanged; a writable reopen returns to write-ahead logging; read-only and in-transaction
//       requests change nothing; every sentence is plain (no path).
// ac02: after a close compaction a read-only open needs no helper files (none created) and reads the same head and
//       music; a read-only open of a write-ahead song whose helper-file failure is simulated falls back to an
//       unchangeable read-only open (plain notice, same head and music, writes refused, file bytes unchanged); a
//       writable open never falls back.
// ac03: ws.store.permission (Apple's SQLite) falls back too; an unreadable file keeps its permission fault; a writer
//       holding the song, or opening it between the failed open and the retry, keeps the first error (no retry); a
//       song file whose size or last write time changed during the unchangeable read keeps the first error too.
// Contract: specs/2784-mg-2784-extends-mg-344-checkpoint-compaction/contracts/close-compaction.md. Offline; test-time only.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QDateTime>
#include <QProcess>
#include <QTimeZone>
#include <QTemporaryDir>

#include <cstdio>
#include <memory>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

#include "midigenesis/workspace/disk_fault.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_OK(r) do { if (!(r).ok()) { std::fprintf(stderr, "CHECK failed: %s.ok(): %s %s (%s:%d)\n", #r, (r).error().code.c_str(), (r).error().message.c_str(), __FILE__, __LINE__); return 1; } } while (0)

namespace {

mg::Composition score(int offset) {
    mg::Composition c;
    c.title = "Compaction";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 200; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 120;
        n.duration = 120;
        n.pitch = 40 + (i * 5 + offset) % 50;
        n.velocity = 50 + (i + offset) % 70;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

std::string canon(const mg::Composition& c) { return mg::toJson(c).dump(); }

struct Counts {
    std::string head, music, checkpoint;
    std::size_t versions = 0, events = 0, problems = 999;
    bool operator==(const Counts&) const = default;
};

Counts counts(SqliteWorkspaceStore& store) {
    Counts k;
    auto svc = WorkspaceService::open(store);
    if (!svc.ok()) return k;
    auto snap = svc.value().snapshot("main");
    if (snap.ok()) {
        k.head = snap.value().revision.id.str();
        k.music = canon(snap.value().envelope.score);
    }
    auto h = svc.value().history("main", kMaxHistoryLimit);
    if (h.ok()) k.versions = h.value().size();
    {
        auto r = store.read();
        if (r.ok()) {
            auto ev = r.value()->events(1000000);
            if (ev.ok()) k.events = ev.value().size();
        }
    }
    auto cp = svc.value().latestCheckpoint("main");
    if (cp.ok() && cp.value()) k.checkpoint = cp.value()->record.id.str() + "@" + cp.value()->record.revision.str();
    auto p = store.integrityProblems();
    k.problems = p.ok() ? p.value().size() : 999;
    return k;
}

Counts countsAt(const std::string& db) {
    SqliteOptions o;
    o.readOnly = true;
    auto s = SqliteWorkspaceStore::open(db, o);
    if (!s.ok()) return {};
    return counts(*s.value());
}

// Journal mode recorded in the file header: 2 = write-ahead, 1 = rollback journal (bytes 18 and 19).
int headerMode(const std::string& db) {
    QFile f(QString::fromStdString(db));
    if (!f.open(QIODevice::ReadOnly)) return -1;
    const QByteArray h = f.read(100);
    if (h.size() < 20 || h[18] != h[19]) return -1;
    return h[18];
}

bool sidecar(const std::string& db, const char* suffix) { return QFileInfo::exists(QString::fromStdString(db) + suffix); }

QByteArray sha(const std::string& db) {
    QFile f(QString::fromStdString(db));
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256);
}

// A song with several versions and checkpoints; the store stays open so its journal holds pages.
mg::Result<std::unique_ptr<SqliteWorkspaceStore>> seed(const std::string& db) {
    auto s = SqliteWorkspaceStore::open(db, SqliteOptions{});
    if (!s.ok()) return s.error();
    auto svc = WorkspaceService::create(*s.value(), "song");
    if (!svc.ok()) return svc.error();
    for (int k = 0; k < 4; ++k) {
        auto snap = svc.value().snapshot("main");
        if (!snap.ok()) return snap.error();
        auto env = applyManualEdit(snap.value().envelope, score(k), "edit");
        if (!env.ok()) return env.error();
        ChangeRequest r;
        r.branch = "main";
        r.baseToken = snap.value().token.str();
        r.proposed = std::move(env).take();
        r.reason = "edit";
        auto c = svc.value().commit(r, Actor::user());
        if (!c.ok()) return c.error();
        auto cp = svc.value().checkpoint("main", CheckpointReason::Manual, std::string("{\"schema\":\"mg.studio.drafts/1\",\"drafts\":{}}"),
                                         Actor::user());
        if (!cp.ok()) return cp.error();
    }
    return s;
}

int caseAc01(const QString& root) {
    const std::string db = (root + "/song.sqlite").toStdString();
    auto s = seed(db);
    CHECK_OK(s);
    const Counts before = counts(*s.value());
    CHECK(before.versions >= 5 && !before.checkpoint.empty() && before.events >= 8 && before.problems == 0);
    CHECK(headerMode(db) == 2);
    CHECK(sidecar(db, "-wal") && sidecar(db, "-shm"));
    auto js = s.value()->journalStatus();
    CHECK_OK(js);
    CHECK(js.value().walBytes > 0);

    // Inside a transaction: refused, nothing changed, the store stays usable.
    {
        auto r = s.value()->read();
        CHECK_OK(r);
        auto busy = s.value()->closeCompacted();
        CHECK(!busy.ok() && busy.error().code == "ws.store.busy");
    }
    // A second connection is open: deferred, nothing changed.
    {
        SqliteOptions ro;
        ro.readOnly = true;
        auto other = SqliteWorkspaceStore::open(db, ro);
        CHECK_OK(other);
        auto c = s.value()->closeCompacted();
        CHECK_OK(c);
        CHECK(c.value().outcome == CloseCompactionOutcome::Deferred);
        CHECK(!c.value().sidecarsRemoved);
        CHECK(!containsRawPath(c.value().message) && !c.value().message.empty());
        CHECK(headerMode(db) == 2);
        CHECK(counts(*other.value()) == before);  // the other connection still reads the same song
        // The compacting store is closed after any non-error return.
        auto after = s.value()->journalStatus();
        CHECK(!after.ok() && after.error().code == "ws.store.closed");
    }
    s.value().reset();
    CHECK(countsAt(db) == before);

    // Alone: done. The journal is folded in and the song leaves write-ahead logging.
    auto again = SqliteWorkspaceStore::open(db, SqliteOptions{});
    CHECK_OK(again);
    CHECK(headerMode(db) == 2);
    auto done = again.value()->closeCompacted();
    CHECK_OK(done);
    CHECK(done.value().outcome == CloseCompactionOutcome::Done);
    CHECK(done.value().sidecarsRemoved);
    CHECK(!sidecar(db, "-wal") && !sidecar(db, "-shm"));
    CHECK(headerMode(db) == 1);  // a later read-only opener needs no helper files on any platform
    CHECK(!containsRawPath(done.value().message));
    again.value().reset();
    CHECK(countsAt(db) == before);  // no version, checkpoint or event lost or changed
    CHECK(!sidecar(db, "-wal") && !sidecar(db, "-shm"));

    // A second compaction on a rollback-journal song: done, nothing to remove.
    {
        auto w = SqliteWorkspaceStore::open(db, SqliteOptions{});
        CHECK_OK(w);
        CHECK(headerMode(db) == 2);  // every writable open turns write-ahead logging back on
        CHECK(counts(*w.value()) == before);
        auto c2 = w.value()->closeCompacted();
        CHECK_OK(c2);
        CHECK(c2.value().outcome == CloseCompactionOutcome::Done && c2.value().sidecarsRemoved);
    }
    // Read-only store: not applicable, nothing written.
    {
        const QByteArray bytes = sha(db);
        SqliteOptions ro;
        ro.readOnly = true;
        auto r = SqliteWorkspaceStore::open(db, ro);
        CHECK_OK(r);
        auto na = r.value()->closeCompacted();
        CHECK_OK(na);
        CHECK(na.value().outcome == CloseCompactionOutcome::NotApplicable);
        CHECK(!containsRawPath(na.value().message));
        CHECK(sha(db) == bytes);
    }
    CHECK(closeCompactionOutcomeName(CloseCompactionOutcome::Done) == "done");
    CHECK(closeCompactionOutcomeName(CloseCompactionOutcome::Deferred) == "deferred");
    CHECK(closeCompactionOutcomeName(CloseCompactionOutcome::NotApplicable) == "not_applicable");
    std::printf("mg2784_close_compaction ac01: OK deferred with a second connection (nothing changed); alone folded %lld "
                "journal bytes, left write-ahead logging and removed both helper files; %zu versions, the latest checkpoint "
                "and %zu events unchanged; busy and read-only requests changed nothing\n",
                static_cast<long long>(done.value().journalBytesBefore), before.versions, before.events);
    return 0;
}

int caseAc02(const QString& root) {
    // After a close compaction: a read-only open needs no helper files.
    const std::string db = (root + "/song.sqlite").toStdString();
    Counts before;
    {
        auto s = seed(db);
        CHECK_OK(s);
        before = counts(*s.value());
        auto c = s.value()->closeCompacted();
        CHECK_OK(c);
        CHECK(c.value().outcome == CloseCompactionOutcome::Done);
    }
    CHECK(!sidecar(db, "-wal") && !sidecar(db, "-shm"));
    {
        const QByteArray bytes = sha(db);
        SqliteOptions ro;
        ro.readOnly = true;
        auto r = SqliteWorkspaceStore::open(db, ro);
        CHECK_OK(r);
        CHECK(counts(*r.value()) == before);
        auto d = r.value()->diagnostics();
        CHECK_OK(d);
        CHECK(!d.value().readOnlyFallback);
        CHECK(!sidecar(db, "-wal") && !sidecar(db, "-shm"));  // none created
        auto w = r.value()->write();
        CHECK(!w.ok() && w.error().code == "ws.store.read_only");
        r.value().reset();
        CHECK(sha(db) == bytes);
    }

    // A write-ahead song whose helper files are gone (closed normally); the platform failure is simulated.
    const std::string wal = (root + "/wal.sqlite").toStdString();
    Counts walBefore;
    {
        auto s = seed(wal);
        CHECK_OK(s);
        walBefore = counts(*s.value());
    }  // ordinary close: the engine used on Windows removes the helper files; the header still says write-ahead
    // Apple's system SQLite (Qt's driver on macOS) keeps them after the last close, already folded in; this case needs
    // them gone, so remove what such an engine left (the counts below still prove nothing was lost).
    QFile::remove(QString::fromStdString(wal + "-wal"));
    QFile::remove(QString::fromStdString(wal + "-shm"));
    CHECK(headerMode(wal) == 2);
    CHECK(!sidecar(wal, "-wal") && !sidecar(wal, "-shm"));
    const QByteArray walBytes = sha(wal);
    {
        SqliteOptions ro;
        ro.readOnly = true;
        ro.simulateMissingSidecarFailureForTest = true;
        auto r = SqliteWorkspaceStore::open(wal, ro);
        CHECK_OK(r);  // through the fallback
        auto d = r.value()->diagnostics();
        CHECK_OK(d);
        CHECK(d.value().readOnlyFallback);
        CHECK(!d.value().fallbackNotice.empty() && !containsRawPath(d.value().fallbackNotice));
        CHECK(r.value()->readOnly());
        CHECK(counts(*r.value()) == walBefore);
        auto w = r.value()->write();
        CHECK(!w.ok() && w.error().code == "ws.store.read_only");
        auto cc = r.value()->closeCompacted();
        CHECK_OK(cc);
        CHECK(cc.value().outcome == CloseCompactionOutcome::NotApplicable);
    }
    CHECK(sha(wal) == walBytes);  // nothing written
    CHECK(!sidecar(wal, "-wal") && !sidecar(wal, "-shm"));
    // A writable open never falls back (the simulation is for read-only opens only).
    {
        SqliteOptions o;
        o.simulateMissingSidecarFailureForTest = true;
        auto w = SqliteWorkspaceStore::open(wal, o);
        CHECK_OK(w);
        CHECK(!w.value()->readOnly());
        auto d = w.value()->diagnostics();
        CHECK_OK(d);
        CHECK(!d.value().readOnlyFallback);
    }
    std::printf("mg2784_close_compaction ac02: OK read-only open after compaction needed no helper files; simulated "
                "helper-file failure fell back to an unchangeable read-only open (plain notice, same head, writes refused, "
                "file bytes unchanged); writable open never fell back\n");
    return 0;
}

// ac03 (the macOS report of 2026-12-22): Apple's SQLite reports a write-ahead song without helper files as
// ws.store.permission. The fallback takes that code too, and stays away from every case where a writer may be active.
// (1) simulated ws.store.permission without helper files: falls back, the retry runs once, same counts;
// (2) a file that cannot be read at all: the permission fault is returned and the retry never runs;
// (3) another process holds the song for writing (its helper files exist): the first error is returned, no retry;
// (4) that process opens the song between the failed open and the retry: the helper files are seen again, the first
//     error is returned, no retry.
struct Holder {
    QProcess p;
    bool start(const std::string& db) {
        p.setProcessChannelMode(QProcess::SeparateChannels);
        p.start(QStringLiteral(MG_LOCK_HOLDER), {QStringLiteral(MG_LOCK_HOLDER_PROGRAM), QString::fromStdString(db)});
        if (!p.waitForStarted(10000)) return false;
        QByteArray out;
        for (int i = 0; i < 100 && !out.contains("locked"); ++i) {
            p.waitForReadyRead(200);
            out += p.readAllStandardOutput();
        }
        return out.contains("locked");
    }
    bool stop() {
        p.write("\n");
        return p.waitForFinished(10000) && p.exitCode() == 0;
    }
};

int caseAc03(const QString& root) {
    const std::string wal = (root + "/perm.sqlite").toStdString();
    const QString q = QString::fromStdString(wal);
    Counts walBefore;
    {
        auto s = seed(wal);
        CHECK_OK(s);
        walBefore = counts(*s.value());
    }
    QFile::remove(q + "-wal");
    QFile::remove(q + "-shm");
    CHECK(headerMode(wal) == 2);
    CHECK(!sidecar(wal, "-wal") && !sidecar(wal, "-shm"));
    auto readOnly = [](int& checks, int& retries) {
        SqliteOptions ro;
        ro.readOnly = true;
        ro.simulatedReadOnlyOpenFailureForTest = "ws.store.permission";
        ro.beforeReadOnlyFallbackCheckForTest = [&checks] { ++checks; };
        ro.readOnlyFallbackStartsForTest = [&retries] { ++retries; };
        return ro;
    };
    {  // (1)
        int checks = 0, retries = 0;
        auto r = SqliteWorkspaceStore::open(wal, readOnly(checks, retries));
        CHECK_OK(r);
        auto d = r.value()->diagnostics();
        CHECK_OK(d);
        CHECK(d.value().readOnlyFallback && checks == 1 && retries == 1);
        CHECK(counts(*r.value()) == walBefore);
    }
    {  // (2) the real open, on a file nobody may read
        SqliteOptions ro;
        ro.readOnly = true;
        int retries = 0;
        ro.readOnlyFallbackStartsForTest = [&retries] { ++retries; };
#ifdef _WIN32
        HANDLE h = CreateFileW(reinterpret_cast<const wchar_t*>(q.utf16()), GENERIC_READ, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        CHECK(h != INVALID_HANDLE_VALUE);  // no sharing: every other open of the file is refused
        const bool unreadable = true;
#else
        const QFileDevice::Permissions was = QFile::permissions(q);
        CHECK(QFile::setPermissions(q, QFileDevice::Permissions{}));
        QFile probe(q);
        const bool unreadable = !probe.open(QIODevice::ReadOnly);  // false when the tests run with root rights
#endif
        auto r = SqliteWorkspaceStore::open(wal, ro);
#ifdef _WIN32
        CloseHandle(h);
#else
        QFile::setPermissions(q, was);
#endif
        if (unreadable) {
            CHECK(!r.ok());
            std::printf("unreadable file: %s\n", r.error().code.c_str());
            CHECK(r.error().code == "ws.store.permission");
            CHECK(retries == 0);
        } else {
            std::printf("unreadable file: skipped (this account reads every file)\n");
        }
    }
    {  // (3)
        Holder writer;
        CHECK(writer.start(wal));
        const bool helpers = sidecar(wal, "-wal") || sidecar(wal, "-shm");
        int checks = 0, retries = 0;
        auto r = SqliteWorkspaceStore::open(wal, readOnly(checks, retries));
        CHECK(writer.stop());
        CHECK(helpers);
        CHECK(!r.ok() && r.error().code == "ws.store.permission");
        CHECK(checks == 0 && retries == 0);  // the helper files were there: no retry was considered
    }
    QFile::remove(q + "-wal");
    QFile::remove(q + "-shm");
    CHECK(!sidecar(wal, "-wal") && !sidecar(wal, "-shm"));
    {  // (4)
        Holder writer;
        bool started = false;
        int retries = 0;
        SqliteOptions ro;
        ro.readOnly = true;
        ro.simulatedReadOnlyOpenFailureForTest = "ws.store.permission";
        ro.beforeReadOnlyFallbackCheckForTest = [&] { started = writer.start(wal); };
        ro.readOnlyFallbackStartsForTest = [&retries] { ++retries; };
        auto r = SqliteWorkspaceStore::open(wal, ro);
        CHECK(started);
        CHECK(writer.stop());
        CHECK(!r.ok() && r.error().code == "ws.store.permission");
        CHECK(retries == 0);
    }
    QFile::remove(q + "-wal");
    QFile::remove(q + "-shm");
    {  // (5) the song file changes during the unchangeable read (a writer that opened, wrote and closed meanwhile)
        int checks = 0, retries = 0, touched = 0;
        SqliteOptions ro = readOnly(checks, retries);
        ro.readOnlyFallbackReadDoneForTest = [&] {
            QFile f(q);
            if (!f.open(QIODevice::ReadWrite)) return;
            const QDateTime was = QFileInfo(q).lastModified(QTimeZone::UTC);
            if (f.setFileTime(was.addSecs(5), QFileDevice::FileModificationTime)) ++touched;
        };
        auto r = SqliteWorkspaceStore::open(wal, ro);
        CHECK(touched == 1);
        CHECK(checks == 1 && retries == 1);  // the retry ran, then the changed last write time was seen
        CHECK(!r.ok() && r.error().code == "ws.store.permission");
    }
    CHECK(countsAt(wal) == walBefore);
    std::printf("mg2784_close_compaction ac03: OK ws.store.permission without helper files fell back; an unreadable file "
                "kept its permission fault; a writer holding the song, one that opened it before the retry, and a file "
                "changed during the unchangeable read all kept the first error\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2784_close_compaction, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc < 2) {
        std::fprintf(stderr, "usage: mg2784_close_compaction ac01|ac02|ac03\n");
        return 2;
    }
    QTemporaryDir dir;
    if (!dir.isValid()) return 1;
    const std::string c = argv[1];
    if (c == "ac01") return caseAc01(dir.path());
    if (c == "ac02") return caseAc02(dir.path());
    if (c == "ac03") return caseAc03(dir.path());
    std::fprintf(stderr, "unknown case %s\n", c.c_str());
    return 2;
}
