// MG-563: disk full and access failure during autosave, on real SQLite song files through the studio's save path
// (DocumentBridge + MG-342 EditAutosave + MG-337 SaveTracker + MG-343 CheckpointScheduler). After every injected fault
// an independent read-only connection (the oracle) reads the file; invariant I1: the save badge is "saved" only when the
// file's current version is the badge's version and holds the shown music; invariant I2: a failed badge offers retry
// and a classified, path-free message and action.
// Faults and how they are produced:
//   injection matrix   SIMULATED  the adapter's test statement hook reports ws.store.{disk_full,io,permission,busy}
//                                 before or after every statement of one autosave transaction (COMMIT included)
//   quota / disk full  REAL       the engine's page limit (max_page_count) a few pages above the file's size; the engine
//                                 itself reports "database or disk is full" (no real disk is filled)
//   locked             REAL       a separate process (fault_lock_holder) holds BEGIN IMMEDIATE on the file
//   permission         REAL       read-only attribute; explicit Windows deny ACEs for the current user on the file
//                                 (write) and on its folder (create files: the journal cannot be created), always undone;
//                                 POSIX (chore C47a): mode 0444 on the file and 0555 on the folder, restored afterwards,
//                                 skipped when running as root (root ignores mode bits)
//   checkpoint faults  SIMULATED  the statement hook during periodic draft checkpoints
// No studio window is opened; the badge is the Qt-free SaveBadge the studio displays.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <map>
#include <memory>
#include <optional>
#include <filesystem>
#include <string>
#include <system_error>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <aclapi.h>
#else
#include <unistd.h>
#endif

#include "midigenesis/core/project.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/autosave.h"
#include "midigenesis/workspace/checkpoint_scheduler.h"
#include "midigenesis/workspace/disk_fault.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {

mg::Composition score(int offset, int notes) {
    mg::Composition c;
    c.title = "Faults";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < notes; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 120;
        n.duration = 120;
        n.pitch = 36 + (i * 7 + offset) % 60;
        n.velocity = 40 + (i + offset) % 80;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

std::string canon(const mg::Composition& c) { return mg::toJson(c).dump(); }

struct Oracle {
    bool opened = false;
    std::string token, revision, music;
    std::size_t versions = 0, events = 0, problems = 0;
    // Why a read did not happen: the failing step, the error code and message, and the journal helper files present.
    std::string error;
    bool sameHistory(const Oracle& o) const { return token == o.token && versions == o.versions && events == o.events; }
};

// Independent reader: a fresh read-only connection.
Oracle oracle(const std::string& db) {
    Oracle s;
    SqliteOptions o;
    o.readOnly = true;
    const QString q = QString::fromStdString(db);
    const std::string sidecars = std::string(" [-wal ") + (QFileInfo::exists(q + QStringLiteral("-wal")) ? "present" : "absent") +
                                 ", -shm " + (QFileInfo::exists(q + QStringLiteral("-shm")) ? "present" : "absent") + "]";
    auto note = [&](const char* step, const mg::Error& e) {
        if (!s.error.empty()) s.error += "; ";
        s.error += std::string(step) + ": " + e.code + " " + e.message + sidecars;
    };
    auto store = SqliteWorkspaceStore::open(db, o);
    if (!store.ok()) {
        note("open", store.error());
        return s;
    }
    auto svc = WorkspaceService::open(*store.value());
    if (!svc.ok()) {
        note("service", svc.error());
        return s;
    }
    s.opened = true;
    auto snap = svc.value().snapshot("main");
    if (snap.ok()) {
        s.token = snap.value().token.str();
        s.revision = snap.value().revision.id.str();
        s.music = canon(snap.value().envelope.score);
    } else {
        note("snapshot", snap.error());
    }
    auto h = svc.value().history("main", kMaxHistoryLimit);
    if (h.ok()) s.versions = h.value().size();
    else note("history", h.error());
    auto rd = store.value()->read();
    if (rd.ok()) {
        auto ev = rd.value()->events(1000000);
        if (ev.ok()) s.events = ev.value().size();
        else note("events", ev.error());
    } else {
        note("read", rd.error());
    }
    if (auto d = store.value()->diagnostics(); d.ok() && d.value().readOnlyFallback) {
        if (!s.error.empty()) s.error += "; ";
        s.error += "opened by the read-only fallback (immutable)" + sidecars;
    }
    auto p = store.value()->integrityProblems();
    s.problems = p.ok() ? p.value().size() : 999;
    return s;
}

struct Song {
    std::unique_ptr<SqliteWorkspaceStore> store;
    std::optional<WorkspaceService> svc;
    std::optional<DocumentBridge> bridge;
    SaveTracker tracker;
    std::optional<EditAutosave> autosave;
    std::string openError;
    bool open(const std::string& db, SqliteOptions o = {}) {
        auto s = SqliteWorkspaceStore::open(db, o);
        if (!s.ok()) {
            openError = s.error().code;
            return false;
        }
        store = std::move(s).take();
        auto v = WorkspaceService::open(*store);
        if (!v.ok()) v = WorkspaceService::create(*store, "song");
        if (!v.ok()) {
            openError = v.error().code;
            return false;
        }
        svc.emplace(std::move(v).take());
        auto b = DocumentBridge::attach(*svc);
        if (!b.ok()) return false;
        bridge.emplace(std::move(b).take());
        auto a = EditAutosave::create(*bridge, tracker, AutosaveOptions{0, 0});
        if (!a.ok()) return false;
        autosave.emplace(std::move(a).take());
        return true;
    }
    void close() {
        autosave.reset();
        bridge.reset();
        svc.reset();
        store.reset();
    }
};

bool hasPath(const std::string& s) { return s.find(":\\") != std::string::npos || s.find(":/") != std::string::npos || s.find('\\') != std::string::npos; }

struct Counts {
    int checks = 0, saved = 0, failed = 0, falseSaved = 0, confirmed = 0;
};

// I1 and I2; returns false (and counts a false "saved") on any violation.
bool invariant(Song& s, const std::string& db, Counts& n, QString* why) {
    ++n.checks;
    const SaveView v = s.tracker.view();
    const SaveBadge b = saveBadge(v);
    const Oracle o = oracle(db);
    if (b.state == BadgeState::Saved) {
        ++n.saved;
        if (!v.token || v.token->str() != o.token || o.music != canon(s.autosave->working())) {
            ++n.falseSaved;
            *why = QStringLiteral("false saved: badge %1 file %2 (oracle: %3)")
                       .arg(QString::fromStdString(v.token ? v.token->str() : "-"), QString::fromStdString(o.token),
                            QString::fromStdString(o.error.empty() ? std::string("read ok") : o.error));
            return false;
        }
    }
    if (b.state == BadgeState::Failed) {
        ++n.failed;
        if (!b.retryOffered || !v.error) {
            *why = QStringLiteral("failed without retry offer");
            return false;
        }
        const DiskFault f = classifyStoreFailure(*v.error);
        if (f.message.empty() || f.action.empty() || hasPath(f.message) || hasPath(f.action) || hasPath(b.text)) {
            *why = QStringLiteral("unclassified or path in message: %1").arg(QString::fromStdString(b.text));
            return false;
        }
        if (s.tracker.criticalPersistenceAvailable()) {
            *why = QStringLiteral("paid work not paused");
            return false;
        }
    }
    return true;
}

// A prepared song file (64-note seed stored, closed).
std::string prepare(QTemporaryDir& dir, const QString& name) {
    const std::string db = dir.filePath(name).toStdString();
    Song s;
    if (!s.open(db)) return {};
    (void)s.autosave->completed(score(0, 64), "seed", 0);
    s.close();
    return db;
}

std::string copyOf(QTemporaryDir& dir, const std::string& templ, const QString& name) {
    const QString target = dir.filePath(name);
    if (!QFile::copy(QString::fromStdString(templ), target)) return {};
    QFile::setPermissions(target, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ReadUser | QFileDevice::WriteUser);
    return target.toStdString();
}

// What a permission case takes away (test temp folder only).
enum class Deny { FileWrite, FolderCreate };

#if defined(_WIN32)
// ---- Windows access control ----
std::wstring wide(const QString& s) { return QDir::toNativeSeparators(s).toStdWString(); }

class DenyAce {
public:
    DenyAce(const QString& path, Deny what)
        : DenyAce(path, what == Deny::FileWrite ? DWORD(FILE_WRITE_DATA | FILE_APPEND_DATA) : DWORD(FILE_ADD_FILE)) {}
    // Adds an explicit deny ACE for the current user with `rights` on `path`; the destructor restores the original DACL.
    DenyAce(const QString& path, DWORD rights) : path_(wide(path)) {
        PACL old = nullptr;
        if (GetNamedSecurityInfoW(path_.c_str(), SE_FILE_OBJECT, DACL_SECURITY_INFORMATION, nullptr, nullptr, &old, nullptr, &sd_) != ERROR_SUCCESS)
            return;
        old_ = old;
        HANDLE token = nullptr;
        if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) return;
        DWORD len = 0;
        GetTokenInformation(token, TokenUser, nullptr, 0, &len);
        user_.resize(len);
        const bool got = GetTokenInformation(token, TokenUser, user_.data(), len, &len) != 0;
        CloseHandle(token);
        if (!got) return;
        EXPLICIT_ACCESSW ea{};
        ea.grfAccessPermissions = rights;
        ea.grfAccessMode = DENY_ACCESS;
        ea.grfInheritance = NO_INHERITANCE;
        ea.Trustee.TrusteeForm = TRUSTEE_IS_SID;
        ea.Trustee.TrusteeType = TRUSTEE_IS_USER;
        ea.Trustee.ptstrName = static_cast<LPWSTR>(reinterpret_cast<TOKEN_USER*>(user_.data())->User.Sid);
        PACL next = nullptr;
        if (SetEntriesInAclW(1, &ea, old_, &next) != ERROR_SUCCESS) return;
        applied_ = SetNamedSecurityInfoW(const_cast<LPWSTR>(path_.c_str()), SE_FILE_OBJECT, DACL_SECURITY_INFORMATION, nullptr, nullptr,
                                         next, nullptr) == ERROR_SUCCESS;
        LocalFree(next);
    }
    ~DenyAce() { restore(); }
    bool applied() const { return applied_; }
    void restore() {
        if (applied_)
            SetNamedSecurityInfoW(const_cast<LPWSTR>(path_.c_str()), SE_FILE_OBJECT, DACL_SECURITY_INFORMATION, nullptr, nullptr, old_,
                                  nullptr);
        applied_ = false;
        if (sd_) LocalFree(sd_);
        sd_ = nullptr;
    }

private:
    std::wstring path_;
    PSECURITY_DESCRIPTOR sd_ = nullptr;
    PACL old_ = nullptr;
    std::vector<unsigned char> user_;
    bool applied_ = false;
};
bool modeBitsBindThisUser() { return true; }
#else
// ---- POSIX mode bits (chore C47a): the file loses its write bits, the folder its write bits (no new journal) ----
class DenyAce {
public:
    DenyAce(const QString& path, Deny what) : path_(path.toStdString()) {
        namespace fs = std::filesystem;
        std::error_code ec;
        const fs::file_status st = fs::status(path_, ec);
        if (ec) return;
        old_ = st.permissions();
        const fs::perms next = what == Deny::FileWrite
                                   ? (fs::perms::owner_read | fs::perms::group_read | fs::perms::others_read)
                                   : (fs::perms::owner_read | fs::perms::owner_exec | fs::perms::group_read | fs::perms::group_exec |
                                      fs::perms::others_read | fs::perms::others_exec);
        fs::permissions(path_, next, fs::perm_options::replace, ec);
        applied_ = !ec;
    }
    ~DenyAce() { restore(); }
    bool applied() const { return applied_; }
    void restore() {
        if (applied_) {
            std::error_code ec;
            std::filesystem::permissions(path_, old_, std::filesystem::perm_options::replace, ec);
        }
        applied_ = false;
    }

private:
    std::string path_;
    std::filesystem::perms old_ = std::filesystem::perms::none;
    bool applied_ = false;
};
// Root ignores mode bits, so the REAL permission faults cannot be produced there.
bool modeBitsBindThisUser() { return ::geteuid() != 0; }
#endif

std::int64_t pageCount(const std::string& db) {
    std::int64_t pages = -1;
    {
        QSqlDatabase c = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg563_pages"));
        c.setDatabaseName(QString::fromStdString(db));
        c.setConnectOptions(QStringLiteral("QSQLITE_OPEN_READONLY"));
        if (c.open()) {
            QSqlQuery q(c);
            if (q.exec(QStringLiteral("PRAGMA page_count")) && q.next()) pages = q.value(0).toLongLong();
        }
        c.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("mg563_pages"));
    return pages;
}

const char* kCodes[] = {"ws.store.disk_full", "ws.store.io", "ws.store.permission", "ws.store.busy"};

}  // namespace

class TestFaultDiskAccess : public QObject {
    Q_OBJECT
private slots:
    void injectionMatrix();
    void quotaPartWay();
    void recoverAndExportOffered();
    void lockHeldByAnotherProcess();
    void permissionFaults();
    void checkpointFaults();
    void writerThreadStoreFaults();
};

// Every code x every statement of one autosave transaction x before/after: never a false "saved"; a retry after the
// fault is removed ends saved with exactly one new version and a clean integrity check.
void TestFaultDiskAccess::injectionMatrix() {
    QTemporaryDir dir;
    const std::string templ = prepare(dir, QStringLiteral("template.sqlite"));
    QVERIFY(!templ.empty());
    const mg::Composition edit = score(5, 64);
    // Dry run: how many statements one autosave transaction executes.
    int statements = 0;
    {
        const std::string db = copyOf(dir, templ, QStringLiteral("dry.sqlite"));
        Song s;
        QVERIFY(s.open(db));
        s.store->setStatementHookForTest([&](const StatementInfo& i) -> std::optional<mg::Error> {
            if (i.phase == StatementPhase::Before) statements = i.index;
            return std::nullopt;
        });
        QVERIFY(s.autosave->completed(edit, "edit", 0).outcome == FlushOutcome::Committed);
        s.close();
    }
    QVERIFY(statements >= 3);
    Counts n;
    int points = 0;
    std::map<std::string, int> afterCommitConfirmed;
    for (const char* code : kCodes) {
        for (int index = 1; index <= statements; ++index) {
            for (const StatementPhase phase : {StatementPhase::Before, StatementPhase::After}) {
                ++points;
                const QString name = QStringLiteral("m%1.sqlite").arg(points);
                const std::string db = copyOf(dir, templ, name);
                QVERIFY(!db.empty());
                const Oracle before = oracle(db);
                Song s;
                QVERIFY(s.open(db));
                bool fired = false;
                bool atCommit = false;
                s.store->setStatementHookForTest([&](const StatementInfo& i) -> std::optional<mg::Error> {
                    if (!fired && i.index == index && i.phase == phase) {
                        fired = true;
                        atCommit = i.sql == "COMMIT";
                        return mg::Error{code, "injected fault (MG-563 matrix)"};
                    }
                    return std::nullopt;
                });
                const FlushResult r = s.autosave->completed(edit, "edit", 0);
                QVERIFY2(fired, qPrintable(name));
                QVERIFY(r.outcome == FlushOutcome::Failed);
                QString why;
                QVERIFY2(invariant(s, db, n, &why), qPrintable(name + ": " + why));
                const Oracle during = oracle(db);
                const bool storedAnyway = !during.sameHistory(before);
                // Only an error reported after COMMIT ran may leave the change stored.
                QVERIFY2(!storedAnyway || (atCommit && phase == StatementPhase::After), qPrintable(name));
                s.store->setStatementHookForTest({});
                const FlushResult retry = s.autosave->retry();
                QVERIFY2(retry.outcome == FlushOutcome::Committed, qPrintable(name + " retry " + QString::fromUtf8(flushOutcomeName(retry.outcome).data())));
                if (retry.confirmed) {
                    ++n.confirmed;
                    ++afterCommitConfirmed[code];
                }
                QVERIFY2(invariant(s, db, n, &why), qPrintable(name + " after retry: " + why));
                QVERIFY(s.tracker.view().state == SaveState::Saved);
                s.close();
                const Oracle after = oracle(db);
                QCOMPARE(after.versions, before.versions + 1);
                QCOMPARE(after.music, canon(edit));
                QCOMPARE(after.problems, std::size_t(0));
                QFile::remove(QString::fromStdString(db));
            }
        }
    }
    QCOMPARE(n.falseSaved, 0);
    QCOMPARE(n.confirmed, 4);  // one after-COMMIT point per code
    qInfo("MG-563 matrix (SIMULATED hook): %d statements, %d injection points, %d invariant checks, %d failed, %d saved, "
          "%d false saved, %d uncertain saves confirmed on retry",
          statements, points, n.checks, n.failed, n.saved, n.falseSaved, n.confirmed);
}

// A quota reached part-way through a series of growing edits (REAL engine error): earlier saves stay saved, the failing
// edit is never claimed, lifting the limit lets one retry store it.
void TestFaultDiskAccess::quotaPartWay() {
    QTemporaryDir dir;
    const std::string db = prepare(dir, QStringLiteral("quota.sqlite"));
    QVERIFY(!db.empty());
    const std::int64_t pages = pageCount(db);
    QVERIFY(pages > 0);
    Song s;
    QVERIFY(s.open(db));
    QVERIFY(s.store->limitPagesForTest(pages + 4).ok());
    Counts n;
    int savedEdits = 0;
    std::optional<std::string> lastSavedToken;
    bool refused = false;
    for (int step = 1; step <= 40 && !refused; ++step) {
        const FlushResult r = s.autosave->completed(score(step, 64 + step * 120), "grow", 0);
        QString why;
        QVERIFY2(invariant(s, db, n, &why), qPrintable(why));
        if (r.outcome == FlushOutcome::Committed) {
            ++savedEdits;
            lastSavedToken = s.tracker.view().token->str();
        } else {
            QVERIFY(r.outcome == FlushOutcome::Failed);
            QCOMPARE(QString::fromStdString(r.error->code), QStringLiteral("ws.store.disk_full"));
            QVERIFY(classifyStoreFailure(*r.error).kind == DiskFaultKind::DiskFull);
            refused = true;
        }
    }
    QVERIFY(refused);
    QVERIFY(savedEdits >= 1);
    QCOMPARE(oracle(db).token, *lastSavedToken);  // the earlier saves stay
    const std::size_t versionsAtRefusal = oracle(db).versions;
    QVERIFY(s.store->limitPagesForTest(1073741823).ok());
    QVERIFY(s.autosave->retry().outcome == FlushOutcome::Committed);
    QString why;
    QVERIFY2(invariant(s, db, n, &why), qPrintable(why));
    s.close();
    QCOMPARE(oracle(db).versions, versionsAtRefusal + 1);
    QCOMPARE(oracle(db).problems, std::size_t(0));
    QCOMPARE(n.falseSaved, 0);
    qInfo("MG-563 quota (REAL engine page limit, +4 pages): %d edits saved before the limit, refusal ws.store.disk_full, %d checks, "
          "0 false saved",
          savedEdits, n.checks);
}

// For every kind: retry offered with a plain path-free action, a recovery copy of the shown music in another folder,
// and a verified portable archive of the last saved version, all while the failure is still shown.
void TestFaultDiskAccess::recoverAndExportOffered() {
    QTemporaryDir dir;
    const std::string templ = prepare(dir, QStringLiteral("template.sqlite"));
    QVERIFY(!templ.empty());
    QVERIFY(QDir().mkpath(dir.filePath(QStringLiteral("elsewhere"))));
    int kinds = 0;
    for (int k = 0; k < 5; ++k) {
        const bool real = k == 4;  // REAL disk full via the page limit
        const std::string db = copyOf(dir, templ, QStringLiteral("r%1.sqlite").arg(k));
        const Oracle before = oracle(db);
        Song s;
        QVERIFY(s.open(db));
        if (real) {
            QVERIFY(s.store->limitPagesForTest(0).ok());
        } else {
            const char* code = kCodes[k];
            s.store->setStatementHookForTest([code](const StatementInfo& i) -> std::optional<mg::Error> {
                if (i.phase == StatementPhase::Before && i.sql == "COMMIT") return mg::Error{code, "injected fault (MG-563)"};
                return std::nullopt;
            });
        }
        const mg::Composition shown = score(30 + k, real ? 4000 : 64);
        QVERIFY(s.autosave->completed(shown, "unsaved edit", 0).outcome == FlushOutcome::Failed);
        Counts n;
        QString why;
        QVERIFY2(invariant(s, db, n, &why), qPrintable(why));
        const SaveBadge badge = saveBadge(s.tracker.view());
        QVERIFY(badge.retryOffered);
        // Recovery copy of the shown music (outside the song folder).
        auto copy = writeRecoveryCopy(dir.filePath(QStringLiteral("elsewhere")).toStdString(), s.autosave->shown(), utcNow(),
                                      QFileInfo(QString::fromStdString(db)).absolutePath().toStdString() + "/song-folder");
        QVERIFY2(copy.ok(), copy.ok() ? "" : copy.error().code.c_str());
        auto loaded = mg::loadProject(copy.value());
        QVERIFY(loaded.ok() && canon(loaded.value()) == canon(shown));
        // Portable archive of the last saved version, while the fault is still in place.
        ArchiveRequest req;
        req.target = dir.filePath(QStringLiteral("elsewhere/r%1.mgarchive").arg(k)).toStdString();
        auto exported = exportArchive(*s.store, req, sqliteStoreOpener());
        QVERIFY2(exported.ok(), exported.ok() ? "" : exported.error().code.c_str());
        auto inspected = inspectArchive(req.target, dir.filePath(QStringLiteral("scratch%1").arg(k)).toStdString(), sqliteStoreOpener());
        QVERIFY2(inspected.ok(), inspected.ok() ? "" : inspected.error().code.c_str());
        std::string archivedHead;
        for (const auto& b : inspected.value().snapshot.snapshot.branches)
            if (b.name == "main") archivedHead = b.head;
        QCOMPARE(archivedHead, before.revision);  // the last saved version, not the unsaved edit
        QVERIFY(s.tracker.view().state == SaveState::Failed);  // still shown as failed
        s.close();
        QVERIFY(oracle(db).sameHistory(before));
        ++kinds;
    }
    QCOMPARE(kinds, 5);
    qInfo("MG-563 recover/export: 5 kinds (4 SIMULATED codes, 1 REAL disk full): retry offered, recovery copy equal, archive "
          "of the last saved version verified");
}

// A REAL second process holds the write lock: busy failure, export still works, release then retry stores once.
void TestFaultDiskAccess::lockHeldByAnotherProcess() {
    QTemporaryDir dir;
    const std::string db = prepare(dir, QStringLiteral("locked.sqlite"));
    QVERIFY(!db.empty());
    const Oracle before = oracle(db);
    // sameHistory(before) below proves nothing if this first read failed too (two empty reads are equal).
    QVERIFY2(before.opened && !before.token.empty(), before.error.c_str());
    Song s;
    SqliteOptions o;
    o.busyTimeoutMs = 300;
    QVERIFY(s.open(db, o));
    QProcess holder;
    holder.setProcessChannelMode(QProcess::SeparateChannels);
    holder.start(QStringLiteral(MG_LOCK_HOLDER), {QStringLiteral(MG_LOCK_HOLDER_PROGRAM), QString::fromStdString(db)});
    QVERIFY(holder.waitForStarted(10000));
    QByteArray out;
    for (int i = 0; i < 100 && !out.contains("locked"); ++i) {
        holder.waitForReadyRead(200);
        out += holder.readAllStandardOutput();
    }
    QVERIFY2(out.contains("locked"), out.constData());
    const FlushResult r = s.autosave->completed(score(7, 64), "edit while another program holds the file", 0);
    QVERIFY(r.outcome == FlushOutcome::Failed);
    QCOMPARE(QString::fromStdString(r.error->code), QStringLiteral("ws.store.busy"));
    QVERIFY(classifyStoreFailure(*r.error).kind == DiskFaultKind::Locked);
    Counts n;
    QString why;
    QVERIFY2(invariant(s, db, n, &why), qPrintable(why));
    // Export path while the other process still holds the lock.
    QVERIFY(QDir().mkpath(dir.filePath(QStringLiteral("out"))));
    ArchiveRequest req;
    req.target = dir.filePath(QStringLiteral("out/locked.mgarchive")).toStdString();
    auto exported = exportArchive(*s.store, req, sqliteStoreOpener());
    QVERIFY2(exported.ok(), exported.ok() ? "" : exported.error().code.c_str());
    holder.write("\n");
    QVERIFY(holder.waitForFinished(10000));
    QCOMPARE(holder.exitCode(), 0);
    QVERIFY(oracle(db).sameHistory(before));
    QVERIFY(s.autosave->retry().outcome == FlushOutcome::Committed);
    QVERIFY2(invariant(s, db, n, &why), qPrintable(why));
    s.close();
    QCOMPARE(oracle(db).versions, before.versions + 1);
    qInfo("MG-563 lock (REAL second process, BEGIN IMMEDIATE): ws.store.busy, archive exported while locked, retry stored once");
}

// REAL permission faults: read-only attribute; deny-write ACE on the file; deny create-file ACE on the folder.
void TestFaultDiskAccess::permissionFaults() {
    if (!modeBitsBindThisUser()) QSKIP("running as root: file mode bits do not restrict this user (POSIX)");
    QTemporaryDir dir;
    const std::string templ = prepare(dir, QStringLiteral("template.sqlite"));
    QVERIFY(!templ.empty());
    QVERIFY(QDir().mkpath(dir.filePath(QStringLiteral("recovery"))));
    struct Case {
        const char* name;
        int kind;  // 0 attribute, 1 file deny write, 2 folder deny create
    };
    for (const Case c : {Case{"read-only attribute", 0}, Case{"deny write ACE on the file", 1}, Case{"deny create-file ACE on the folder", 2}}) {
        const QString sub = dir.filePath(QStringLiteral("p%1").arg(c.kind));
        QVERIFY(QDir().mkpath(sub));
        const QString path = sub + QStringLiteral("/song.sqlite");
        QVERIFY(QFile::copy(QString::fromStdString(templ), path));
        QVERIFY(QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ReadUser | QFileDevice::WriteUser));
        const std::string db = path.toStdString();
        const Oracle before = oracle(db);
        // A read-only reader leaves empty journal files behind; remove them so the folder case really has to create one.
        QFile::remove(path + QStringLiteral("-wal"));
        QFile::remove(path + QStringLiteral("-shm"));
        QString outcome;
        {
            std::optional<DenyAce> ace;
            if (c.kind == 0) QVERIFY(QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::ReadUser));
            if (c.kind == 1) ace.emplace(path, Deny::FileWrite);
            if (c.kind == 2) ace.emplace(sub, Deny::FolderCreate);
            if (ace) QVERIFY2(ace->applied(), c.name);
            Song s;
            const mg::Composition shown = score(40 + c.kind, 64);
            if (!s.open(db)) {
                outcome = QStringLiteral("open refused (%1)").arg(QString::fromStdString(s.openError));
                QVERIFY2(s.openError.rfind("ws.", 0) == 0, s.openError.c_str());
            } else {
                const FlushResult r = s.autosave->completed(shown, "edit without write access", 0);
                QVERIFY2(r.outcome == FlushOutcome::Failed, c.name);
                outcome = QStringLiteral("save refused (%1)").arg(QString::fromStdString(r.error->code));
                Counts n;
                QString why;
                QVERIFY2(invariant(s, db, n, &why), qPrintable(why));
                QVERIFY(s.tracker.view().state != SaveState::Saved);
                auto copy = writeRecoveryCopy(dir.filePath(QStringLiteral("recovery")).toStdString(), s.autosave->shown(), utcNow(), sub.toStdString());
                QVERIFY(copy.ok());
                s.close();
            }
            if (ace) ace->restore();
            if (c.kind == 0)
                QVERIFY(QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ReadUser | QFileDevice::WriteUser));
        }
        const Oracle after = oracle(db);
        QVERIFY2(after.sameHistory(before), c.name);
        QCOMPARE(after.problems, std::size_t(0));
        // Access restored: the song opens and saves again.
        Song s;
        QVERIFY(s.open(db));
        QVERIFY(s.autosave->completed(score(50 + c.kind, 64), "after access restored", 0).outcome == FlushOutcome::Committed);
        s.close();
        QCOMPARE(oracle(db).versions, before.versions + 1);
        qInfo("MG-563 permission (REAL, %s): %s; nothing written; access restored, save stored", c.name, qPrintable(outcome));
    }
}

// Periodic draft checkpoints under each code: draft kept, failure sticky, paid work paused, never saved; a later
// successful checkpoint clears only its own failure.
void TestFaultDiskAccess::checkpointFaults() {
    QTemporaryDir dir;
    const std::string templ = prepare(dir, QStringLiteral("template.sqlite"));
    QVERIFY(!templ.empty());
    int k = 0;
    for (const char* code : kCodes) {
        const std::string db = copyOf(dir, templ, QStringLiteral("c%1.sqlite").arg(k++));
        Song s;
        QVERIFY(s.open(db));
        auto sched = CheckpointScheduler::create(*s.svc, "main", &s.tracker, CheckpointOptions{}, 0);
        QVERIFY(sched.ok());
        bool fire = true;
        s.store->setStatementHookForTest([&](const StatementInfo& i) -> std::optional<mg::Error> {
            if (fire && i.phase == StatementPhase::Before && i.sql == "COMMIT") return mg::Error{code, "injected checkpoint fault"};
            return std::nullopt;
        });
        QVERIFY(sched->setDraft("mgl.source", std::string("song \"draft ") + code + "\"").ok());
        auto t = sched->tick(kDefaultCheckpointIntervalMs);
        QVERIFY(!t.ok());
        QVERIFY(sched->view().error.has_value());
        QVERIFY(sched->view().dirty);
        QCOMPARE(sched->draft("mgl.source").value(), std::string("song \"draft ") + code + "\"");
        QVERIFY(s.tracker.view().state == SaveState::Failed);
        QVERIFY(!s.tracker.criticalPersistenceAvailable());
        // A pending edit while the checkpoint failure is shown is never reported saved.
        s.autosave.emplace(EditAutosave::create(*s.bridge, s.tracker, AutosaveOptions{500, 2000}).take());
        (void)s.autosave->completed(score(60, 64), "pending edit", 1);
        QVERIFY(s.tracker.view().state != SaveState::Saved);
        fire = false;
        auto ok = sched->tick(2 * kDefaultCheckpointIntervalMs + 1);
        QVERIFY2(ok.ok(), ok.ok() ? "" : ok.error().code.c_str());
        QVERIFY(!sched->view().error.has_value());
        QVERIFY(s.tracker.view().state != SaveState::Saved);  // the edit is still pending
        QVERIFY(s.autosave->flush().outcome == FlushOutcome::Committed);
        Counts n;
        QString why;
        QVERIFY2(invariant(s, db, n, &why), qPrintable(why));
        s.close();
        QCOMPARE(oracle(db).problems, std::size_t(0));
    }
    qInfo("MG-563 checkpoints (SIMULATED hook, 4 codes): draft kept, failure sticky, paid work paused, never saved");
}

// The studio's autosave timer stores on the writer thread's own connection (MG-547: takeDue, storeEdit, finishAsync). Every
// code x every statement of that store x before/after: the badge is never "saved" while the store runs or after it failed, an
// edit made meanwhile is kept, and the retry (Retry save, as the studio does it) stores both edits exactly once.
void TestFaultDiskAccess::writerThreadStoreFaults() {
    QTemporaryDir dir;
    const std::string templ = prepare(dir, QStringLiteral("template.sqlite"));
    QVERIFY(!templ.empty());
    const mg::Composition edit = score(5, 64);
    const mg::Composition later = score(9, 64);
    int statements = 0;
    {
        const std::string db = copyOf(dir, templ, QStringLiteral("dry.sqlite"));
        Song shown, writer;
        QVERIFY(shown.open(db) && writer.open(db));
        shown.autosave->setAsyncStore(true);
        writer.store->setStatementHookForTest([&](const StatementInfo& i) -> std::optional<mg::Error> {
            if (i.phase == StatementPhase::Before) statements = i.index;
            return std::nullopt;
        });
        QVERIFY(shown.autosave->completed(edit, "edit", 0).outcome == FlushOutcome::Nothing);  // never stored on the window's thread
        auto job = shown.autosave->takeDue(0, true);
        QVERIFY(job.has_value());
        QVERIFY(shown.autosave->finishAsync(job->ticket, storeEdit(*writer.svc, *job)).outcome == FlushOutcome::Committed);
        Counts n;
        QString why;
        QVERIFY2(invariant(shown, db, n, &why), qPrintable(why));
        QCOMPARE(n.saved, 1);
        shown.close();
        writer.close();
    }
    QVERIFY(statements >= 3);
    Counts n;
    int points = 0, storedAnyway = 0;
    for (const char* code : kCodes) {
        for (int index = 1; index <= statements; ++index) {
            for (const StatementPhase phase : {StatementPhase::Before, StatementPhase::After}) {
                ++points;
                const QString name = QStringLiteral("%1 statement %2 %3").arg(QString::fromLatin1(code)).arg(index).arg(phase == StatementPhase::Before ? "before" : "after");
                const std::string db = copyOf(dir, templ, QStringLiteral("w%1.sqlite").arg(points));
                QVERIFY(!db.empty());
                const Oracle before = oracle(db);
                Song shown, writer;
                QVERIFY(shown.open(db) && writer.open(db));
                shown.autosave->setAsyncStore(true);
                bool fired = false, atCommit = false;
                writer.store->setStatementHookForTest([&](const StatementInfo& i) -> std::optional<mg::Error> {
                    if (fired || i.index != index || i.phase != phase) return std::nullopt;
                    fired = true;
                    atCommit = i.sql == "COMMIT";
                    return mg::Error{code, "injected fault (MG-563 writer thread)"};
                });
                (void)shown.autosave->completed(edit, "edit", 0);
                auto job = shown.autosave->takeDue(0, true);
                QVERIFY(job.has_value());
                QVERIFY2(saveBadge(shown.tracker.view()).state != BadgeState::Saved, qPrintable(name));  // the store is on its way
                auto stored = storeEdit(*writer.svc, *job);
                QVERIFY2(fired && !stored.ok(), qPrintable(name));
                (void)shown.autosave->completed(later, "edit made meanwhile", 1);
                const FlushResult r = shown.autosave->finishAsync(job->ticket, std::move(stored));
                QVERIFY2(r.outcome == FlushOutcome::Failed, qPrintable(name));
                QString why;
                QVERIFY2(invariant(shown, db, n, &why), qPrintable(name + ": " + why));
                QVERIFY2(saveBadge(shown.tracker.view()).state == BadgeState::Failed, qPrintable(name));
                QCOMPARE(canon(shown.autosave->shown()), canon(later));  // both edits are kept
                if (!oracle(db).sameHistory(before)) {
                    ++storedAnyway;
                    QVERIFY2(atCommit && phase == StatementPhase::After, qPrintable(name));
                }
                writer.store->setStatementHookForTest({});
                const FlushResult retry = shown.autosave->retry();
                QVERIFY2(retry.outcome == FlushOutcome::Committed, qPrintable(name + " retry " + QString::fromUtf8(flushOutcomeName(retry.outcome).data())));
                QVERIFY2(invariant(shown, db, n, &why), qPrintable(name + " after retry: " + why));
                QVERIFY2(saveBadge(shown.tracker.view()).state == BadgeState::Saved, qPrintable(name));
                shown.close();
                writer.close();
                const Oracle after = oracle(db);
                QCOMPARE(after.versions, before.versions + 2);  // one version an edit, none twice
                QCOMPARE(after.music, canon(later));
                QCOMPARE(after.problems, std::size_t(0));
                QFile::remove(QString::fromStdString(db));
            }
        }
    }
    QCOMPARE(n.falseSaved, 0);
    QCOMPARE(storedAnyway, 4);  // an error reported after COMMIT, one per code
}

MG_QTEST_GUILESS_MAIN(test_fault_disk_access, TestFaultDiskAccess)
#include "test_fault_disk_access.moc"
