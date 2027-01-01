// MG-323: SQLite workspace store over Qt Sql (QSQLITE). See include/midigenesis/workspace_qt/sqlite_store.h and
// specs/323-mg-323-sqlite-adapter/contracts/sqlite-store.md. Every statement carrying values goes through runSql() with
// a constant SQL text and bound parameters (`mg_repo_check workspace-access` rejects concatenation in those calls).
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "midigenesis/core/call_guard.h"

#include <QFile>
#include <QFileInfo>
#include <QDateTime>
#include <QTimeZone>
#include <QUrl>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QString>
#include <QVariant>

#include <algorithm>
#include <cstdio>
#include <atomic>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <map>
#include <mutex>
#include <random>
#include <sstream>
#include <system_error>
#include <thread>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/song_location.h"
#include "midigenesis/workspace/content_hash.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/schema.h"
#include "midigenesis/workspace/transcripts.h"

namespace mg::ws {

struct SqliteWorkspaceStore::Impl {
    QString conn;
    std::thread::id owner;
    bool readOnly = false;
    bool inTransaction = false;
    QString path;  // MG-344: database file (the journal is "<path>-wal")
    DurabilityReport durability;  // MG-337: computed at open from the read-back settings
    std::optional<MigrationBackupInfo> migrationBackup;  // MG-352: published by this open before migrating
    // MG-337/MG-338 test-only statement hook; active between a successful BEGIN IMMEDIATE and the end of that
    // write transaction. Mutable: statement helpers take the Impl by const reference.
    StatementHook hook;
    mutable bool inWrite = false;
    mutable int statementIndex = 0;
    mutable bool branchesBrokeOff = false;  // MG-4303: a list of branches did
    mutable std::optional<Error> brokeOff;  // MG-5313: why the first list of this read or write ended before its last row
    bool closed = false;            // MG-2784: closeCompacted() closed the connection
    bool readOnlyFallback = false;  // MG-2784: opened read-only without journal helper files
    QString openKey;                // MG-4167: key in the open-songs list (empty: not counted)
    std::function<void()> closeCompactionRemovalHook;  // MG-4167 test only (SqliteOptions)
    std::function<void()> duringOlderCheckForTest;  // MG-4909, see SqliteOptions
    bool schemaPending = false;     // MG-4049: an integrity-check-only open of a file not at the current schema
    int busyTimeoutMs = 5000;       // MG-5402: SqliteOptions, set again after a write that waited less
    std::function<void(int, bool)> watchWrites;  // MG-5402 test only
    QSqlDatabase db() const { return QSqlDatabase::database(conn, false); }
};

namespace {

using Impl = SqliteWorkspaceStore::Impl;

// docs/lab/macos.md MAC-RUN-010: the text handed to a QSQLITE_OPEN_NOFOLLOW open, through the platform seam. macOS maps
// a leading /var, /tmp or /etc to /private/... and refuses any other symbolic link in a parent folder, naming it;
// every other platform gets `path` back byte for byte (the seam returns it unchanged).
Result<QString> noFollowOpenText(const std::string& path) {
    std::string link;
    const std::filesystem::path given = pathFromUtf8(path);
    const std::filesystem::path mapped = mg::platform::noFollowOpenPath(given, link);
    if (!link.empty())
        return Error{"ws.store.permission", "the path passes through the symbolic link " + link +
                                                "; workspaces are opened without following links, so use the real folder"};
    return QString::fromUtf8((mapped == given ? path : pathToUtf8(mapped)).c_str());
}

// SQLite primary result codes (sqlite3.h) mapped to typed workspace errors.
Error mapError(const QSqlError& e, const std::string& what) {
    bool ok = false;
    const int native = e.nativeErrorCode().toInt(&ok);
    const int primary = ok ? (native & 0xff) : -1;
    const std::string msg = what + ": " + e.text().toStdString();
    switch (primary) {
        case 5:   // SQLITE_BUSY
        case 6:   // SQLITE_LOCKED
            return {"ws.store.busy", msg};
        case 13:  // SQLITE_FULL
            return {"ws.store.disk_full", msg};
        case 3:   // SQLITE_PERM
        case 8:   // SQLITE_READONLY
        case 14:  // SQLITE_CANTOPEN
        case 23:  // SQLITE_AUTH
            return {"ws.store.permission", msg};
        case 11:  // SQLITE_CORRUPT
        case 26:  // SQLITE_NOTADB
            return {"ws.store.corrupt", msg};
        case 19:  // SQLITE_CONSTRAINT
            return {"ws.store.constraint", msg};
        case 10:  // SQLITE_IOERR
            return {"ws.store.io", msg};
        default:
            return {"ws.store.sql", msg};
    }
}

Status threadCheck(const Impl& impl) {
    if (impl.closed) return Status::fail("ws.store.closed", "the workspace store was closed");
    if (std::this_thread::get_id() != impl.owner)
        return Status::fail("ws.store.thread", "a workspace store may only be used by the thread that opened it");
    return okStatus();
}

// Test-only fault point (StatementHook): every statement of a write transaction except ROLLBACK passes here first.
std::optional<Error> hookFault(const Impl& impl, const std::string& sql) {
    if (!impl.inWrite || !impl.hook || sql == "ROLLBACK") return std::nullopt;
    return impl.hook(StatementInfo{++impl.statementIndex, sql, StatementPhase::Before});
}
// MG-338: after-phase call for the statement that just ran (same index); an error is reported although it ran.
std::optional<Error> hookAfter(const Impl& impl, const std::string& sql) {
    if (!impl.inWrite || !impl.hook || sql == "ROLLBACK") return std::nullopt;
    return impl.hook(StatementInfo{impl.statementIndex, sql, StatementPhase::After});
}

// The only place SQL with values is executed: constant SQL text + bound parameters.
template <class Binds>
Result<QSqlQuery> runSqlWith(const Impl& impl, const char* sql, const Binds& binds) {
    if (auto t = threadCheck(impl); !t.ok()) return t.error();
    if (auto f = hookFault(impl, sql)) return *f;
    QSqlQuery q(impl.db());
    q.setForwardOnly(true);
    if (!q.prepare(QString::fromUtf8(sql))) return mapError(q.lastError(), "prepare failed");
    for (const auto& b : binds) q.addBindValue(b);
    if (!q.exec()) return mapError(q.lastError(), "statement failed");
    if (auto f = hookAfter(impl, sql)) return *f;
    return q;
}
Result<QSqlQuery> runSql(const Impl& impl, const char* sql, std::initializer_list<QVariant> binds = {}) { return runSqlWith(impl, sql, binds); }
// MG-340: same, with bind values assembled by a helper (still constant SQL text).
Result<QSqlQuery> runSql(const Impl& impl, const char* sql, const std::vector<QVariant>& binds) { return runSqlWith(impl, sql, binds); }

// Constant statements without values (transaction control, pragmas, embedded migration DDL).
Status runPlain(const Impl& impl, const QString& sql) {
    if (auto t = threadCheck(impl); !t.ok()) return t.error();
    if (auto f = hookFault(impl, sql.toStdString())) return *f;
    QSqlQuery q(impl.db());
    if (!q.exec(sql)) return mapError(q.lastError(), "statement failed");
    if (auto f = hookAfter(impl, sql.toStdString())) return *f;
    return okStatus();
}
// MG-5402: how long a statement waits for the lock. SQLite takes no bound value in a PRAGMA; `ms` is a number, so no text gets into the SQL.
Status setLockWait(const Impl& impl, int ms) {
    const QString sql = QStringLiteral("PRAGMA busy_timeout=") + QString::number(static_cast<qlonglong>(ms));
    return runPlain(impl, sql);
}

// MG-5309: a step that fails after the first rows ends the loop of a read as the last row does. For budgets and requests its error is the
// answer, never fewer rows: a count that misses some would make room under the person's limits. Events don't end with it: a song opens with
// a damaged list of events (Undo reads it there), and no booked amount is known from events alone. step() below notes it for them.
std::optional<Error> stoppedEarly(const QSqlQuery& q) {
    if (!q.lastError().isValid()) return std::nullopt;
    return mapError(q.lastError(), "read failed");
}

// MG-5313: the next row of a list. A step that fails looks like the end of the list, so the first one is noted for StoreReader::whole().
bool step(const Impl& impl, QSqlQuery& q) {
    if (q.next()) return true;
    if (!impl.brokeOff) impl.brokeOff = stoppedEarly(q);
    return false;
}
Status readWhole(const Impl& impl) {
    if (!impl.brokeOff) return okStatus();
    return Status::fail(kPartReadCode, "part of the song's records could not be read (" + impl.brokeOff->code + ": " + impl.brokeOff->message + ")");
}

QVariant text(const std::string& s) { return QVariant(QString::fromStdString(s)); }
QVariant optText(const std::optional<std::string>& s) { return s ? text(*s) : QVariant(QMetaType::fromType<QString>()); }
QVariant integer(long long v) { return QVariant(static_cast<qlonglong>(v)); }
QVariant timeText(UtcTime t) { return text(formatUtc(t)); }
std::string str(const QVariant& v) { return v.toString().toStdString(); }

Error corrupt(const std::string& what) { return {"ws.store.corrupt", "stored record is malformed: " + what}; }

template <IdKind K>
Result<Id<K>> idOf(const QVariant& v) {
    auto id = Id<K>::parse(str(v));
    if (!id.ok()) return corrupt("id '" + str(v) + "'");
    return id;
}
template <IdKind K>
Result<std::optional<Id<K>>> optIdOf(const QVariant& v) {
    if (v.isNull()) return std::optional<Id<K>>{};
    auto id = idOf<K>(v);
    if (!id.ok()) return id.error();
    return std::optional<Id<K>>(id.value());
}
Result<UtcTime> timeOf(const QVariant& v) {
    auto t = parseUtc(str(v));
    if (!t.ok()) return corrupt("timestamp '" + str(v) + "'");
    return t;
}

int versionNumber(const std::string& v) {
    int a = 0, b = 0, c = 0;
    char d1 = 0, d2 = 0;
    std::istringstream in(v);
    in >> a >> d1 >> b >> d2 >> c;
    return a * 1000000 + b * 1000 + c;
}

// ---------------- blobs ----------------

// Ruling 611: the diagnostic line of a damaged stored copy that the same content repaired.
static void logBlobRepaired(const std::string& hash) { std::fprintf(stderr, "ws.blob.repaired %s\n", hash.c_str()); }

class SqlBlobStore final : public BlobStore {
public:
    SqlBlobStore(const Impl& impl, bool writable) : impl_(impl), writable_(writable) {}

    Result<PutResult> put(BlobKind kind, std::string_view bytes) override {
        if (!writable_) return Result<PutResult>::fail("ws.store.read_only", "blob writes need a write transaction");
        if (bytes.size() > kMaxBlobBytes) return tooLargeToStore(kind, bytes.size()).error();
        const std::string h = contentHash(kind, bytes);
        BlobRef ref{h, kind, bytes.size()};
        auto q = runSql(impl_, "SELECT kind, data FROM blobs WHERE hash = ?", {text(h)});
        if (!q.ok()) return q.error();
        if (q.value().next()) {
            const std::string storedKind = str(q.value().value(0));
            const QByteArray data = q.value().value(1).toByteArray();
            const std::string stored(data.constData(), static_cast<std::size_t>(data.size()));
            auto k = blobKindFromName(storedKind);
            if (!k || contentHash(*k, stored) != h) {  // ruling 611: these bytes are the blob; they repair the damaged copy
                auto up = runSql(impl_, "UPDATE blobs SET kind = ?, size = ?, data = ? WHERE hash = ?",
                                 {text(std::string(blobKindName(kind))), integer(static_cast<long long>(bytes.size())),
                                  QVariant(QByteArray(bytes.data(), static_cast<qsizetype>(bytes.size()))), text(h)});
                if (!up.ok()) return up.error();
                logBlobRepaired(h);
                return PutResult{ref, true};
            }
            if (*k != kind || stored != bytes) return Result<PutResult>::fail("ws.blob.collision", "different content under " + h);
            return PutResult{ref, false};
        }
        auto ins = runSql(impl_, "INSERT INTO blobs (hash, kind, size, data, created_at) VALUES (?, ?, ?, ?, ?)",
                          {text(h), text(std::string(blobKindName(kind))), integer(static_cast<long long>(bytes.size())),
                           QVariant(QByteArray(bytes.data(), static_cast<qsizetype>(bytes.size()))), timeText(utcNow())});
        if (!ins.ok()) return ins.error();
        return PutResult{ref, true};
    }

    Result<std::string> get(std::string_view hash, std::optional<BlobKind> expected) const override {
        if (!isContentHash(hash)) return Result<std::string>::fail("ws.blob.bad_hash", "not a content hash");
        auto q = runSql(impl_, "SELECT kind, data FROM blobs WHERE hash = ?", {text(std::string(hash))});
        if (!q.ok()) return q.error();
        if (!q.value().next()) return Result<std::string>::fail("ws.blob.not_found", "no blob " + std::string(hash));
        auto k = blobKindFromName(str(q.value().value(0)));
        const QByteArray data = q.value().value(1).toByteArray();
        std::string bytes(data.constData(), static_cast<std::size_t>(data.size()));
        if (!k || contentHash(*k, bytes) != hash)
            return Result<std::string>::fail("ws.blob.corrupt", "blob " + std::string(hash) + " does not match its hash");
        if (expected && *expected != *k)
            return Result<std::string>::fail("ws.blob.kind", "blob " + std::string(hash) + " has kind " + std::string(blobKindName(*k)));
        return bytes;
    }

    bool contains(std::string_view hash) const override {
        auto q = runSql(impl_, "SELECT 1 FROM blobs WHERE hash = ?", {text(std::string(hash))});
        return q.ok() && q.value().next();
    }

    BlobStats stats() const override {
        BlobStats s;
        auto q = runSql(impl_, "SELECT count(*), COALESCE(sum(size), 0) FROM blobs");
        if (q.ok() && q.value().next()) {
            s.blobs = static_cast<std::size_t>(q.value().value(0).toLongLong());
            s.bytes = static_cast<std::size_t>(q.value().value(1).toLongLong());
        }
        return s;
    }

    std::vector<BlobProblem> verifyAll() const override {
        std::vector<BlobProblem> out;
        auto q = runSql(impl_, "SELECT hash, kind, data FROM blobs ORDER BY hash");
        if (!q.ok()) {
            out.push_back({"", q.error().code});
            return out;
        }
        while (q.value().next()) {
            const std::string h = str(q.value().value(0));
            auto k = blobKindFromName(str(q.value().value(1)));
            const QByteArray data = q.value().value(2).toByteArray();
            if (!k || contentHash(*k, std::string_view(data.constData(), static_cast<std::size_t>(data.size()))) != h)
                out.push_back({h, "ws.blob.corrupt"});
        }
        return out;
    }

private:
    const Impl& impl_;
    bool writable_;
};

// ---------------- record reads (shared by readers and transactions) ----------------

Result<std::optional<WorkspaceRecord>> readWorkspace(const Impl& impl) {
    auto q = runSql(impl, "SELECT uuid, schema_version, title, created_at, app_version FROM workspace WHERE singleton = 1");
    if (!q.ok()) return q.error();
    if (!q.value().next()) return std::optional<WorkspaceRecord>{};
    auto id = idOf<IdKind::Workspace>(q.value().value(0));
    if (!id.ok()) return id.error();
    auto t = timeOf(q.value().value(3));
    if (!t.ok()) return t.error();
    return std::optional<WorkspaceRecord>(WorkspaceRecord{id.value(), str(q.value().value(2)), t.value(),
                                                          q.value().value(1).toInt(), str(q.value().value(4))});
}

Result<std::vector<BranchRecord>> readBranches(const Impl& impl) {
    auto q = runSql(impl, "SELECT id, name, kind, head_revision, forked_from, archived, created_at FROM branches ORDER BY created_at, rowid");
    if (!q.ok()) return q.error();
    std::vector<BranchRecord> out;
    while (step(impl, q.value())) {
        auto id = idOf<IdKind::Branch>(q.value().value(0));
        auto head = optIdOf<IdKind::Revision>(q.value().value(3));
        auto fork = optIdOf<IdKind::Revision>(q.value().value(4));
        auto kind = branchKindFromName(str(q.value().value(2)));
        auto t = timeOf(q.value().value(6));
        if (!id.ok()) return id.error();
        if (!head.ok()) return head.error();
        if (!fork.ok()) return fork.error();
        if (!t.ok()) return t.error();
        if (!kind) return corrupt("branch kind");
        out.push_back({id.value(), str(q.value().value(1)), *kind, head.value(), fork.value(), q.value().value(5).toLongLong() != 0, t.value()});
    }
    if (stoppedEarly(q.value())) impl.branchesBrokeOff = true;
    return out;
}

// With `partial` (MG-1641, the salvage) a parent, time or plan state that can't be read is left out and noted there.
Result<std::optional<RevisionRecord>> readRevision(const Impl& impl, const RevisionId& rid, bool* partial = nullptr) {
    auto q = runSql(impl,
                    "SELECT id, sequence, branch_id, envelope_hash, score_hash, plan_state, plan_hash, constraint_hash, lock_hash, "
                    "author, reason, scope, created_at, engine_version, build_compiler, build_fp_mode, build_type FROM revisions WHERE id = ?",
                    {text(rid.str())});
    if (!q.ok()) return q.error();
    if (!q.value().next()) return std::optional<RevisionRecord>{};
    const QSqlQuery& r = q.value();
    RevisionRecord rec;
    rec.id = rid;
    rec.sequence = static_cast<std::uint64_t>(r.value(1).toLongLong());
    auto br = idOf<IdKind::Branch>(r.value(2));
    if (!br.ok()) return br.error();
    rec.branch = br.value();
    rec.envelopeHash = str(r.value(3));
    rec.scoreHash = str(r.value(4));
    const std::string ps = str(r.value(5));
    if (ps == "none") rec.planState = PlanState::None;
    else if (ps == "attached") rec.planState = PlanState::Attached;
    else if (ps == "detached") rec.planState = PlanState::Detached;
    else if (partial) *partial = true;
    else return corrupt("plan_state");
    if (!r.value(6).isNull()) rec.planHash = str(r.value(6));
    rec.constraintHash = str(r.value(7));
    rec.lockHash = str(r.value(8));
    rec.author = str(r.value(9));
    rec.reason = str(r.value(10));
    rec.scope = str(r.value(11));
    if (auto t = timeOf(r.value(12)); t.ok()) rec.createdAt = t.value();
    else if (partial) *partial = true;
    else return t.error();
    if (!r.value(13).isNull()) rec.engineVersion = str(r.value(13));  // NULL = unknown (written before schema 9)
    rec.buildCompiler = str(r.value(14));  // MG-645: 'unknown' (the column default) when written before schema 10
    rec.buildFpMode = str(r.value(15));
    rec.buildType = str(r.value(16));
    auto p = runSql(impl, "SELECT parent_id FROM revision_parents WHERE revision_id = ? ORDER BY ordinal", {text(rid.str())});
    if (!p.ok()) return p.error();
    while (p.value().next()) {
        auto pid = idOf<IdKind::Revision>(p.value().value(0));
        if (pid.ok()) rec.parents.push_back(pid.value());
        else if (partial) *partial = true;
        else return pid.error();
    }
    if (partial && stoppedEarly(p.value())) *partial = true;
    return std::optional<RevisionRecord>(std::move(rec));
}

Result<CheckpointRecord> checkpointOf(const QSqlQuery& r);

Result<std::vector<CheckpointRecord>> readCheckpointDrafts(const Impl& impl) {  // MG-1624
    // With one max() SQLite takes the other columns from the row that holds it: the newest checkpoint of each draft.
    auto q = runSql(impl, "SELECT id, branch_id, revision_id, session_id, draft_hash, reason, max(created_at) FROM checkpoints "
                          "WHERE draft_hash IS NOT NULL GROUP BY draft_hash ORDER BY draft_hash");
    if (!q.ok()) return q.error();
    std::vector<CheckpointRecord> out;
    while (q.value().next()) {
        auto c = checkpointOf(q.value());
        if (!c.ok()) return c.error();
        out.push_back(std::move(c).take());
    }
    return out;
}

Result<std::optional<CheckpointRecord>> readLatestCheckpoint(const Impl& impl, const BranchId& branch) {
    auto q = runSql(impl,
                    "SELECT id, branch_id, revision_id, session_id, draft_hash, reason, created_at FROM checkpoints "
                    "WHERE branch_id = ? ORDER BY created_at DESC, rowid DESC LIMIT 1",
                    {text(branch.str())});
    if (!q.ok()) return q.error();
    if (!q.value().next()) return std::optional<CheckpointRecord>{};
    auto c = checkpointOf(q.value());
    if (!c.ok()) return c.error();
    return std::optional<CheckpointRecord>(std::move(c).take());
}

Result<CheckpointRecord> checkpointOf(const QSqlQuery& r) {
    auto id = idOf<IdKind::Checkpoint>(r.value(0));
    auto branch = idOf<IdKind::Branch>(r.value(1));
    auto rev = idOf<IdKind::Revision>(r.value(2));
    auto ses = optIdOf<IdKind::Session>(r.value(3));
    auto reason = checkpointReasonFromName(str(r.value(5)));
    auto t = timeOf(r.value(6));
    if (!id.ok()) return id.error();
    if (!branch.ok()) return branch.error();
    if (!rev.ok()) return rev.error();
    if (!ses.ok()) return ses.error();
    if (!t.ok()) return t.error();
    if (!reason) return corrupt("checkpoint reason");
    CheckpointRecord c{id.value(), branch.value(), rev.value(), ses.value(), std::nullopt, *reason, t.value()};
    if (!r.value(4).isNull()) c.draftHash = str(r.value(4));
    return c;
}

// MG-4387
Result<std::vector<CheckpointRecord>> readDraftCheckpoints(const Impl& impl, const BranchId& branch, std::size_t limit) {
    auto q = runSql(impl,
                    "SELECT id, branch_id, revision_id, session_id, draft_hash, reason, created_at FROM checkpoints "
                    "WHERE branch_id = ? AND draft_hash IS NOT NULL ORDER BY created_at DESC, rowid DESC LIMIT ?",
                    {text(branch.str()), integer(static_cast<long long>(limit))});
    if (!q.ok()) return q.error();
    std::vector<CheckpointRecord> out;
    while (q.value().next()) {
        auto c = checkpointOf(q.value());
        if (!c.ok()) return c.error();
        out.push_back(std::move(c).take());
    }
    return out;
}

Result<std::uint64_t> readMaxSequence(const Impl& impl) {
    auto q = runSql(impl, "SELECT COALESCE(MAX(sequence), 0) FROM revisions");
    if (!q.ok()) return q.error();
    if (!q.value().next()) return std::uint64_t{0};
    return static_cast<std::uint64_t>(q.value().value(0).toLongLong());
}

Result<std::vector<EventRecord>> readEvents(const Impl& impl, std::size_t limit) {
    auto q = runSql(impl, "SELECT id, kind, subject, payload, created_at FROM events ORDER BY seq DESC LIMIT ?",
                    {integer(static_cast<long long>(limit))});
    if (!q.ok()) return q.error();
    std::vector<EventRecord> out;
    while (step(impl, q.value())) {
        auto id = idOf<IdKind::Event>(q.value().value(0));
        auto t = timeOf(q.value().value(4));
        if (!id.ok()) return id.error();
        if (!t.ok()) return t.error();
        EventRecord e{id.value(), str(q.value().value(1)), std::nullopt, str(q.value().value(3)), t.value()};
        if (!q.value().value(2).isNull()) e.subject = str(q.value().value(2));
        out.push_back(std::move(e));
    }
    return out;
}


// ---------------- MG-338 orchestration record reads ----------------

template <class E>
Result<E> enumOf(std::optional<E> v, const char* what) {
    if (!v) return corrupt(what);
    return *v;
}

Result<std::optional<CandidateRecord>> readCandidate(const Impl& impl, const CandidateId& id) {
    auto q = runSql(impl,
                    "SELECT task_id, attempt_id, base_revision, result_hash, patch_hash, validation, metrics, provenance, created_at "
                    "FROM candidates WHERE id = ?",
                    {text(id.str())});
    if (!q.ok()) return q.error();
    if (!q.value().next()) return std::optional<CandidateRecord>{};
    const QSqlQuery& r = q.value();
    auto task = idOf<IdKind::Task>(r.value(0));
    auto att = optIdOf<IdKind::Attempt>(r.value(1));
    auto base = idOf<IdKind::Revision>(r.value(2));
    auto val = enumOf(candidateValidationFromName(str(r.value(5))), "candidate validation");
    auto c = timeOf(r.value(8));
    for (const Error* e : {task.ok() ? nullptr : &task.error(), att.ok() ? nullptr : &att.error(), base.ok() ? nullptr : &base.error(),
                           val.ok() ? nullptr : &val.error(), c.ok() ? nullptr : &c.error()})
        if (e) return *e;
    CandidateRecord out{id, task.value(), att.value(), base.value(), str(r.value(3)), std::nullopt, val.value(), str(r.value(6)), str(r.value(7)),
                        c.value()};
    if (!r.value(4).isNull()) out.patchHash = str(r.value(4));
    return std::optional<CandidateRecord>(std::move(out));
}

Result<std::optional<ProposalRecord>> readProposal(const Impl& impl, const ProposalId& id) {
    auto q = runSql(impl, "SELECT candidate_id, status, created_at, updated_at FROM proposals WHERE id = ?", {text(id.str())});
    if (!q.ok()) return q.error();
    if (!q.value().next()) return std::optional<ProposalRecord>{};
    const QSqlQuery& r = q.value();
    auto cand = idOf<IdKind::Candidate>(r.value(0));
    auto status = enumOf(proposalStatusFromName(str(r.value(1))), "proposal status");
    auto c = timeOf(r.value(2));
    auto u = timeOf(r.value(3));
    for (const Error* e : {cand.ok() ? nullptr : &cand.error(), status.ok() ? nullptr : &status.error(), c.ok() ? nullptr : &c.error(),
                           u.ok() ? nullptr : &u.error()})
        if (e) return *e;
    return std::optional<ProposalRecord>(ProposalRecord{id, cand.value(), status.value(), c.value(), u.value()});
}

Result<std::vector<DecisionRecord>> readDecisions(const Impl& impl, std::size_t limit) {
    auto q = runSql(impl,
                    "SELECT id, kind, proposal_id, base_revision, result_revision, actor, rationale, created_at FROM decisions "
                    "ORDER BY created_at DESC, rowid DESC LIMIT ?",
                    {integer(static_cast<long long>(limit))});
    if (!q.ok()) return q.error();
    std::vector<DecisionRecord> out;
    while (q.value().next()) {
        const QSqlQuery& r = q.value();
        auto id = idOf<IdKind::Decision>(r.value(0));
        auto kind = enumOf(decisionKindFromName(str(r.value(1))), "decision kind");
        auto prop = optIdOf<IdKind::Proposal>(r.value(2));
        auto base = idOf<IdKind::Revision>(r.value(3));
        auto res = optIdOf<IdKind::Revision>(r.value(4));
        auto c = timeOf(r.value(7));
        for (const Error* e : {id.ok() ? nullptr : &id.error(), kind.ok() ? nullptr : &kind.error(), prop.ok() ? nullptr : &prop.error(),
                               base.ok() ? nullptr : &base.error(), res.ok() ? nullptr : &res.error(), c.ok() ? nullptr : &c.error()})
            if (e) return *e;
        out.push_back({id.value(), kind.value(), prop.value(), base.value(), res.value(), str(r.value(5)), str(r.value(6)), c.value()});
    }
    return out;
}

// ---------------- MG-339 attempt reads ----------------

// ---------------- MG-485 provider budget ledger ----------------

QVariant optInt(const std::optional<std::int64_t>& v) {
    return v ? QVariant(static_cast<qlonglong>(*v)) : QVariant(QMetaType::fromType<qlonglong>());
}
std::optional<std::int64_t> optIntOf(const QVariant& v) {
    if (v.isNull()) return std::nullopt;
    return static_cast<std::int64_t>(v.toLongLong());
}

Result<AttemptRecord> attemptRow(const QSqlQuery& r) {
    auto id = idOf<IdKind::Attempt>(r.value(0));
    auto task = idOf<IdKind::Task>(r.value(1));
    auto state = enumOf(dispatchStateFromName(str(r.value(2))), "dispatch state");
    auto c = timeOf(r.value(9));
    auto u = timeOf(r.value(10));
    for (const Error* e : {id.ok() ? nullptr : &id.error(), task.ok() ? nullptr : &task.error(), state.ok() ? nullptr : &state.error(),
                           c.ok() ? nullptr : &c.error(), u.ok() ? nullptr : &u.error()})
        if (e) return *e;
    AttemptRecord a{id.value(), task.value(), state.value(), r.value(3).toLongLong(),
                    Usage{r.value(4).toLongLong() == 1, optIntOf(r.value(5)), optIntOf(r.value(6)), optIntOf(r.value(7))},
                    std::nullopt, c.value(), u.value()};
    if (!r.value(8).isNull()) a.responseHash = str(r.value(8));
    return a;
}

Result<std::optional<AttemptRecord>> readAttempt(const Impl& impl, const AttemptId& id) {
    auto q = runSql(impl,
                    "SELECT id, task_id, dispatch_state, reserved_budget_micros, usage_known, input_tokens, output_tokens, cost_micros, "
                    "response_hash, created_at, updated_at FROM attempts WHERE id = ?",
                    {text(id.str())});
    if (!q.ok()) return q.error();
    if (!q.value().next()) return std::optional<AttemptRecord>{};
    auto a = attemptRow(q.value());
    if (!a.ok()) return a.error();
    return std::optional<AttemptRecord>(std::move(a).take());
}

Result<std::vector<AttemptRecord>> readAttempts(const Impl& impl, std::optional<DispatchState> state, std::size_t limit) {
    auto q = state ? runSql(impl,
                            "SELECT id, task_id, dispatch_state, reserved_budget_micros, usage_known, input_tokens, output_tokens, "
                            "cost_micros, response_hash, created_at, updated_at FROM attempts WHERE dispatch_state = ? "
                            "ORDER BY rowid LIMIT ?",
                            {text(std::string(dispatchStateName(*state))), integer(static_cast<long long>(limit))})
                   : runSql(impl,
                            "SELECT id, task_id, dispatch_state, reserved_budget_micros, usage_known, input_tokens, output_tokens, "
                            "cost_micros, response_hash, created_at, updated_at FROM attempts ORDER BY rowid LIMIT ?",
                            {integer(static_cast<long long>(limit))});
    if (!q.ok()) return q.error();
    std::vector<AttemptRecord> out;
    while (step(impl, q.value())) {
        auto a = attemptRow(q.value());
        if (!a.ok()) return a.error();
        out.push_back(std::move(a).take());
    }
    return out;
}

Result<ProviderBudgetRecord> budgetFromRow(const QSqlQuery& r) {
    ProviderBudgetRecord b;
    auto id = idOf<IdKind::Budget>(r.value(0));
    auto parent = optIdOf<IdKind::Budget>(r.value(2));
    auto kind = budgetKindFromName(str(r.value(1)));
    auto t = timeOf(r.value(10));
    if (!id.ok()) return id.error();
    if (!parent.ok()) return parent.error();
    if (!t.ok()) return t.error();
    if (!kind) return corrupt("budget kind");
    b.id = id.value();
    b.kind = *kind;
    b.parent = parent.value();
    b.sessionLabel = str(r.value(3));
    if (!r.value(4).isNull()) b.role = str(r.value(4));
    b.limits.maxRequests = r.value(5).toLongLong();
    b.limits.maxInputTokens = r.value(6).toLongLong();
    b.limits.maxOutputTokens = r.value(7).toLongLong();
    b.limits.maxCostMicros = r.value(8).toLongLong();
    b.limits.currency = str(r.value(9));
    b.createdAt = t.value();
    b.maxCallCostMicros = optIntOf(r.value(11));  // MG-2529: NULL = no cost policy
    if (const auto k = optIntOf(r.value(12))) b.breakerThreshold = static_cast<int>(*k);
    return b;
}

Result<std::vector<ProviderBudgetRecord>> budgetsOf(Result<QSqlQuery> q) {
    if (!q.ok()) return q.error();
    std::vector<ProviderBudgetRecord> out;
    while (q.value().next()) {
        auto b = budgetFromRow(q.value());
        if (!b.ok()) return b.error();
        out.push_back(std::move(b.value()));
    }
    if (auto e = stoppedEarly(q.value())) return *e;
    return out;
}

Result<std::optional<ProviderBudgetRecord>> firstBudget(Result<QSqlQuery> q) {
    auto all = budgetsOf(std::move(q));
    if (!all.ok()) return all.error();
    if (all.value().empty()) return std::optional<ProviderBudgetRecord>{};
    return std::optional<ProviderBudgetRecord>(all.value().front());
}

Result<std::optional<ProviderBudgetRecord>> readBudget(const Impl& impl, const BudgetId& id) {
    return firstBudget(runSql(impl,
                              "SELECT id, kind, parent_id, session_label, role, max_requests, max_input_tokens, max_output_tokens, "
                              "max_cost_micros, currency, created_at, max_call_cost_micros, breaker_threshold FROM provider_budgets WHERE id = ?",
                              {text(id.str())}));
}
Result<std::optional<ProviderBudgetRecord>> readSessionBudget(const Impl& impl, std::string_view label) {
    return firstBudget(runSql(impl,
                              "SELECT id, kind, parent_id, session_label, role, max_requests, max_input_tokens, max_output_tokens, "
                              "max_cost_micros, currency, created_at, max_call_cost_micros, breaker_threshold FROM provider_budgets WHERE kind = 'session' AND session_label = ?",
                              {text(std::string(label))}));
}
Result<std::vector<ProviderBudgetRecord>> readSessionBudgets(const Impl& impl) {
    return budgetsOf(runSql(impl,
                            "SELECT id, kind, parent_id, session_label, role, max_requests, max_input_tokens, max_output_tokens, "
                            "max_cost_micros, currency, created_at, max_call_cost_micros, breaker_threshold FROM provider_budgets WHERE kind = 'session' ORDER BY rowid",
                            {}));
}
Result<std::vector<ProviderBudgetRecord>> readRoleBudgets(const Impl& impl, const BudgetId& session) {
    return budgetsOf(runSql(impl,
                            "SELECT id, kind, parent_id, session_label, role, max_requests, max_input_tokens, max_output_tokens, "
                            "max_cost_micros, currency, created_at, max_call_cost_micros, breaker_threshold FROM provider_budgets WHERE kind = 'role' AND parent_id = ? "
                            "ORDER BY rowid",
                            {text(session.str())}));
}

Result<ProviderAttemptRecord> attemptFromRow(const QSqlQuery& r) {
    ProviderAttemptRecord a;
    auto id = idOf<IdKind::ProviderAttempt>(r.value(0));
    auto ses = idOf<IdKind::Budget>(r.value(1));
    auto role = optIdOf<IdKind::Budget>(r.value(2));
    auto state = attemptStateFromName(str(r.value(6)));
    auto created = timeOf(r.value(17));
    auto updated = timeOf(r.value(18));
    if (!id.ok()) return id.error();
    if (!ses.ok()) return ses.error();
    if (!role.ok()) return role.error();
    if (!created.ok()) return created.error();
    if (!updated.ok()) return updated.error();
    if (!state) return corrupt("attempt state");
    a.id = id.value();
    a.sessionBudget = ses.value();
    a.roleBudget = role.value();
    a.role = str(r.value(3));
    a.providerProfile = str(r.value(4));
    a.model = str(r.value(5));
    a.state = *state;
    a.dispatched = r.value(7).toLongLong() != 0;
    a.reservedInputTokens = r.value(8).toLongLong();
    a.reservedOutputTokens = r.value(9).toLongLong();
    a.reservedCostMicros = optIntOf(r.value(10));
    a.usageKnown = r.value(11).toLongLong() != 0;
    a.inputTokens = optIntOf(r.value(12));
    a.outputTokens = optIntOf(r.value(13));
    a.costMicros = optIntOf(r.value(14));
    a.overrun = r.value(15).toLongLong() != 0;
    a.failureCode = str(r.value(16));
    a.createdAt = created.value();
    a.updatedAt = updated.value();
    a.retainedContextTokens = optIntOf(r.value(19)).value_or(0);  // MG-2529: NULL reads 0
    return a;
}

Result<std::vector<ProviderAttemptRecord>> attemptsOf(Result<QSqlQuery> q) {
    if (!q.ok()) return q.error();
    std::vector<ProviderAttemptRecord> out;
    while (q.value().next()) {
        auto a = attemptFromRow(q.value());
        if (!a.ok()) return a.error();
        out.push_back(std::move(a.value()));
    }
    if (auto e = stoppedEarly(q.value())) return *e;
    return out;
}

Result<std::optional<CandidateRecord>> readCandidateForAttempt(const Impl& impl, const AttemptId& id) {
    auto q = runSql(impl, "SELECT id FROM candidates WHERE attempt_id = ? ORDER BY rowid LIMIT 1", {text(id.str())});
    if (!q.ok()) return q.error();
    if (!q.value().next()) return std::optional<CandidateRecord>{};
    auto cid = idOf<IdKind::Candidate>(q.value().value(0));
    if (!cid.ok()) return cid.error();
    return readCandidate(impl, cid.value());
}

Result<std::vector<ProposalRecord>> readProposals(const Impl& impl, std::optional<ProposalStatus> status, std::size_t limit) {
    auto q = status ? runSql(impl, "SELECT id FROM proposals WHERE status = ? ORDER BY rowid LIMIT ?",
                             {text(std::string(proposalStatusName(*status))), integer(static_cast<long long>(limit))})
                    : runSql(impl, "SELECT id FROM proposals ORDER BY rowid LIMIT ?", {integer(static_cast<long long>(limit))});
    if (!q.ok()) return q.error();
    std::vector<ProposalId> ids;
    while (q.value().next()) {
        auto pid = idOf<IdKind::Proposal>(q.value().value(0));
        if (!pid.ok()) return pid.error();
        ids.push_back(pid.value());
    }
    std::vector<ProposalRecord> out;
    for (const auto& pid : ids) {
        auto p = readProposal(impl, pid);
        if (!p.ok()) return p.error();
        if (p.value()) out.push_back(*p.value());
    }
    return out;
}

Result<std::optional<ProviderAttemptRecord>> readAttempt(const Impl& impl, const ProviderAttemptId& id) {
    auto all = attemptsOf(runSql(impl,
                                 "SELECT id, session_budget_id, role_budget_id, role, provider_profile, model, state, dispatched, "
                                 "reserved_input_tokens, reserved_output_tokens, reserved_cost_micros, usage_known, input_tokens, "
                                 "output_tokens, cost_micros, overrun, failure_code, created_at, updated_at, retained_context_tokens FROM provider_attempts "
                                 "WHERE id = ?",
                                 {text(id.str())}));
    if (!all.ok()) return all.error();
    if (all.value().empty()) return std::optional<ProviderAttemptRecord>{};
    return std::optional<ProviderAttemptRecord>(all.value().front());
}
Result<std::vector<ProviderAttemptRecord>> readAttempts(const Impl& impl, const BudgetId& session) {
    return attemptsOf(runSql(impl,
                             "SELECT id, session_budget_id, role_budget_id, role, provider_profile, model, state, dispatched, "
                             "reserved_input_tokens, reserved_output_tokens, reserved_cost_micros, usage_known, input_tokens, "
                             "output_tokens, cost_micros, overrun, failure_code, created_at, updated_at, retained_context_tokens FROM provider_attempts "
                             "WHERE session_budget_id = ? ORDER BY rowid",
                             {text(session.str())}));
}
Result<std::vector<ProviderAttemptRecord>> readOpenAttempts(const Impl& impl) {
    return attemptsOf(runSql(impl,
                             "SELECT id, session_budget_id, role_budget_id, role, provider_profile, model, state, dispatched, "
                             "reserved_input_tokens, reserved_output_tokens, reserved_cost_micros, usage_known, input_tokens, "
                             "output_tokens, cost_micros, overrun, failure_code, created_at, updated_at, retained_context_tokens FROM provider_attempts "
                             "WHERE state IN ('reserved', 'dispatched') ORDER BY rowid"));
}

// ---------------- MG-490 provider audit ----------------

std::string toolsJson(const std::vector<std::string>& tools) {
    mg::JsonArray a;
    for (const auto& t : tools) a.push_back(mg::Json(t));
    return mg::Json(a).dump();
}

Result<ProviderAuditRecord> auditFromRow(const QSqlQuery& r) {
    ProviderAuditRecord e;
    e.seq = r.value(0).toLongLong();
    auto attempt = optIdOf<IdKind::ProviderAttempt>(r.value(1));
    auto candidate = optIdOf<IdKind::Candidate>(r.value(23));
    auto revision = optIdOf<IdKind::Revision>(r.value(24));
    auto created = timeOf(r.value(25));
    if (!attempt.ok()) return attempt.error();
    if (!candidate.ok()) return candidate.error();
    if (!revision.ok()) return revision.error();
    if (!created.ok()) return created.error();
    e.attempt = attempt.value();
    e.sessionLabel = str(r.value(2));
    e.role = str(r.value(3));
    e.providerProfile = str(r.value(4));
    e.providerName = str(r.value(5));
    e.providerKind = str(r.value(6));
    e.mock = r.value(7).toLongLong() != 0;
    e.model = str(r.value(8));
    e.requestId = str(r.value(9));
    e.schemaHash = str(r.value(10));
    e.requestHash = str(r.value(11));
    if (!r.value(12).isNull()) e.responseHash = str(r.value(12));
    auto tools = mg::Json::parse(str(r.value(13)));
    if (!tools.ok() || !tools.value().isArray()) return corrupt("audit tools");
    for (const auto& t : tools.value().asArray()) e.tools.push_back(t.asString());
    e.stopReason = str(r.value(14));
    const std::string outcome = str(r.value(15));
    if (outcome == "completed") e.outcome = AuditOutcome::Completed;
    else if (outcome == "failed") e.outcome = AuditOutcome::Failed;
    else if (outcome == "refused") e.outcome = AuditOutcome::Refused;
    else return corrupt("audit outcome");
    e.failureKind = str(r.value(16));
    e.failureCode = str(r.value(17));
    e.httpStatus = r.value(18).toInt();
    e.usageKnown = r.value(19).toLongLong() != 0;
    e.inputTokens = optIntOf(r.value(20));
    e.outputTokens = optIntOf(r.value(21));
    if (!r.value(22).isNull()) e.resultHash = str(r.value(22));
    e.candidate = candidate.value();
    e.revision = revision.value();
    e.createdAt = created.value();
    if (!r.value(26).isNull()) {
        auto linked = timeOf(r.value(26));
        if (!linked.ok()) return linked.error();
        e.linkedAt = linked.value();
    }
    if (!r.value(27).isNull()) e.chainHash = str(r.value(27));  // MG-1718
    if (!r.value(28).isNull()) e.linkHash = str(r.value(28));
    return e;
}

Result<std::vector<ProviderAuditRecord>> auditsOf(Result<QSqlQuery> q) {
    if (!q.ok()) return q.error();
    std::vector<ProviderAuditRecord> out;
    while (q.value().next()) {
        auto e = auditFromRow(q.value());
        if (!e.ok()) return e.error();
        out.push_back(std::move(e.value()));
    }
    return out;
}

// ---------------- MG-340 request journal ----------------

QVariant optTime(const std::optional<UtcTime>& t) { return t ? timeText(*t) : QVariant(QMetaType::fromType<QString>()); }

// Bind values in column order; `idLast` puts attempt_id last (UPDATE ... WHERE attempt_id = ?).
std::vector<QVariant> journalValues(const JournalEntry& e, bool idLast) {
    std::vector<QVariant> v{integer(e.billable ? 1 : 0), text(e.requestDigest),
                            optText(e.retryOf ? std::optional<std::string>(e.retryOf->str()) : std::nullopt), optTime(e.dispatchedAt),
                            text(std::string(responseStateName(e.responseState))),
                            optText(e.resolution ? std::optional<std::string>(std::string(resolutionName(*e.resolution))) : std::nullopt),
                            optText(e.resolvedBy), timeText(e.createdAt), timeText(e.updatedAt),
                            optText(e.providerAttempt ? std::optional<std::string>(e.providerAttempt->str()) : std::nullopt)};
    if (idLast) v.push_back(text(e.attempt.str()));
    else v.insert(v.begin(), text(e.attempt.str()));
    return v;
}

Result<std::optional<JournalEntry>> readJournalEntry(const Impl& impl, const AttemptId& id) {
    auto q = runSql(impl,
                    "SELECT billable, request_digest, retry_of, dispatched_at, response_state, resolution, resolved_by, created_at, "
                    "updated_at, provider_attempt_id FROM request_journal WHERE attempt_id = ?",
                    {text(id.str())});
    if (!q.ok()) return q.error();
    if (!q.value().next()) return std::optional<JournalEntry>{};
    const QSqlQuery& r = q.value();
    auto retry = optIdOf<IdKind::Attempt>(r.value(2));
    auto provider = optIdOf<IdKind::ProviderAttempt>(r.value(9));
    if (!provider.ok()) return provider.error();
    auto state = enumOf(responseStateFromName(str(r.value(4))), "response state");
    auto c = timeOf(r.value(7));
    auto u = timeOf(r.value(8));
    for (const Error* e : {retry.ok() ? nullptr : &retry.error(), state.ok() ? nullptr : &state.error(), c.ok() ? nullptr : &c.error(),
                           u.ok() ? nullptr : &u.error()})
        if (e) return *e;
    JournalEntry e{id, r.value(0).toLongLong() == 1, str(r.value(1)), retry.value(), std::nullopt, state.value(), std::nullopt, std::nullopt,
                   c.value(), u.value(), provider.value()};
    if (!r.value(3).isNull()) {
        auto d = timeOf(r.value(3));
        if (!d.ok()) return d.error();
        e.dispatchedAt = d.value();
    }
    if (!r.value(5).isNull()) {
        auto res = enumOf(resolutionFromName(str(r.value(5))), "resolution");
        if (!res.ok()) return res.error();
        e.resolution = res.value();
    }
    if (!r.value(6).isNull()) e.resolvedBy = str(r.value(6));
    return std::optional<JournalEntry>(std::move(e));
}

Result<std::vector<AttemptRecord>> readAttemptsForSession(const Impl& impl, const SessionId& session) {
    auto q = runSql(impl,
                    "SELECT a.id, a.task_id, a.dispatch_state, a.reserved_budget_micros, a.usage_known, a.input_tokens, a.output_tokens, "
                    "a.cost_micros, a.response_hash, a.created_at, a.updated_at FROM attempts a JOIN tasks t ON t.id = a.task_id "
                    "WHERE t.session_id = ? ORDER BY a.rowid",
                    {text(session.str())});
    if (!q.ok()) return q.error();
    std::vector<AttemptRecord> out;
    while (step(impl, q.value())) {
        auto a = attemptRow(q.value());
        if (!a.ok()) return a.error();
        out.push_back(std::move(a).take());
    }
    return out;
}
Result<std::optional<ProviderAuditRecord>> readAudit(const Impl& impl, std::int64_t seq) {
    auto all = auditsOf(runSql(impl, "SELECT seq, attempt_id, session_label, role, provider_profile, provider_name, provider_kind, mock, model, request_id, schema_hash, request_hash, response_hash, tools, stop_reason, outcome, failure_kind, failure_code, http_status, usage_known, input_tokens, output_tokens, result_hash, candidate_id, revision_id, created_at, linked_at, chain_hash, link_hash FROM provider_audit WHERE seq = ?", {integer(seq)}));
    if (!all.ok()) return all.error();
    if (all.value().empty()) return std::optional<ProviderAuditRecord>{};
    return std::optional<ProviderAuditRecord>(all.value().front());
}
Result<std::vector<ProviderAuditRecord>> readAudits(const Impl& impl, std::size_t limit) {
    return auditsOf(runSql(impl, "SELECT seq, attempt_id, session_label, role, provider_profile, provider_name, provider_kind, mock, model, request_id, schema_hash, request_hash, response_hash, tools, stop_reason, outcome, failure_kind, failure_code, http_status, usage_known, input_tokens, output_tokens, result_hash, candidate_id, revision_id, created_at, linked_at, chain_hash, link_hash FROM provider_audit ORDER BY seq LIMIT ?", {integer(static_cast<long long>(limit))}));
}
Result<std::vector<ProviderAuditRecord>> readAuditsForSession(const Impl& impl, std::string_view label) {
    return auditsOf(runSql(impl, "SELECT seq, attempt_id, session_label, role, provider_profile, provider_name, provider_kind, mock, model, request_id, schema_hash, request_hash, response_hash, tools, stop_reason, outcome, failure_kind, failure_code, http_status, usage_known, input_tokens, output_tokens, result_hash, candidate_id, revision_id, created_at, linked_at, chain_hash, link_hash FROM provider_audit WHERE session_label = ? ORDER BY seq", {text(std::string(label))}));
}
Result<std::vector<ProviderAuditRecord>> readAuditsForResult(const Impl& impl, std::string_view hash) {
    return auditsOf(runSql(impl, "SELECT seq, attempt_id, session_label, role, provider_profile, provider_name, provider_kind, mock, model, request_id, schema_hash, request_hash, response_hash, tools, stop_reason, outcome, failure_kind, failure_code, http_status, usage_known, input_tokens, output_tokens, result_hash, candidate_id, revision_id, created_at, linked_at, chain_hash, link_hash FROM provider_audit WHERE result_hash = ? ORDER BY seq", {text(std::string(hash))}));
}
Result<bool> readCandidateExists(const Impl& impl, const CandidateId& id) {
    auto q = runSql(impl, "SELECT 1 FROM candidates WHERE id = ?", {text(id.str())});
    if (!q.ok()) return q.error();
    return q.value().next();
}

// ---------------- MG-491 encrypted transcripts ----------------

Result<TranscriptInfo> transcriptInfoFromRow(const QSqlQuery& r) {
    TranscriptInfo i;
    i.seq = r.value(0).toLongLong();
    i.auditSeq = r.value(1).toLongLong();
    i.scheme = str(r.value(2));
    i.cipherBytes = r.value(3).toLongLong();
    i.plaintextBytes = r.value(4).toLongLong();
    i.cipherSha256 = str(r.value(5));
    auto c = timeOf(r.value(6));
    auto e = timeOf(r.value(7));
    if (!c.ok()) return c.error();
    if (!e.ok()) return e.error();
    i.createdAt = c.value();
    i.expiresAt = e.value();
    return i;
}
Result<std::vector<TranscriptInfo>> transcriptInfosOf(Result<QSqlQuery> q) {
    if (!q.ok()) return q.error();
    std::vector<TranscriptInfo> out;
    while (q.value().next()) {
        auto i = transcriptInfoFromRow(q.value());
        if (!i.ok()) return i.error();
        out.push_back(std::move(i.value()));
    }
    return out;
}
// MG-404 view preferences (bound parameters only).
Result<std::optional<std::string>> readViewPreference(const Impl& impl, std::string_view scope, std::string_view key) {
    auto q = runSql(impl, "SELECT value FROM view_preferences WHERE scope = ? AND key = ?", {text(std::string(scope)), text(std::string(key))});
    if (!q.ok()) return q.error();
    if (!q.value().next()) return std::optional<std::string>{};
    return std::optional<std::string>(q.value().value(0).toString().toStdString());
}
Result<std::optional<TranscriptSettingsRecord>> readTranscriptSettings(const Impl& impl) {
    auto q = runSql(impl, "SELECT enabled, retention_days, updated_at FROM transcript_settings WHERE singleton = 1");
    if (!q.ok()) return q.error();
    if (!q.value().next()) return std::optional<TranscriptSettingsRecord>{};
    auto t = timeOf(q.value().value(2));
    if (!t.ok()) return t.error();
    return std::optional<TranscriptSettingsRecord>(
        TranscriptSettingsRecord{q.value().value(0).toLongLong() != 0, q.value().value(1).toInt(), t.value()});
}
Result<std::optional<ProviderTranscriptRecord>> readTranscript(const Impl& impl, std::int64_t seq) {
    auto q = runSql(impl, "SELECT seq, audit_seq, scheme, length(ciphertext), plaintext_bytes, ciphertext_sha256, created_at, expires_at, ciphertext FROM provider_transcripts WHERE seq = ?", {integer(seq)});
    if (!q.ok()) return q.error();
    if (!q.value().next()) return std::optional<ProviderTranscriptRecord>{};
    auto info = transcriptInfoFromRow(q.value());
    if (!info.ok()) return info.error();
    const QByteArray data = q.value().value(8).toByteArray();
    return std::optional<ProviderTranscriptRecord>(
        ProviderTranscriptRecord{info.value(), std::string(data.constData(), static_cast<std::size_t>(data.size()))});
}
Result<std::optional<TranscriptInfo>> readTranscriptForAudit(const Impl& impl, std::int64_t auditSeq) {
    auto all = transcriptInfosOf(runSql(impl, "SELECT seq, audit_seq, scheme, length(ciphertext), plaintext_bytes, ciphertext_sha256, created_at, expires_at FROM provider_transcripts WHERE audit_seq = ?", {integer(auditSeq)}));
    if (!all.ok()) return all.error();
    if (all.value().empty()) return std::optional<TranscriptInfo>{};
    return std::optional<TranscriptInfo>(all.value().front());
}
Result<std::vector<TranscriptInfo>> readTranscriptList(const Impl& impl) {
    return transcriptInfosOf(runSql(impl, "SELECT seq, audit_seq, scheme, length(ciphertext), plaintext_bytes, ciphertext_sha256, created_at, expires_at FROM provider_transcripts ORDER BY seq"));
}
Result<std::vector<std::int64_t>> readExpiredTranscripts(const Impl& impl, UtcTime now) {
    auto q = runSql(impl, "SELECT seq FROM provider_transcripts WHERE expires_at <= ? ORDER BY seq", {timeText(now)});
    if (!q.ok()) return q.error();
    std::vector<std::int64_t> out;
    while (q.value().next()) out.push_back(q.value().value(0).toLongLong());
    return out;
}

// ---------------- MG-450 prompt history ----------------

Result<PromptRecord> promptFromRow(const QSqlQuery& r) {
    PromptRecord p;
    p.seq = r.value(0).toLongLong();
    auto b = idOf<IdKind::Branch>(r.value(1));
    if (!b.ok()) return b.error();
    p.branch = b.value();
    auto v = idOf<IdKind::Revision>(r.value(2));
    if (!v.ok()) return v.error();
    p.revision = v.value();
    p.source = str(r.value(3));
    p.promptText = str(r.value(4));
    p.briefJson = str(r.value(5));
    auto c = timeOf(r.value(6));
    if (!c.ok()) return c.error();
    p.createdAt = c.value();
    if (!r.value(7).isNull()) {
        auto e = timeOf(r.value(7));
        if (!e.ok()) return e.error();
        p.erasedAt = e.value();
    }
    return p;
}
Result<std::vector<PromptRecord>> readPromptHistory(const Impl& impl) {
    auto q = runSql(impl, "SELECT seq, branch_id, revision_id, source, prompt_text, brief_json, created_at, erased_at FROM prompt_history ORDER BY seq");
    if (!q.ok()) return q.error();
    std::vector<PromptRecord> out;
    while (q.value().next()) {
        auto p = promptFromRow(q.value());
        if (!p.ok()) return p.error();
        out.push_back(std::move(p).take());
    }
    return out;
}
Result<std::optional<PromptRecord>> readPromptEntry(const Impl& impl, std::int64_t seq) {
    auto q = runSql(impl, "SELECT seq, branch_id, revision_id, source, prompt_text, brief_json, created_at, erased_at FROM prompt_history WHERE seq = ?",
                    {integer(seq)});
    if (!q.ok()) return q.error();
    if (!q.value().next()) return std::optional<PromptRecord>{};
    auto p = promptFromRow(q.value());
    if (!p.ok()) return p.error();
    return std::optional<PromptRecord>(std::move(p).take());
}

// ---------------- MG-359 orchestration sessions (sessions, tasks, task_dependencies) ----------------

Result<WorkspaceSessionRecord> sessionFromRow(const QSqlQuery& r) {
    WorkspaceSessionRecord row;
    auto id = idOf<IdKind::Session>(r.value(0));
    auto br = idOf<IdKind::Branch>(r.value(1));
    auto mode = sessionModeFromName(str(r.value(2)));
    auto status = sessionStatusFromName(str(r.value(5)));
    auto created = timeOf(r.value(6));
    auto updated = timeOf(r.value(7));
    if (!id.ok()) return id.error();
    if (!br.ok()) return br.error();
    if (!mode) return corrupt("session mode");
    if (!status) return corrupt("session status");
    if (!created.ok()) return created.error();
    if (!updated.ok()) return updated.error();
    row.id = id.value();
    row.branch = br.value();
    row.mode = *mode;
    if (!r.value(3).isNull()) row.briefHash = str(r.value(3));
    row.policy = str(r.value(4));
    row.status = *status;
    row.createdAt = created.value();
    row.updatedAt = updated.value();
    return row;
}

Result<std::vector<WorkspaceSessionRecord>> readSessions(const Impl& impl) {
    auto q = runSql(impl, "SELECT id, branch_id, mode, brief_hash, policy, status, created_at, updated_at FROM sessions ORDER BY rowid");
    if (!q.ok()) return q.error();
    std::vector<WorkspaceSessionRecord> out;
    while (step(impl, q.value())) {
        auto row = sessionFromRow(q.value());
        if (!row.ok()) return row.error();
        out.push_back(std::move(row.value()));
    }
    return out;
}

Result<std::optional<WorkspaceSessionRecord>> readSession(const Impl& impl, const SessionId& id) {
    auto q = runSql(impl, "SELECT id, branch_id, mode, brief_hash, policy, status, created_at, updated_at FROM sessions WHERE id = ?",
                    {text(id.str())});
    if (!q.ok()) return q.error();
    if (!q.value().next()) return std::optional<WorkspaceSessionRecord>{};
    auto row = sessionFromRow(q.value());
    if (!row.ok()) return row.error();
    return std::optional<WorkspaceSessionRecord>(std::move(row.value()));
}

Result<TaskRecord> taskFromRow(const QSqlQuery& r) {
    TaskRecord t;
    auto id = idOf<IdKind::Task>(r.value(0));
    auto ses = idOf<IdKind::Session>(r.value(1));
    auto base = idOf<IdKind::Revision>(r.value(4));
    auto created = timeOf(r.value(12));
    auto updated = timeOf(r.value(13));
    auto status = taskStatusFromName(str(r.value(10)));
    if (!id.ok()) return id.error();
    if (!ses.ok()) return ses.error();
    if (!base.ok()) return base.error();
    if (!created.ok()) return created.error();
    if (!updated.ok()) return updated.error();
    t.id = id.value();
    t.session = ses.value();
    t.role = str(r.value(2));
    t.scope = str(r.value(3));
    t.baseRevision = base.value();
    t.readSet = str(r.value(5));
    t.writeSet = str(r.value(6));
    t.providerProfile = str(r.value(7));
    t.seed = r.value(8).toLongLong();
    t.callBudget = r.value(9).toLongLong();
    if (!status) return corrupt("task status");
    t.status = *status;
    t.reason = str(r.value(11));
    t.createdAt = created.value();
    t.updatedAt = updated.value();
    return t;
}

Result<std::vector<TaskRecord>> readTasks(const Impl& impl, const SessionId& session) {
    auto q = runSql(impl,
                    "SELECT id, session_id, role, scope, base_revision, read_set, write_set, provider_profile, seed, call_budget, status, "
                    "reason, created_at, updated_at FROM tasks WHERE session_id = ? ORDER BY rowid",
                    {text(session.str())});
    if (!q.ok()) return q.error();
    std::vector<TaskRecord> out;
    while (step(impl, q.value())) {
        auto row = taskFromRow(q.value());
        if (!row.ok()) return row.error();
        out.push_back(std::move(row.value()));
    }
    return out;
}

Result<std::optional<TaskRecord>> readTask(const Impl& impl, const TaskId& id) {
    auto q = runSql(impl,
                    "SELECT id, session_id, role, scope, base_revision, read_set, write_set, provider_profile, seed, call_budget, status, "
                    "reason, created_at, updated_at FROM tasks WHERE id = ?",
                    {text(id.str())});
    if (!q.ok()) return q.error();
    if (!q.value().next()) return std::optional<TaskRecord>{};
    auto row = taskFromRow(q.value());
    if (!row.ok()) return row.error();
    return std::optional<TaskRecord>(std::move(row.value()));
}

Result<std::vector<TaskDependencyRow>> readTaskDependencies(const Impl& impl, const SessionId& session) {
    auto q = runSql(impl,
                    "SELECT d.task_id, d.depends_on FROM task_dependencies d JOIN tasks t ON t.id = d.task_id WHERE t.session_id = ? "
                    "ORDER BY d.rowid",
                    {text(session.str())});
    if (!q.ok()) return q.error();
    std::vector<TaskDependencyRow> out;
    while (step(impl, q.value())) {
        auto a = idOf<IdKind::Task>(q.value().value(0));
        auto b = idOf<IdKind::Task>(q.value().value(1));
        if (!a.ok()) return a.error();
        if (!b.ok()) return b.error();
        out.push_back({a.value(), b.value()});
    }
    return out;
}

Result<std::vector<EventRecord>> readEventsFor(const Impl& impl, std::string_view subject) {
    auto q = runSql(impl, "SELECT id, kind, subject, payload, created_at FROM events WHERE subject = ? ORDER BY seq",
                    {text(std::string(subject))});
    if (!q.ok()) return q.error();
    std::vector<EventRecord> out;
    while (step(impl, q.value())) {
        auto id = idOf<IdKind::Event>(q.value().value(0));
        auto t = timeOf(q.value().value(4));
        if (!id.ok()) return id.error();
        if (!t.ok()) return t.error();
        out.push_back(EventRecord{id.value(), str(q.value().value(1)), str(q.value().value(2)), str(q.value().value(3)), t.value()});
    }
    return out;
}

#define MG_SQL_READ_METHODS                                                                                            \
    Result<std::optional<WorkspaceRecord>> workspace() override { return readWorkspace(impl_); }                       \
    Result<std::vector<BranchRecord>> branches() override { return readBranches(impl_); }                              \
    Result<std::optional<RevisionRecord>> revision(const RevisionId& id) override { return readRevision(impl_, id); }  \
    Result<std::optional<CheckpointRecord>> latestCheckpoint(const BranchId& b) override {                             \
        return readLatestCheckpoint(impl_, b);                                                                         \
    }                                                                                                                  \
    Result<std::vector<CheckpointRecord>> draftCheckpoints(const BranchId& b, std::size_t limit) override {             \
        return readDraftCheckpoints(impl_, b, limit);                                                                  \
    }                                                                                                                  \
    Result<std::uint64_t> maxSequence() override { return readMaxSequence(impl_); }                                    \
    Result<std::vector<EventRecord>> events(std::size_t limit) override { return readEvents(impl_, limit); }            \
    Result<std::optional<ProviderBudgetRecord>> providerBudget(const BudgetId& id) override { return readBudget(impl_, id); } \
    Result<std::optional<ProviderBudgetRecord>> sessionBudget(std::string_view label) override {                       \
        return readSessionBudget(impl_, label);                                                                        \
    }                                                                                                                  \
    Result<std::vector<ProviderBudgetRecord>> sessionBudgets() override { return readSessionBudgets(impl_); }          \
    Result<std::vector<ProviderBudgetRecord>> roleBudgets(const BudgetId& s) override { return readRoleBudgets(impl_, s); } \
    Result<std::optional<ProviderAttemptRecord>> providerAttempt(const ProviderAttemptId& id) override {               \
        return readAttempt(impl_, id);                                                                                 \
    }                                                                                                                  \
    Result<std::vector<ProviderAttemptRecord>> providerAttempts(const BudgetId& s) override { return readAttempts(impl_, s); } \
    Result<std::vector<ProviderAttemptRecord>> openProviderAttempts() override { return readOpenAttempts(impl_); }    \
    Result<std::optional<ProviderAuditRecord>> providerAudit(std::int64_t seq) override { return readAudit(impl_, seq); } \
    Result<std::vector<ProviderAuditRecord>> providerAuditEntries(std::size_t limit) override { return readAudits(impl_, limit); } \
    Result<std::vector<ProviderAuditRecord>> providerAuditForSession(std::string_view label) override {                \
        return readAuditsForSession(impl_, label);                                                                     \
    }                                                                                                                  \
    Result<std::vector<ProviderAuditRecord>> providerAuditForResult(std::string_view hash) override {                  \
        return readAuditsForResult(impl_, hash);                                                                       \
    }                                                                                                                  \
    Result<bool> candidateExists(const CandidateId& id) override { return readCandidateExists(impl_, id); }          \
    Result<std::optional<TranscriptSettingsRecord>> transcriptSettings() override { return readTranscriptSettings(impl_); } \
    Result<std::optional<ProviderTranscriptRecord>> transcript(std::int64_t seq) override { return readTranscript(impl_, seq); } \
    Result<std::optional<TranscriptInfo>> transcriptForAudit(std::int64_t a) override { return readTranscriptForAudit(impl_, a); } \
    Result<std::vector<TranscriptInfo>> transcriptList() override { return readTranscriptList(impl_); }              \
    Result<std::vector<std::int64_t>> expiredTranscripts(UtcTime now) override { return readExpiredTranscripts(impl_, now); } \
    Result<std::vector<WorkspaceSessionRecord>> sessions() override { return readSessions(impl_); }                   \
    Result<std::optional<WorkspaceSessionRecord>> session(const SessionId& id) override { return readSession(impl_, id); } \
    Result<std::vector<TaskRecord>> tasks(const SessionId& id) override { return readTasks(impl_, id); }              \
    Result<std::optional<TaskRecord>> task(const TaskId& id) override { return readTask(impl_, id); }                 \
    Result<std::vector<TaskDependencyRow>> taskDependencies(const SessionId& id) override { return readTaskDependencies(impl_, id); } \
    Result<std::vector<EventRecord>> eventsFor(std::string_view subject) override { return readEventsFor(impl_, subject); } \
    Status whole() override { return readWhole(impl_); } /* MG-5313 */                                                      \
    Status branchesWhole() override { return impl_.branchesBrokeOff ? readWhole(impl_) : okStatus(); } /* MG-4303 */     \
    Result<std::optional<std::string>> viewPreference(std::string_view scope, std::string_view key) override {               \
        return readViewPreference(impl_, scope, key);                                                                    \
    }                                                                                                                    \
    Result<std::vector<PromptRecord>> promptHistory() override { return readPromptHistory(impl_); } /* MG-450 */    \
    Result<std::optional<PromptRecord>> promptEntry(std::int64_t seq) override { return readPromptEntry(impl_, seq); }

// MG-347: backup inventory (constant SQL only).
Result<std::size_t> countRows(const Impl& impl, const char* sql) {
    auto q = runSql(impl, sql);
    if (!q.ok()) return q.error();
    if (!q.value().next()) return Result<std::size_t>::fail("ws.store.sql", "count returned no row");
    return static_cast<std::size_t>(q.value().value(0).toLongLong());
}

Result<SnapshotInventory> readInventory(const Impl& impl) {
    SnapshotInventory inv;
    {
        auto q = runSql(impl, "PRAGMA user_version");
        if (!q.ok()) return q.error();
        if (!q.value().next()) return Result<SnapshotInventory>::fail("ws.store.pragma", "user_version returned no row");
        inv.schemaVersion = q.value().value(0).toInt();
    }
    {
        auto q = runSql(impl, "SELECT id FROM revisions ORDER BY sequence");
        if (!q.ok()) return q.error();
        while (q.value().next()) {
            auto id = idOf<IdKind::Revision>(q.value().value(0));
            if (!id.ok()) return id.error();
            inv.revisions.push_back(id.value());
        }
    }
    {
        auto q = runSql(impl, "SELECT hash FROM blobs ORDER BY hash");
        if (!q.ok()) return q.error();
        while (q.value().next()) inv.blobHashes.push_back(str(q.value().value(0)));
    }
    struct Count {
        const char* sql;
        std::size_t SnapshotInventory::*field;
    };
    for (const Count& c : {Count{"SELECT count(*) FROM events", &SnapshotInventory::events},
                           Count{"SELECT count(*) FROM candidates", &SnapshotInventory::candidates},
                           Count{"SELECT count(*) FROM proposals", &SnapshotInventory::proposals},
                           Count{"SELECT count(*) FROM decisions", &SnapshotInventory::decisions},
                           Count{"SELECT count(*) FROM sessions", &SnapshotInventory::sessions},
                           Count{"SELECT count(*) FROM tasks", &SnapshotInventory::tasks}}) {
        auto n = countRows(impl, c.sql);
        if (!n.ok()) return n.error();
        inv.*(c.field) = n.value();
    }
    return inv;
}

// MG-1641: the same lists as above, but one row that can't be read costs only what is wrong with it.
Result<ReadableHistory> readReadableHistory(const Impl& impl) {
    ReadableHistory out;
    const auto textOr = [&](const Result<UtcTime>& t) {
        if (!t.ok()) out.whole = false;
        return t.ok() ? t.value() : UtcTime{};
    };
    {
        auto q = runSql(impl, "SELECT id, name, kind, head_revision, forked_from, archived, created_at FROM branches ORDER BY created_at, rowid");
        if (!q.ok()) return q.error();
        while (q.value().next()) {
            const QSqlQuery& r = q.value();
            auto id = idOf<IdKind::Branch>(r.value(0));
            auto head = optIdOf<IdKind::Revision>(r.value(3)), fork = optIdOf<IdKind::Revision>(r.value(4));
            const std::string name = str(r.value(1));
            const auto kind = branchKindFromName(str(r.value(2)));
            if (!id.ok() || !head.ok() || !fork.ok() || !kind) out.whole = false;
            const UtcTime at = textOr(timeOf(r.value(6)));
            if (!id.ok()) continue;
            out.branches.push_back({id.value(), name, kind.value_or(name == "main" ? BranchKind::Main : BranchKind::Alternative),
                                    head.ok() ? head.value() : std::nullopt, fork.ok() ? fork.value() : std::nullopt, r.value(5).toLongLong() != 0, at});
        }
        if (stoppedEarly(q.value())) out.whole = false;
    }
    {
        auto q = runSql(impl, "SELECT id, sequence, branch_id, created_at FROM revisions ORDER BY sequence");
        if (!q.ok()) return q.error();
        while (q.value().next()) {
            const QSqlQuery& r = q.value();
            const long long sequence = r.value(1).toLongLong();
            out.versions.push_back({str(r.value(0)), sequence > 0 ? static_cast<std::uint64_t>(sequence) : 0, str(r.value(2)), textOr(timeOf(r.value(3)))});
        }
        if (stoppedEarly(q.value())) out.whole = false;
    }
    if (auto q = runSql(impl, "SELECT kind, subject, payload, created_at FROM events ORDER BY seq"); q.ok()) {
        while (q.value().next()) {
            const QSqlQuery& r = q.value();
            out.records.push_back({str(r.value(0)), str(r.value(1)), str(r.value(2)), textOr(timeOf(r.value(3)))});
        }
        if (stoppedEarly(q.value())) out.recordsToEnd = false;
    } else {
        out.recordsToEnd = false;
    }
    for (const char* sql : {"SELECT DISTINCT base_revision FROM tasks", "SELECT DISTINCT base_revision FROM candidates",
                            "SELECT base_revision FROM decisions UNION SELECT result_revision FROM decisions WHERE result_revision IS NOT NULL",
                            "SELECT DISTINCT revision_id FROM checkpoints"}) {
        auto q = runSql(impl, sql);
        while (q.ok() && q.value().next()) {
            if (auto id = idOf<IdKind::Revision>(q.value().value(0)); id.ok()) out.mentions.push_back(id.value());
            else out.whole = false;
        }
        if (!q.ok() || stoppedEarly(q.value())) out.whole = false;
    }
    out.whole = out.whole && out.recordsToEnd;
    return out;
}

class SqlReader final : public StoreReader {
public:
    explicit SqlReader(Impl& impl) : impl_(impl), blobs_(impl, false) {}
    Result<SnapshotInventory> inventory() override { return readInventory(impl_); }
    Result<ReadableHistory> readableHistory() override { return readReadableHistory(impl_); }  // MG-1641
    Result<std::optional<RevisionRecord>> readableRevision(const RevisionId& id, bool& whole) override {
        bool partial = false;
        auto r = readRevision(impl_, id, &partial);
        whole = whole && !partial;
        return r;
    }
    Result<std::vector<CheckpointRecord>> checkpointDrafts() override { return readCheckpointDrafts(impl_); }
    // MG-338
    Result<std::optional<CandidateRecord>> candidate(const CandidateId& id) override { return readCandidate(impl_, id); }
    Result<std::optional<ProposalRecord>> proposal(const ProposalId& id) override { return readProposal(impl_, id); }
    Result<std::vector<DecisionRecord>> decisions(std::size_t limit) override { return readDecisions(impl_, limit); }
    // MG-339
    Result<std::optional<AttemptRecord>> attempt(const AttemptId& id) override { return readAttempt(impl_, id); }
    Result<std::vector<AttemptRecord>> attempts(std::optional<DispatchState> state, std::size_t limit) override {
        return readAttempts(impl_, state, limit);
    }
    // MG-340
    Result<std::optional<JournalEntry>> journalEntry(const AttemptId& id) override { return readJournalEntry(impl_, id); }
    Result<std::optional<JournalEntry>> journalEntryForProviderAttempt(const ProviderAttemptId& id) override {  // MG-2529
        auto q = runSql(impl_, "SELECT attempt_id FROM request_journal WHERE provider_attempt_id = ? LIMIT 1", {text(id.str())});
        if (!q.ok()) return q.error();
        if (!q.value().next()) return std::optional<JournalEntry>{};
        auto aid = idOf<IdKind::Attempt>(q.value().value(0));
        if (!aid.ok()) return aid.error();
        return readJournalEntry(impl_, aid.value());
    }
    Result<std::vector<AttemptRecord>> attemptsForSession(const SessionId& session) override { return readAttemptsForSession(impl_, session); }
    Result<std::optional<CandidateRecord>> candidateForAttempt(const AttemptId& id) override { return readCandidateForAttempt(impl_, id); }
    Result<std::vector<ProposalRecord>> proposals(std::optional<ProposalStatus> status, std::size_t limit) override {
        return readProposals(impl_, status, limit);
    }

    ~SqlReader() override {
        (void)runPlain(impl_, QStringLiteral("COMMIT"));
        impl_.inTransaction = false;
    }
    MG_SQL_READ_METHODS
    const BlobStore& blobs() override { return blobs_; }

private:
    Impl& impl_;
    SqlBlobStore blobs_;
};

Status statusOf(const Result<QSqlQuery>& r) { return r.ok() ? okStatus() : Status(r.error()); }

class SqlTransaction final : public StoreTransaction {
public:
    explicit SqlTransaction(Impl& impl) : impl_(impl), blobs_(impl, true) {}
    ~SqlTransaction() override {
        if (!done_) (void)runPlain(impl_, QStringLiteral("ROLLBACK"));
        impl_.inTransaction = false;
        impl_.inWrite = false;
    }
    MG_SQL_READ_METHODS
    const BlobStore& blobs() override { return blobs_; }
    BlobStore& writeBlobs() override { return blobs_; }
    // MG-338
    Result<std::optional<CandidateRecord>> candidate(const CandidateId& id) override { return readCandidate(impl_, id); }
    Result<std::optional<ProposalRecord>> proposal(const ProposalId& id) override { return readProposal(impl_, id); }
    Result<std::vector<DecisionRecord>> decisions(std::size_t limit) override { return readDecisions(impl_, limit); }
    // MG-339
    Result<std::optional<AttemptRecord>> attempt(const AttemptId& id) override { return readAttempt(impl_, id); }
    Result<std::vector<AttemptRecord>> attempts(std::optional<DispatchState> state, std::size_t limit) override {
        return readAttempts(impl_, state, limit);
    }
    // MG-340
    Result<std::optional<JournalEntry>> journalEntry(const AttemptId& id) override { return readJournalEntry(impl_, id); }
    Result<std::optional<JournalEntry>> journalEntryForProviderAttempt(const ProviderAttemptId& id) override {  // MG-2529
        auto q = runSql(impl_, "SELECT attempt_id FROM request_journal WHERE provider_attempt_id = ? LIMIT 1", {text(id.str())});
        if (!q.ok()) return q.error();
        if (!q.value().next()) return std::optional<JournalEntry>{};
        auto aid = idOf<IdKind::Attempt>(q.value().value(0));
        if (!aid.ok()) return aid.error();
        return readJournalEntry(impl_, aid.value());
    }
    Result<std::vector<AttemptRecord>> attemptsForSession(const SessionId& session) override { return readAttemptsForSession(impl_, session); }
    Status insertJournalEntry(const JournalEntry& e) override {
        if (done_) return closed();
        return statusOf(runSql(impl_,
                               "INSERT INTO request_journal (attempt_id, billable, request_digest, retry_of, dispatched_at, response_state, "
                               "resolution, resolved_by, created_at, updated_at, provider_attempt_id) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
                               journalValues(e, false)));
    }
    Status updateJournalEntry(const JournalEntry& e) override {
        if (done_) return closed();
        auto q = runSql(impl_,
                        "UPDATE request_journal SET billable = ?, request_digest = ?, retry_of = ?, dispatched_at = ?, response_state = ?, "
                        "resolution = ?, resolved_by = ?, created_at = ?, updated_at = ?, provider_attempt_id = ? WHERE attempt_id = ?",
                        journalValues(e, true));
        if (!q.ok()) return q.error();
        if (q.value().numRowsAffected() != 1) return Status::fail("ws.store.constraint", "no journal entry for " + e.attempt.str());
        return okStatus();
    }
    Result<std::optional<CandidateRecord>> candidateForAttempt(const AttemptId& id) override { return readCandidateForAttempt(impl_, id); }
    Result<std::vector<ProposalRecord>> proposals(std::optional<ProposalStatus> status, std::size_t limit) override {
        return readProposals(impl_, status, limit);
    }
    Status insertAttempt(const AttemptRecord& a) override {
        if (done_) return closed();
        return statusOf(runSql(impl_,
                               "INSERT INTO attempts (id, task_id, dispatch_state, reserved_budget_micros, usage_known, input_tokens, "
                               "output_tokens, cost_micros, response_hash, created_at, updated_at) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
                               {text(a.id.str()), text(a.task.str()), text(std::string(dispatchStateName(a.state))),
                                integer(a.reservedBudgetMicros), integer(a.usage.known ? 1 : 0), optInt(a.usage.inputTokens),
                                optInt(a.usage.outputTokens), optInt(a.usage.costMicros), optText(a.responseHash), timeText(a.createdAt),
                                timeText(a.updatedAt)}));
    }
    Status transitionAttempt(const AttemptId& id, DispatchState expected, DispatchState next, const Usage& usage,
                             const std::optional<std::string>& responseHash, UtcTime at) override {
        if (done_) return closed();
        auto q = runSql(impl_,
                        "UPDATE attempts SET dispatch_state = ?, usage_known = ?, input_tokens = ?, output_tokens = ?, cost_micros = ?, "
                        "response_hash = COALESCE(?, response_hash), updated_at = ? WHERE id = ? AND dispatch_state = ?",
                        {text(std::string(dispatchStateName(next))), integer(usage.known ? 1 : 0), optInt(usage.inputTokens),
                         optInt(usage.outputTokens), optInt(usage.costMicros), optText(responseHash), timeText(at), text(id.str()),
                         text(std::string(dispatchStateName(expected)))});
        if (!q.ok()) return q.error();
        if (q.value().numRowsAffected() != 1)
            return Status::fail("ws.store.constraint", "attempt is missing or not " + std::string(dispatchStateName(expected)));
        return okStatus();
    }
    Status setTaskStatus(const TaskId& id, TaskStatus status, const std::string& reason, UtcTime at) override {
        if (done_) return closed();
        auto q = runSql(impl_, "UPDATE tasks SET status = ?, reason = ?, updated_at = ? WHERE id = ?",
                        {text(std::string(taskStatusName(status))), text(reason), timeText(at), text(id.str())});
        if (!q.ok()) return q.error();
        if (q.value().numRowsAffected() != 1) return Status::fail("ws.store.constraint", "unknown task " + id.str());
        return okStatus();
    }
    Status insertCandidate(const CandidateRecord& c) override {
        if (done_) return closed();
        return statusOf(runSql(impl_,
                               "INSERT INTO candidates (id, task_id, attempt_id, base_revision, result_hash, patch_hash, validation, metrics, "
                               "provenance, created_at) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
                               {text(c.id.str()), text(c.task.str()), optText(c.attempt ? std::optional<std::string>(c.attempt->str()) : std::nullopt),
                                text(c.baseRevision.str()), text(c.resultHash), optText(c.patchHash),
                                text(std::string(candidateValidationName(c.validation))), text(c.metrics), text(c.provenance),
                                timeText(c.createdAt)}));
    }
    Status insertProposal(const ProposalRecord& p) override {
        if (done_) return closed();
        return statusOf(runSql(impl_, "INSERT INTO proposals (id, candidate_id, status, created_at, updated_at) VALUES (?, ?, ?, ?, ?)",
                               {text(p.id.str()), text(p.candidate.str()), text(std::string(proposalStatusName(p.status))),
                                timeText(p.createdAt), timeText(p.updatedAt)}));
    }
    Status insertDecision(const DecisionRecord& d) override {
        if (done_) return closed();
        return statusOf(runSql(impl_,
                               "INSERT INTO decisions (id, kind, proposal_id, base_revision, result_revision, actor, rationale, created_at) "
                               "VALUES (?, ?, ?, ?, ?, ?, ?, ?)",
                               {text(d.id.str()), text(std::string(decisionKindName(d.kind))),
                                optText(d.proposal ? std::optional<std::string>(d.proposal->str()) : std::nullopt), text(d.baseRevision.str()),
                                optText(d.resultRevision ? std::optional<std::string>(d.resultRevision->str()) : std::nullopt), text(d.actor),
                                text(d.rationale), timeText(d.createdAt)}));
    }
    Status setProposalStatus(const ProposalId& id, ProposalStatus expected, ProposalStatus next, UtcTime at) override {
        if (done_) return closed();
        auto q = runSql(impl_, "UPDATE proposals SET status = ?, updated_at = ? WHERE id = ? AND status = ?",
                        {text(std::string(proposalStatusName(next))), timeText(at), text(id.str()),
                         text(std::string(proposalStatusName(expected)))});
        if (!q.ok()) return q.error();
        if (q.value().numRowsAffected() != 1)
            return Status::fail("ws.store.constraint", "proposal is missing or not " + std::string(proposalStatusName(expected)));
        return okStatus();
    }

    Status insertWorkspace(const WorkspaceRecord& w) override {
        if (done_) return closed();
        return statusOf(runSql(impl_,
                               "INSERT INTO workspace (singleton, uuid, schema_version, title, created_at, app_version) "
                               "VALUES (1, ?, ?, ?, ?, ?)",
                               {text(w.id.str()), integer(w.schemaVersion), text(w.title), timeText(w.createdAt), text(w.appVersion)}));
    }
    Status insertBranch(const BranchRecord& b) override {
        if (done_) return closed();
        return statusOf(runSql(impl_,
                               "INSERT INTO branches (id, name, head_revision, forked_from, kind, archived, created_at) "
                               "VALUES (?, ?, ?, ?, ?, ?, ?)",
                               {text(b.id.str()), text(b.name), optText(b.head ? std::optional<std::string>(b.head->str()) : std::nullopt),
                                optText(b.forkedFrom ? std::optional<std::string>(b.forkedFrom->str()) : std::nullopt),
                                text(std::string(branchKindName(b.kind))), integer(b.archived ? 1 : 0), timeText(b.createdAt)}));
    }
    Status setBranchHead(const BranchId& branch, const RevisionId& head) override {
        if (done_) return closed();
        // MG-377: no destructive rewrite - a head only advances to itself or a descendant (direct child fast path, then
        // a recursive ancestor walk over revision_parents).
        auto cur = runSql(impl_, "SELECT head_revision FROM branches WHERE id = ?", {text(branch.str())});
        if (!cur.ok()) return cur.error();
        if (!cur.value().next()) return Status::fail("ws.store.constraint", "unknown branch " + branch.str());
        if (!cur.value().value(0).isNull()) {
            const std::string old = str(cur.value().value(0));
            if (old != head.str()) {
                auto direct = runSql(impl_, "SELECT 1 FROM revision_parents WHERE revision_id = ? AND parent_id = ?",
                                     {text(head.str()), text(old)});
                if (!direct.ok()) return direct.error();
                if (!direct.value().next()) {
                    auto anc = runSql(impl_,
                                      "WITH RECURSIVE anc(id) AS (SELECT ? UNION SELECT p.parent_id FROM revision_parents p "
                                      "JOIN anc ON p.revision_id = anc.id) SELECT 1 FROM anc WHERE id = ? LIMIT 1",
                                      {text(head.str()), text(old)});
                    if (!anc.ok()) return anc.error();
                    if (!anc.value().next())
                        return Status::fail("ws.store.constraint", "a branch head may only advance to a descendant of " + old);
                }
            }
        }
        auto q = runSql(impl_, "UPDATE branches SET head_revision = ? WHERE id = ?", {text(head.str()), text(branch.str())});
        if (!q.ok()) return q.error();
        if (q.value().numRowsAffected() != 1) return Status::fail("ws.store.constraint", "unknown branch " + branch.str());
        return okStatus();
    }
    Status insertRevision(const RevisionRecord& r) override {
        if (done_) return closed();
        if (r.parents.size() > 8) return Status::fail("ws.store.constraint", "a revision has at most 8 parents");
        auto max = readMaxSequence(impl_);
        if (!max.ok()) return max.error();
        if (r.sequence <= max.value()) return Status::fail("ws.store.constraint", "revision sequence must increase");
        auto ins = runSql(impl_,
                          "INSERT INTO revisions (id, sequence, branch_id, envelope_hash, score_hash, plan_state, plan_hash, "
                          "constraint_hash, lock_hash, author, reason, scope, created_at, engine_version, build_compiler, build_fp_mode, build_type) "
                          "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
                          {text(r.id.str()), integer(static_cast<long long>(r.sequence)), text(r.branch.str()), text(r.envelopeHash),
                           text(r.scoreHash), text(std::string(planStateName(r.planState))), optText(r.planHash), text(r.constraintHash),
                           text(r.lockHash), text(r.author), text(r.reason), text(r.scope), timeText(r.createdAt), optText(r.engineVersion),
                           text(r.buildCompiler), text(r.buildFpMode), text(r.buildType)});
        if (!ins.ok()) return ins.error();
        for (std::size_t i = 0; i < r.parents.size(); ++i) {
            auto p = runSql(impl_, "INSERT INTO revision_parents (revision_id, ordinal, parent_id) VALUES (?, ?, ?)",
                            {text(r.id.str()), integer(static_cast<long long>(i)), text(r.parents[i].str())});
            if (!p.ok()) return p.error();
        }
        return okStatus();
    }
    Status insertCheckpoint(const CheckpointRecord& c) override {
        if (done_) return closed();
        return statusOf(runSql(impl_,
                               "INSERT INTO checkpoints (id, branch_id, revision_id, session_id, draft_hash, reason, created_at) "
                               "VALUES (?, ?, ?, ?, ?, ?, ?)",
                               {text(c.id.str()), text(c.branch.str()), text(c.revision.str()),
                                optText(c.session ? std::optional<std::string>(c.session->str()) : std::nullopt), optText(c.draftHash),
                                text(std::string(checkpointReasonName(c.reason))), timeText(c.createdAt)}));
    }
    Status appendEvent(const EventRecord& e) override {
        if (done_) return closed();
        return statusOf(runSql(impl_, "INSERT INTO events (id, kind, subject, payload, created_at) VALUES (?, ?, ?, ?, ?)",
                               {text(e.id.str()), text(e.kind), optText(e.subject), text(e.payload), timeText(e.createdAt)}));
    }
    Status insertProviderBudget(const ProviderBudgetRecord& b) override {
        if (done_) return closed();
        return statusOf(runSql(impl_,
                               "INSERT INTO provider_budgets (id, kind, parent_id, session_label, role, max_requests, max_input_tokens, "
                               "max_output_tokens, max_cost_micros, currency, created_at, max_call_cost_micros, breaker_threshold) "
                               "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
                               {text(b.id.str()), text(std::string(budgetKindName(b.kind))),
                                optText(b.parent ? std::optional<std::string>(b.parent->str()) : std::nullopt), text(b.sessionLabel),
                                optText(b.role.empty() ? std::nullopt : std::optional<std::string>(b.role)), integer(b.limits.maxRequests),
                                integer(b.limits.maxInputTokens), integer(b.limits.maxOutputTokens), integer(b.limits.maxCostMicros),
                                text(b.limits.currency), timeText(b.createdAt), optInt(b.maxCallCostMicros),
                                optInt(b.breakerThreshold ? std::optional<std::int64_t>(*b.breakerThreshold) : std::nullopt)}));
    }
    Status updateProviderBudgetGuards(const ProviderBudgetRecord& b) override {  // MG-2529
        if (done_) return closed();
        auto q = runSql(impl_, "UPDATE provider_budgets SET max_call_cost_micros = ?, breaker_threshold = ? WHERE id = ?",
                        {optInt(b.maxCallCostMicros),
                         optInt(b.breakerThreshold ? std::optional<std::int64_t>(*b.breakerThreshold) : std::nullopt), text(b.id.str())});
        if (!q.ok()) return q.error();
        if (q.value().numRowsAffected() != 1) return Status::fail("ws.store.constraint", "unknown provider budget " + b.id.str());
        return okStatus();
    }
    Status insertProviderAttempt(const ProviderAttemptRecord& a) override {
        if (done_) return closed();
        return statusOf(runSql(impl_,
                               "INSERT INTO provider_attempts (id, session_budget_id, role_budget_id, role, provider_profile, model, state, "
                               "dispatched, reserved_input_tokens, reserved_output_tokens, reserved_cost_micros, usage_known, input_tokens, "
                               "output_tokens, cost_micros, overrun, failure_code, created_at, updated_at, retained_context_tokens) "
                               "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
                               {text(a.id.str()), text(a.sessionBudget.str()),
                                optText(a.roleBudget ? std::optional<std::string>(a.roleBudget->str()) : std::nullopt), text(a.role),
                                text(a.providerProfile), text(a.model), text(std::string(attemptStateName(a.state))),
                                integer(a.dispatched ? 1 : 0), integer(a.reservedInputTokens), integer(a.reservedOutputTokens),
                                optInt(a.reservedCostMicros), integer(a.usageKnown ? 1 : 0), optInt(a.inputTokens), optInt(a.outputTokens),
                                optInt(a.costMicros), integer(a.overrun ? 1 : 0), text(a.failureCode), timeText(a.createdAt),
                                timeText(a.updatedAt), integer(a.retainedContextTokens)}));
    }
    Status updateProviderAttempt(const ProviderAttemptRecord& a) override {
        if (done_) return closed();
        auto q = runSql(impl_,
                        "UPDATE provider_attempts SET state = ?, dispatched = ?, usage_known = ?, input_tokens = ?, output_tokens = ?, "
                        "cost_micros = ?, overrun = ?, failure_code = ?, updated_at = ? WHERE id = ?",
                        {text(std::string(attemptStateName(a.state))), integer(a.dispatched ? 1 : 0), integer(a.usageKnown ? 1 : 0),
                         optInt(a.inputTokens), optInt(a.outputTokens), optInt(a.costMicros), integer(a.overrun ? 1 : 0),
                         text(a.failureCode), timeText(a.updatedAt), text(a.id.str())});
        if (!q.ok()) return q.error();
        if (q.value().numRowsAffected() != 1) return Status::fail("ws.store.constraint", "unknown provider attempt " + a.id.str());
        return okStatus();
    }
    Result<std::int64_t> appendProviderAudit(const ProviderAuditRecord& e) override {
        if (done_) return closed().error();
        // MG-1718: chain to the last chained row (genesis when none), inside this store's write transaction.
        auto last = runSql(impl_, "SELECT chain_hash FROM provider_audit WHERE chain_hash IS NOT NULL ORDER BY seq DESC LIMIT 1");
        if (!last.ok()) return last.error();
        const std::string prev = last.value().next() ? str(last.value().value(0)) : std::string(kAuditChainGenesis);
        const std::string chain = auditChainHash(prev, e);
        auto next = nextAuditSeqAfterErase();  // MG-4207
        if (!next.ok()) return next.error();
        auto q = runSql(impl_,
                        "INSERT INTO provider_audit (seq, attempt_id, session_label, role, provider_profile, provider_name, provider_kind, mock, "
                        "model, request_id, schema_hash, request_hash, response_hash, tools, stop_reason, outcome, failure_kind, "
                        "failure_code, http_status, usage_known, input_tokens, output_tokens, created_at, chain_hash) "
                        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
                        {optInt(next.value()), optText(e.attempt ? std::optional<std::string>(e.attempt->str()) : std::nullopt), text(e.sessionLabel), text(e.role),
                         text(e.providerProfile), text(e.providerName), text(e.providerKind), integer(e.mock ? 1 : 0), text(e.model),
                         text(e.requestId), text(e.schemaHash), text(e.requestHash), optText(e.responseHash), text(toolsJson(e.tools)),
                         text(e.stopReason), text(std::string(e.outcome == AuditOutcome::Completed ? "completed"
                                                              : e.outcome == AuditOutcome::Refused ? "refused"
                                                                                                    : "failed")),
                         text(e.failureKind), text(e.failureCode), integer(e.httpStatus), integer(e.usageKnown ? 1 : 0), optInt(e.inputTokens),
                         optInt(e.outputTokens), timeText(e.createdAt), text(chain)});
        if (!q.ok()) return q.error();
        return static_cast<std::int64_t>(q.value().lastInsertId().toLongLong());
    }
    Status linkProviderAudit(std::int64_t seq, const ResultLink& link, UtcTime at) override {
        if (done_) return closed();
        // MG-1718: a chained row also gets its link value; an unchained (pre-0011) row stays unchained.
        std::optional<std::string> linkHash;
        auto row = readAudit(impl_, seq);
        if (!row.ok()) return row.error();
        if (row.value() && row.value()->chainHash) {
            ProviderAuditRecord linked = *row.value();
            linked.resultHash = link.resultHash;
            linked.candidate = link.candidate;
            linked.revision = link.revision;
            linked.linkedAt = at;
            linkHash = auditLinkHash(*linked.chainHash, linked);
        }
        auto q = runSql(impl_,
                        "UPDATE provider_audit SET result_hash = ?, candidate_id = ?, revision_id = ?, linked_at = ?, link_hash = ? "
                        "WHERE seq = ? AND result_hash IS NULL",
                        {text(link.resultHash), optText(link.candidate ? std::optional<std::string>(link.candidate->str()) : std::nullopt),
                         optText(link.revision ? std::optional<std::string>(link.revision->str()) : std::nullopt), timeText(at),
                         optText(linkHash), integer(seq)});
        if (!q.ok()) return q.error();
        if (q.value().numRowsAffected() != 1) return Status::fail("ws.store.constraint", "audit row missing or already linked");
        return okStatus();
    }
    // MG-4207. The last number is kept as a view preference, because SQLite would start again at 1 in an empty table.
    Status eraseProviderAudit(UtcTime at) override {
        if (done_) return closed();
        auto last = runSql(impl_, "SELECT max(seq) FROM provider_audit");
        if (!last.ok()) return last.error();
        if (last.value().next() && !last.value().value(0).isNull()) {
            const std::string seq = std::to_string(last.value().value(0).toLongLong());
            if (auto s = putViewPreference(kExchangeRecordsScope, kExchangeRecordsLastKey, seq, at); !s.ok()) return s;
        }
        if (auto s = statusOf(runSql(impl_, "DELETE FROM provider_audit")); !s.ok()) return s;
        return statusOf(runSql(impl_, "DELETE FROM events WHERE kind = ?", {text(std::string(kAuditBuildEvent))}));
    }
    Status putViewPreference(std::string_view scope, std::string_view key, std::string_view value, UtcTime at) override {
        if (done_) return closed();
        // One UPSERT on the (scope, key) primary key (S764); the schema's CHECKs enforce the column limits.
        return statusOf(runSql(impl_,
                               "INSERT INTO view_preferences (scope, key, value, updated_at) VALUES (?, ?, ?, ?) "
                               "ON CONFLICT (scope, key) DO UPDATE SET value = excluded.value, updated_at = excluded.updated_at",
                               {text(std::string(scope)), text(std::string(key)), text(std::string(value)), timeText(at)}));
    }
    Status putTranscriptSettings(const TranscriptSettingsRecord& t) override {
        if (done_) return closed();
        return statusOf(runSql(impl_,
                               "INSERT INTO transcript_settings (singleton, enabled, retention_days, updated_at) VALUES (1, ?, ?, ?) "
                               "ON CONFLICT (singleton) DO UPDATE SET enabled = excluded.enabled, retention_days = excluded.retention_days, "
                               "updated_at = excluded.updated_at",
                               {integer(t.enabled ? 1 : 0), integer(t.retentionDays), timeText(t.updatedAt)}));
    }
    Result<std::int64_t> insertTranscript(const ProviderTranscriptRecord& t) override {
        if (done_) return closed().error();
        auto q = runSql(impl_,
                        "INSERT INTO provider_transcripts (audit_seq, scheme, ciphertext, ciphertext_sha256, plaintext_bytes, created_at, "
                        "expires_at) VALUES (?, ?, ?, ?, ?, ?, ?)",
                        {integer(t.info.auditSeq), text(t.info.scheme),
                         QVariant(QByteArray(t.ciphertext.data(), static_cast<qsizetype>(t.ciphertext.size()))), text(t.info.cipherSha256),
                         integer(t.info.plaintextBytes), timeText(t.info.createdAt), timeText(t.info.expiresAt)});
        if (!q.ok()) return q.error();
        return static_cast<std::int64_t>(q.value().lastInsertId().toLongLong());
    }
    // MG-338/MG-359: bound parameters only; foreign keys and CHECKs are enforced by the schema.
    Status insertSession(const WorkspaceSessionRecord& r) override {
        if (done_) return closed();
        return statusOf(runSql(impl_,
                               "INSERT INTO sessions (id, branch_id, mode, brief_hash, policy, status, created_at, updated_at) "
                               "VALUES (?, ?, ?, ?, ?, ?, ?, ?)",
                               {text(r.id.str()), text(r.branch.str()), text(std::string(sessionModeName(r.mode))), optText(r.briefHash),
                                text(r.policy), text(std::string(sessionStatusName(r.status))), timeText(r.createdAt), timeText(r.updatedAt)}));
    }
    Status updateSession(const WorkspaceSessionRecord& r) override {
        if (done_) return closed();
        auto q = runSql(impl_, "UPDATE sessions SET mode = ?, brief_hash = ?, policy = ?, status = ?, updated_at = ? WHERE id = ?",
                        {text(std::string(sessionModeName(r.mode))), optText(r.briefHash), text(r.policy),
                         text(std::string(sessionStatusName(r.status))), timeText(r.updatedAt), text(r.id.str())});
        if (!q.ok()) return q.error();
        if (q.value().numRowsAffected() != 1) return Status::fail("ws.store.constraint", "unknown session");
        return okStatus();
    }
    Status insertTask(const TaskRecord& t) override {
        if (done_) return closed();
        return statusOf(runSql(impl_,
                               "INSERT INTO tasks (id, session_id, role, scope, base_revision, read_set, write_set, provider_profile, seed, "
                               "call_budget, status, reason, created_at, updated_at) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
                               {text(t.id.str()), text(t.session.str()), text(t.role), text(t.scope), text(t.baseRevision.str()), text(t.readSet),
                                text(t.writeSet), text(t.providerProfile), integer(t.seed), integer(t.callBudget),
                                text(std::string(taskStatusName(t.status))), text(t.reason), timeText(t.createdAt), timeText(t.updatedAt)}));
    }
    Status updateTask(const TaskRecord& t) override {
        if (done_) return closed();
        auto q = runSql(impl_,
                        "UPDATE tasks SET role = ?, scope = ?, base_revision = ?, read_set = ?, write_set = ?, provider_profile = ?, seed = ?, "
                        "call_budget = ?, status = ?, reason = ?, updated_at = ? WHERE id = ? AND session_id = ?",
                        {text(t.role), text(t.scope), text(t.baseRevision.str()), text(t.readSet), text(t.writeSet), text(t.providerProfile),
                         integer(t.seed), integer(t.callBudget), text(std::string(taskStatusName(t.status))), text(t.reason), timeText(t.updatedAt), text(t.id.str()),
                         text(t.session.str())});
        if (!q.ok()) return q.error();
        if (q.value().numRowsAffected() != 1) return Status::fail("ws.store.constraint", "unknown task");
        return okStatus();
    }
    Status insertTaskDependency(const TaskDependencyRow& d) override {
        if (done_) return closed();
        return statusOf(runSql(impl_, "INSERT INTO task_dependencies (task_id, depends_on) VALUES (?, ?)",
                               {text(d.task.str()), text(d.dependsOn.str())}));
    }
    // MG-389 explicit cleanup. Foreign keys (ON DELETE RESTRICT; branch references deferred to commit) refuse any delete
    // of a row that is still referenced; the statements only remove what the service already proved unreferenced.
    Status deleteBranch(const BranchId& id) override {
        if (done_) return closed();
        auto q = runSql(impl_, "DELETE FROM branches WHERE id = ?", {text(id.str())});
        if (!q.ok()) return q.error();
        if (q.value().numRowsAffected() != 1) return Status::fail("ws.store.constraint", "unknown branch " + id.str());
        return okStatus();
    }
    Status deleteRevision(const RevisionId& id) override {
        if (done_) return closed();
        auto child = runSql(impl_, "SELECT 1 FROM revision_parents WHERE parent_id = ? LIMIT 1", {text(id.str())});
        if (!child.ok()) return child.error();
        if (child.value().next()) return Status::fail("ws.store.constraint", "another version has " + id.str() + " as parent");
        // Only the version's own branch may point at it; that pointer is cleared (the branch is removed next in the same
        // transaction). ON DELETE RESTRICT is enforced at once even for deferred keys, hence the order.
        auto other = runSql(impl_,
                            "SELECT 1 FROM branches b JOIN revisions r ON r.id = ? WHERE (b.head_revision = r.id OR b.forked_from = r.id) "
                            "AND b.id <> r.branch_id LIMIT 1",
                            {text(id.str())});
        if (!other.ok()) return other.error();
        if (other.value().next()) return Status::fail("ws.store.constraint", "another branch points at version " + id.str());
        auto own = runSql(impl_,
                          "UPDATE branches SET head_revision = CASE WHEN head_revision = ? THEN NULL ELSE head_revision END, "
                          "forked_from = CASE WHEN forked_from = ? THEN NULL ELSE forked_from END "
                          "WHERE id = (SELECT branch_id FROM revisions WHERE id = ?)",
                          {text(id.str()), text(id.str()), text(id.str())});
        if (!own.ok()) return own.error();
        auto p = runSql(impl_, "DELETE FROM revision_parents WHERE revision_id = ?", {text(id.str())});
        if (!p.ok()) return p.error();
        auto q = runSql(impl_, "DELETE FROM revisions WHERE id = ?", {text(id.str())});
        if (!q.ok()) return q.error();
        if (q.value().numRowsAffected() != 1) return Status::fail("ws.store.constraint", "unknown version " + id.str());
        return okStatus();
    }
    Status deleteBlob(const std::string& hash) override {
        if (done_) return closed();
        auto q = runSql(impl_, "DELETE FROM blobs WHERE hash = ?", {text(hash)});
        if (!q.ok()) return q.error();
        if (q.value().numRowsAffected() != 1) return Status::fail("ws.store.constraint", "unknown content " + hash);
        return okStatus();
    }
    // MG-450: bound parameters only; CHECKs and foreign keys are enforced by migration 0008.
    Result<std::int64_t> insertPrompt(const PromptRecord& r) override {
        if (done_) return closed().error();
        if (r.erasedAt) return Status::fail("ws.store.constraint", "a new prompt cannot be erased").error();
        auto q = runSql(impl_,
                        "INSERT INTO prompt_history (branch_id, revision_id, source, prompt_text, brief_json, created_at, erased_at) "
                        "VALUES (?, ?, ?, ?, ?, ?, NULL)",
                        {text(r.branch.str()), text(r.revision.str()), text(r.source), text(r.promptText), text(r.briefJson), timeText(r.createdAt)});
        if (!q.ok()) return q.error();
        return static_cast<std::int64_t>(q.value().lastInsertId().toLongLong());
    }
    Status erasePrompt(std::int64_t seq, UtcTime at) override {
        if (done_) return closed();
        // Overwrite the text in place first (same length, zero bytes), then clear it and record the erase time;
        // secure_delete zeroes the freed space as well.
        auto z = runSql(impl_,
                        "UPDATE prompt_history SET prompt_text = CAST(zeroblob(length(CAST(prompt_text AS BLOB))) AS TEXT), "
                        "brief_json = CAST(zeroblob(length(CAST(brief_json AS BLOB))) AS TEXT) WHERE seq = ? AND erased_at IS NULL",
                        {integer(seq)});
        if (!z.ok()) return z.error();
        if (z.value().numRowsAffected() != 1) return Status::fail("ws.store.constraint", "unknown or already erased prompt");
        return statusOf(runSql(impl_, "UPDATE prompt_history SET prompt_text = '', brief_json = '', erased_at = ? WHERE seq = ?",
                               {timeText(at), integer(seq)}));
    }
    Status eraseTranscript(std::int64_t seq) override {
        if (done_) return closed();
        // Overwrite first (secure_delete then zeroes the freed pages as well), then delete.
        auto z = runSql(impl_, "UPDATE provider_transcripts SET ciphertext = zeroblob(length(ciphertext)) WHERE seq = ?", {integer(seq)});
        if (!z.ok()) return z.error();
        if (z.value().numRowsAffected() != 1) return Status::fail("ws.store.constraint", "unknown transcript");
        return statusOf(runSql(impl_, "DELETE FROM provider_transcripts WHERE seq = ?", {integer(seq)}));
    }
    Status commit() override {
        if (done_) return closed();
        done_ = true;
        auto s = runPlain(impl_, QStringLiteral("COMMIT"));
        if (!s.ok()) {
            (void)runPlain(impl_, QStringLiteral("ROLLBACK"));
            impl_.inWrite = false;
            return s;
        }
        impl_.inWrite = false;
        return okStatus();
    }

private:
    static Status closed() { return Status::fail("ws.store.closed", "transaction already finished"); }
    // The number of the first audit row after eraseProviderAudit; no value: SQLite's own next number is right.
    Result<std::optional<std::int64_t>> nextAuditSeqAfterErase() {
        auto q = runSql(impl_, "SELECT value FROM view_preferences WHERE scope = ? AND key = ? AND NOT EXISTS (SELECT 1 FROM provider_audit)",
                        {text(kExchangeRecordsScope), text(kExchangeRecordsLastKey)});
        if (!q.ok()) return q.error();
        if (!q.value().next()) return std::optional<std::int64_t>{};
        return std::optional<std::int64_t>(q.value().value(0).toLongLong() + 1);
    }
    Impl& impl_;
    SqlBlobStore blobs_;
    bool done_ = false;
};

#undef MG_SQL_READ_METHODS

Result<int> pragmaInt(const Impl& impl, const char* sql) {
    auto q = runSql(impl, sql);
    if (!q.ok()) return q.error();
    if (!q.value().next()) return Result<int>::fail("ws.store.pragma", std::string("no value for ") + sql);
    return q.value().value(0).toInt();
}
Result<std::string> pragmaText(const Impl& impl, const char* sql) {
    auto q = runSql(impl, sql);
    if (!q.ok()) return q.error();
    if (!q.value().next()) return Result<std::string>::fail("ws.store.pragma", std::string("no value for ") + sql);
    return str(q.value().value(0));
}

std::atomic<unsigned> g_connectionCounter{0};

// MG-4167: the songs this process has open through the engine (every connection except an unchangeable read-only
// fallback, which holds no locks), counted by canonical path. On Linux closing any handle of a file drops every
// record lock the process holds on that file (on macOS it depends on the SQLite Qt uses), so nothing may open such a song
// with plain file functions: the writer's shared lock would be gone, and another program closing the song would take
// itself for the last user and delete the journal helper files (the next save is then lost). walWithoutSidecars asks
// here before reading a header.
std::mutex g_openSongsMutex;
std::map<QString, int> g_openSongs;
QString openSongKey(const QString& path) {
    const QFileInfo info(path);
    QString key = info.canonicalFilePath();
    if (key.isEmpty()) key = info.absoluteFilePath();
#if defined(_WIN32) || defined(__APPLE__)
    key = key.toLower();  // the default file systems there ignore letter case
#endif
    return key;
}
void addOpenSong(const QString& key) {
    std::lock_guard<std::mutex> lock(g_openSongsMutex);
    ++g_openSongs[key];
}
void removeOpenSong(QString& key) {
    if (key.isEmpty()) return;
    std::lock_guard<std::mutex> lock(g_openSongsMutex);
    const auto it = g_openSongs.find(key);
    if (it != g_openSongs.end() && --it->second <= 0) g_openSongs.erase(it);
    key.clear();
}
constexpr long long kJournalSizeLimit = 64LL * 1024 * 1024;  // MG-344 (= mg::ws::kJournalSizeLimitBytes)

std::int64_t walFileBytes(const Impl& impl) {
    QFileInfo f(impl.path + QStringLiteral("-wal"));
    return f.exists() ? static_cast<std::int64_t>(f.size()) : 0;
}

// MG-4947: whether the upgrade steps recorded in the file are exactly this program's own up to format `schema`.
Result<bool> recordedStepsMatch(const Impl& impl, int schema) {
    auto q = runSql(impl, "SELECT version, sha256 FROM schema_migrations ORDER BY version");
    if (!q.ok()) return q.error();
    std::vector<std::pair<int, std::string>> recorded, expected;
    while (q.value().next()) recorded.emplace_back(q.value().value(0).toInt(), str(q.value().value(1)));
    if (q.value().lastError().isValid()) return mapError(q.value().lastError(), "the record of earlier upgrades could not be read");
    for (const auto& m : migrations())
        if (m.version <= schema) expected.emplace_back(m.version, std::string(m.sha256));
    return recorded == expected;
}

// MG-4947: why a song whose recorded upgrade steps were altered is not upgraded.
Error alteredStepsError(int schema) {
    return {"ws.schema.pin", "the record of earlier upgrades in this song was changed: it does not match format " + std::to_string(schema) +
                                 ". The song was not upgraded; nothing was changed. Restore a backup into a new workspace"};
}

// MG-4961: why a damaged song of an older format is not upgraded: what is damaged (the first three findings) and the way out.
std::string damagedOlderText(int schema, const std::vector<std::string>& problems) {
    std::string found;
    for (std::size_t i = 0; i < problems.size() && i < 3; ++i) found += (i ? "; " : "") + problems[i];
    if (problems.size() > 3) found += "; and " + std::to_string(problems.size() - 3) + " more, which midigenesis_ws validate lists";
    return "the song file is damaged (" + found + ") and has an older format (" + std::to_string(schema) +
           "), so it was neither upgraded nor changed. Keep it as it is and restore a backup into a new workspace: "
           "midigenesis_ws restore BACKUP_FOLDER --into NEWDIR, or in the studio File > Restore Backup as New Workspace. "
           "Without a backup, midigenesis_ws export DIR --out FILE.mid can still take out what is readable";
}

// Applies pending migrations atomically and verifies the recorded migration hashes.
Status migrate(Impl& impl, int userVersion,
               const std::function<std::optional<Error>(int version, int statementIndex)>& hook = {}) {
    auto plan = planMigrations(userVersion);
    if (!plan.ok()) return plan.error();
    if (!plan.value().empty()) {
        if (impl.readOnly) return Status::fail("ws.store.read_only", "the workspace needs a schema upgrade, which a read-only open cannot apply");
        if (auto s = runPlain(impl, QStringLiteral("BEGIN IMMEDIATE")); !s.ok()) return s;
        int statementIndex = 0;  // MG-352: counts every migration statement of this open from 1
        for (const auto& m : plan.value()) {
            for (const auto& stmt : splitSqlStatements(std::string(m.sql))) {
                ++statementIndex;
                if (hook) {
                    if (auto injected = hook(m.version, statementIndex)) {
                        (void)runPlain(impl, QStringLiteral("ROLLBACK"));
                        return *injected;
                    }
                }
                if (auto s = runPlain(impl, QString::fromStdString(stmt)); !s.ok()) {
                    (void)runPlain(impl, QStringLiteral("ROLLBACK"));
                    return s;
                }
            }
            auto rec = runSql(impl, "INSERT INTO schema_migrations (version, name, sha256, applied_at) VALUES (?, ?, ?, ?)",
                              {integer(m.version), text(std::string(m.name)), text(std::string(m.sha256)), timeText(utcNow())});
            if (!rec.ok()) {
                (void)runPlain(impl, QStringLiteral("ROLLBACK"));
                return rec.error();
            }
        }
        if (auto s = runPlain(impl, QStringLiteral("COMMIT")); !s.ok()) {
            (void)runPlain(impl, QStringLiteral("ROLLBACK"));
            return s;
        }
    }
    auto q = runSql(impl, "SELECT version, sha256 FROM schema_migrations ORDER BY version");
    if (!q.ok()) return q.error();
    // MG-340: recorded migrations are matched by version (versions may have gaps) and must be exactly the embedded set.
    const auto& all = migrations();
    std::size_t count = 0;
    while (q.value().next()) {
        const int v = q.value().value(0).toInt();
        ++count;
        const auto it = std::find_if(all.begin(), all.end(), [v](const Migration& m) { return m.version == v; });
        if (it == all.end() || str(q.value().value(1)) != it->sha256)
            return Status::fail("ws.schema.pin", "recorded migration " + std::to_string(v) + " does not match the pinned migration");
    }
    if (count != all.size()) return Status::fail("ws.schema.pin", "recorded migrations do not match the schema version");
    return okStatus();
}

// MG-337: the latest durability.verified event must describe this connection's effective modes. Appended (own
// transaction, before the store is returned) only when it differs or is absent, so identical reopens - e.g. reader
// threads opening their own store - never queue behind the single writer for the write lock.
Status recordDurability(Impl& impl) {
    const std::string payload = durabilityEventPayload(impl.durability);
    auto latest = runSql(impl, "SELECT payload FROM events WHERE kind = ? ORDER BY seq DESC LIMIT 1",
                         {text(std::string(kDurabilityEventKind))});
    if (!latest.ok()) return latest.error();
    if (latest.value().next() && str(latest.value().value(0)) == payload) return okStatus();
    latest.value().finish();
    auto id = processIdGenerator().next<IdKind::Event>();
    if (!id.ok()) return id.error();
    if (auto s = runPlain(impl, QStringLiteral("BEGIN IMMEDIATE")); !s.ok()) return s;
    auto ins = runSql(impl, "INSERT INTO events (id, kind, subject, payload, created_at) VALUES (?, ?, NULL, ?, ?)",
                      {text(id.value().str()), text(std::string(kDurabilityEventKind)), text(payload), timeText(utcNow())});
    if (!ins.ok()) {
        (void)runPlain(impl, QStringLiteral("ROLLBACK"));
        return ins.error();
    }
    if (auto s = runPlain(impl, QStringLiteral("COMMIT")); !s.ok()) {
        (void)runPlain(impl, QStringLiteral("ROLLBACK"));
        return s;
    }
    return okStatus();
}

// MG-352: pre-migration safety copy, taken before any pragma of the open changes the file. The MG-347 snapshot (VACUUM
// INTO a new file, switched to the rollback journal, nothing scrubbed) goes into a staging folder; the copy is checked on
// its own read-only connection (integrity, foreign keys, starting version, application id), hashed, described by an
// mg.migration-backup/1 manifest and published by renaming the staging folder. Messages carry no paths.
Result<MigrationBackupInfo> writeMigrationBackup(SqliteWorkspaceStore& store, const Impl& impl, const SqliteOptions& options,
                                                 int fromVersion) {
    using R = Result<MigrationBackupInfo>;
    namespace fs = std::filesystem;
    const auto refuse = [](const std::string& why) {
        return R::fail("ws.migration.backup", "the safety copy before the schema upgrade failed (" + why + "); the workspace was not changed");
    };
    const fs::path dbPath = pathFromUtf8(impl.path.toUtf8().toStdString());
    const fs::path root = options.migrationBackupRoot.empty() ? dbPath.parent_path() / kMigrationBackupDirectoryName
                                                              : pathFromUtf8(options.migrationBackupRoot);
    std::error_code ec;
    fs::create_directories(root, ec);
    if (ec || !fs::is_directory(root, ec) || fs::is_symlink(root, ec)) return refuse("the folder cannot be created");
    std::random_device rd;
    const UtcTime now = utcNow();
    const std::string name = migrationBackupFolderName(fromVersion, kSchemaVersion, now, rd());
    const fs::path finalDir = root / name;
    const fs::path staging = root / (".staging-" + name);
    if (fs::exists(finalDir, ec) || fs::exists(staging, ec)) return refuse("a folder of that name exists");
    if (!fs::create_directory(staging, ec) || ec) return refuse("the staging folder cannot be created");
    struct Cleanup {
        fs::path p;
        bool armed = true;
        ~Cleanup() {
            if (!armed) return;
            std::error_code e;
            fs::remove_all(p, e);
        }
    } cleanup{staging};
    const fs::path file = staging / kMigrationBackupDatabaseFile;
    // The engine writes one consistent snapshot of the committed state (never a copy of the live file).
    if (auto v = store.snapshotInto(pathToUtf8(file), {}); !v.ok()) return refuse("the snapshot could not be written: " + v.error().code);
    // Check the copy on its own read-only connection.
    {
        const QString conn = QStringLiteral("mg_migration_copy_%1").arg(++g_connectionCounter);
        std::string problem;
        {
            QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), conn);
            const auto copyPath = noFollowOpenText(pathToUtf8(file));
            db.setDatabaseName(copyPath.ok() ? copyPath.value() : QString::fromStdString(pathToUtf8(file)));
            db.setConnectOptions(QStringLiteral("QSQLITE_OPEN_READONLY;QSQLITE_OPEN_NOFOLLOW"));
            if (!copyPath.ok()) {
                problem = "the copy cannot be opened (" + copyPath.error().message + ")";
            } else if (!db.open()) {
                problem = "the copy cannot be opened";
            } else {
                QSqlQuery q(db);
                const auto value = [&](const char* sql) -> QString {
                    if (!q.exec(QString::fromLatin1(sql)) || !q.next()) return QStringLiteral("<error>");
                    return q.value(0).toString();
                };
                if (value("PRAGMA integrity_check") != QStringLiteral("ok")) problem = "the copy failed the integrity check";
                else if (value("SELECT count(*) FROM pragma_foreign_key_check") != QStringLiteral("0")) problem = "the copy has foreign key problems";
                else if (value("PRAGMA user_version").toInt() != fromVersion) problem = "the copy has a different schema version";
                else if (value("PRAGMA application_id").toLongLong() != kApplicationId) problem = "the copy is not a workspace";
                q.finish();
                db.close();
            }
        }
        QSqlDatabase::removeDatabase(conn);
        if (!problem.empty()) return refuse(problem);
    }
    auto hashed = sha256File(pathToUtf8(file));
    if (!hashed.ok()) return refuse("the copy cannot be read back");
    MigrationBackupManifest m;
    m.id = name;
    m.createdAt = now;
    m.fromVersion = fromVersion;
    m.toVersion = kSchemaVersion;
    m.fileSha256 = hashed.value().first;
    m.fileBytes = hashed.value().second;
    {
        std::ofstream out(staging / kMigrationBackupManifestFile, std::ios::binary | std::ios::trunc);
        const std::string json = migrationManifestToJson(m);
        out.write(json.data(), static_cast<std::streamsize>(json.size()));
        out.flush();
        if (!out) return refuse("the manifest cannot be written");
    }
    if (const auto s = platform::renameFolder(staging, finalDir); !s.ok())  // MG-5245
        return refuse("the copy could not be finished: " + s.error().message);
    cleanup.armed = false;
    auto verified = verifyMigrationBackupFolder(pathToUtf8(finalDir));
    if (!verified.ok() || !(verified.value() == m)) {
        // An unverified copy is not kept as if it were one. MG-5245: it loses its final name first, so that no part of it can stay under that.
        if (platform::renameFolder(finalDir, staging).ok()) cleanup.armed = true;
        else fs::remove_all(finalDir, ec);
        return refuse("the published copy does not verify");
    }
    return MigrationBackupInfo{pathToUtf8(finalDir), m};
}

}  // namespace

SqliteWorkspaceStore::SqliteWorkspaceStore(std::unique_ptr<Impl> impl) : impl_(std::move(impl)) {}

SqliteWorkspaceStore::~SqliteWorkspaceStore() {
    if (!impl_ || impl_->closed) return;
    { QSqlDatabase::database(impl_->conn, false).close(); }
    QSqlDatabase::removeDatabase(impl_->conn);
    removeOpenSong(impl_->openKey);  // MG-4167: only after the close, while the locks were still held
}

bool songOpenInThisProcess(const std::string& path) {
    const QString q = QString::fromUtf8(path.c_str(), static_cast<qsizetype>(path.size()));
    if (!QFileInfo::exists(q)) return false;
    const QString key = openSongKey(q);
    std::lock_guard<std::mutex> lock(g_openSongsMutex);
    return g_openSongs.count(key) > 0;
}

namespace {
bool sidecarByName(const QString& q) {
    return QFileInfo::exists(q + QStringLiteral("-wal")) || QFileInfo::exists(q + QStringLiteral("-shm"));
}
bool walHeader(const QString& q) {
    QFile f(q);
    if (!f.open(QIODevice::ReadOnly)) return false;
    const QByteArray head = f.read(100);
    if (head.size() < 20 || !head.startsWith(QByteArrayLiteral("SQLite format 3"))) return false;
    return head[18] == 2 && head[19] == 2;
}
// MG-2784, MG-4167: the file header says write-ahead logging (bytes 18 and 19 are 2) and neither journal helper file
// exists. The helper files are looked at by name first (no file opened), then the open-songs list: the header is read
// with a plain handle only when neither helper file exists and this process does not have the song open, because
// closing that handle would drop this process's locks on it (also right after a writer's open, before its first read,
// when no helper file exists yet).
bool walWithoutSidecars(const std::string& path) {
    const QString q = QString::fromUtf8(path.c_str(), static_cast<qsizetype>(path.size()));
    if (sidecarByName(q)) return false;
    if (songOpenInThisProcess(path)) return false;
    return walHeader(q);
}
// MG-4167 test only: the order before MG-4167 (header first, then the helper files, no open-songs check), the planted
// fault of headerReadFirstForTest.
bool walWithoutSidecarsHeaderFirst(const std::string& path) {
    const QString q = QString::fromUtf8(path.c_str(), static_cast<qsizetype>(path.size()));
    return walHeader(q) && !sidecarByName(q);
}
// MG-2784: the song file's size and last write time (milliseconds), taken before the unchangeable read and compared
// after it: a writer that opened, wrote and closed the song during the read (its helper files gone again) changes them.
struct FileStamp {
    bool ok = false;
    qint64 size = -1;
    qint64 modifiedMs = -1;
    bool operator==(const FileStamp&) const = default;
};
FileStamp fileStamp(const std::string& path) {
    QFileInfo info(QString::fromUtf8(path.c_str(), static_cast<qsizetype>(path.size())));
    info.setCaching(false);
    if (!info.exists()) return {};
    return FileStamp{true, info.size(), info.lastModified(QTimeZone::UTC).toMSecsSinceEpoch()};
}
constexpr const char* kFallbackNotice =
    "The song was opened read-only without its journal helper files; nothing can be changed in this window.";
}  // namespace

std::string_view closeCompactionOutcomeName(CloseCompactionOutcome o) {
    switch (o) {
        case CloseCompactionOutcome::Done: return "done";
        case CloseCompactionOutcome::Deferred: return "deferred";
        case CloseCompactionOutcome::NotApplicable: return "not_applicable";
    }
    return "not_applicable";
}

// Closing a writable connection folds a journal that a killed program left (-wal) into the song file, also when that
// connection wrote nothing. So a song that may be refused is looked at through a read-only connection first.
Result<bool> SqliteWorkspaceStore::lookBeforeUpgrade(const std::string& path, const SqliteOptions& options) {
    SqliteOptions look;
    look.readOnly = true;
    look.integrityCheckOnly = true;
    look.busyTimeoutMs = options.busyTimeoutMs;
    look.duringOlderCheckForTest = options.duringOlderCheckForTest;
    auto store = open(path, look);
    if (!store.ok()) {
        // No file yet, or a rollback journal left by a stop during the switch of the journal mode: only a writable open
        // makes the one and heals the other, so it goes on and checks the song itself.
        const std::string& code = store.error().code;
        if (code == "ws.store.open" || code == "ws.store.permission" || code == "ws.store.io") return false;
        return store.error();
    }
    auto version = pragmaInt(*store.value()->impl_, "PRAGMA user_version");
    if (!version.ok()) return version.error();
    if (!store.value()->schemaPending() || version.value() < 1) return true;
    const int schema = static_cast<int>(version.value());
    auto same = recordedStepsMatch(*store.value()->impl_, schema);
    if (!same.ok() && same.error().code != "ws.store.corrupt") return same.error();  // a destroyed record is damage, found below
    if (same.ok() && !same.value()) return alteredStepsError(schema);
    auto older = store.value()->olderFormat();
    if (!older.ok()) return older.error();
    if (!older->problems.empty()) return Error{"ws.health.corrupt", damagedOlderText(schema, older->problems)};
    return true;
}

Result<std::unique_ptr<SqliteWorkspaceStore>> SqliteWorkspaceStore::open(const std::string& path, SqliteOptions options) {
    if (options.checkBeforeUpgrade && !options.readOnly) {
        auto looked = lookBeforeUpgrade(path, options);
        if (!looked.ok()) return looked.error();
        options.checkBeforeUpgrade = !looked.value();  // the full check is made once
    }
    // MG-4167: the normal open runs first; the song file is looked at only after a read-only open failed. The planted
    // fault (test only) restores the order before MG-4167: the header read with a plain handle before every read-only open.
    if (options.readOnly && options.headerReadFirstForTest) (void)walWithoutSidecarsHeaderFirst(path);
    // MG-2278 (FR-002): no writer is active, so the song is read as unchangeable and no helper file is made; the same checks as the
    // MG-2784 retry below. When they don't hold (a writer came meanwhile), the normal read-only open follows.
    const bool plantedReadOnlyFault = options.simulateMissingSidecarFailureForTest || !options.simulatedReadOnlyOpenFailureForTest.empty() ||
                                      options.headerReadFirstForTest;  // the MG-2784/4167 tests prove the retry below
    if (options.readOnly && options.leaveFolderAsItIs && !plantedReadOnlyFault && walWithoutSidecars(path)) {
        const FileStamp stamp = fileStamp(path);
        if (stamp.ok) {
            auto still = openImpl(path, options, true, false);
            if (still.ok() && walWithoutSidecars(path) && fileStamp(path) == stamp) return still;
        }
    }
    const bool simulate = options.readOnly && options.simulateMissingSidecarFailureForTest &&
                          !sidecarByName(QString::fromUtf8(path.c_str(), static_cast<qsizetype>(path.size())));
    Result<std::unique_ptr<SqliteWorkspaceStore>> first =
        options.readOnly && !options.simulatedReadOnlyOpenFailureForTest.empty()
            ? Result<std::unique_ptr<SqliteWorkspaceStore>>(
                  Error{options.simulatedReadOnlyOpenFailureForTest, "cannot open the workspace database: unable to open database file"})
            : openImpl(path, options, false, simulate);
    if (first.ok() || !options.readOnly) return first;
    const std::string code = first.error().code;
    // ws.store.permission: Apple's SQLite reports a write-ahead file whose helper files it may not create as "unable to
    // open database file" (SQLITE_CANTOPEN). A file that cannot be read at all never gets here: its header cannot be
    // read, so it does not count as a write-ahead file without helper files, and the permission fault is returned.
    if (code != "ws.store.open" && code != "ws.store.io" && code != "ws.store.sql" && code != "ws.store.permission") return first;
    if (!walWithoutSidecars(path)) return first;  // MG-4167: helper files by name, this process's open songs, the header
    // MG-2784: a read-only open of a write-ahead song failed and its journal helper files are missing, so no writer is
    // active: open it as unchangeable (no locks, no helper files). It stays read-only and refuses every write. The
    // helper files are checked again right before the retry and after it: a writer that opened the song meanwhile
    // creates them, and then the first error is returned instead of an unchangeable view. The file's size and last
    // write time must also be the same after the read as before it.
    if (options.beforeReadOnlyFallbackCheckForTest) options.beforeReadOnlyFallbackCheckForTest();
    if (!walWithoutSidecars(path)) return first;
    const FileStamp stamp = fileStamp(path);
    if (!stamp.ok) return first;
    if (options.readOnlyFallbackStartsForTest) options.readOnlyFallbackStartsForTest();
    auto fallback = openImpl(path, options, true, false);
    // MG-4909: the retry read the file, so "older format" and "newer format" are the answer, not the first fault.
    if (!fallback.ok() && fallback.error().code != "ws.store.read_only" && fallback.error().code != "ws.schema.newer") return first;
    if (options.readOnlyFallbackReadDoneForTest) options.readOnlyFallbackReadDoneForTest();
    if (!walWithoutSidecars(path) || !(fileStamp(path) == stamp)) return first;
    return fallback;
}

Result<std::unique_ptr<SqliteWorkspaceStore>> SqliteWorkspaceStore::openImpl(const std::string& path, SqliteOptions options,
                                                                             bool immutable, bool simulateFailure) {
    using R = Result<std::unique_ptr<SqliteWorkspaceStore>>;
    if (options.busyTimeoutMs < 0 || options.busyTimeoutMs > 600000) return R::fail("ws.store.open", "busy timeout must be 0..600000 ms");
    const auto openText = noFollowOpenText(path);
    if (!openText.ok()) return openText.error();
    const QString qpath = openText.value();
    const QFileInfo info(qpath);
    if (info.isSymLink()) return R::fail("ws.store.open", "the workspace database path is a symbolic link");
    if (options.readOnly && !info.exists()) return R::fail("ws.store.open", "workspace database does not exist");

    auto impl = std::make_unique<Impl>();
    impl->conn = QStringLiteral("mg_workspace_%1").arg(++g_connectionCounter);
    impl->owner = std::this_thread::get_id();
    impl->readOnly = options.readOnly;
    impl->busyTimeoutMs = options.busyTimeoutMs;
    impl->readOnlyFallback = immutable;
    impl->duringOlderCheckForTest = options.duringOlderCheckForTest;
    impl->path = qpath;
    // Chore F6-3: -wal/-shm left read-only by a read-only period (POSIX SQLite copies the database's mode bits to the
    // sidecars it creates) get the database's bits back before a writable open; Windows: nothing to do (the seam).
    if (!options.readOnly) (void)mg::platform::restoreSqliteSidecarWriteAccess(pathFromUtf8(qpath.toUtf8().toStdString()));
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), impl->conn);
        QString opts = QStringLiteral("QSQLITE_BUSY_TIMEOUT=%1;QSQLITE_OPEN_NOFOLLOW").arg(options.busyTimeoutMs);
        if (options.readOnly) opts += QStringLiteral(";QSQLITE_OPEN_READONLY");
        if (immutable) {
            const QUrl url = QUrl::fromLocalFile(qpath);
            QString uri = url.toString(QUrl::FullyEncoded);
            if (!url.host().isEmpty()) uri.insert(7, QStringLiteral("//"));  // MG-4856: a network folder; the engine takes no host name
            db.setDatabaseName(uri + QStringLiteral("?mode=ro&immutable=1"));
            opts += QStringLiteral(";QSQLITE_OPEN_URI");
        } else {
            db.setDatabaseName(qpath);
        }
        db.setConnectOptions(opts);
        if (simulateFailure || !db.open()) {
            Error e = simulateFailure ? Error{"ws.store.open", "cannot open the workspace database: unable to open database file"}
                                      : mapError(db.lastError(), "cannot open the workspace database");
            if (e.code == "ws.store.sql") e.code = "ws.store.open";
            db = QSqlDatabase();
            QSqlDatabase::removeDatabase(impl->conn);
            return e;
        }
    }
    // MG-4167: counted from the open (before the engine's first lock) until the close; an unchangeable open holds no locks.
    if (!immutable) {
        impl->openKey = openSongKey(qpath);
        addOpenSong(impl->openKey);
    }
    impl->closeCompactionRemovalHook = options.closeCompactionRemovalForTest;
    std::unique_ptr<SqliteWorkspaceStore> store(new SqliteWorkspaceStore(std::move(impl)));
    Impl& im = *store->impl_;

    auto version = pragmaText(im, "SELECT sqlite_version()");
    if (!version.ok()) return version.error();
    if (versionNumber(version.value()) < versionNumber(kMinSqliteVersion))
        return R::fail("ws.store.engine", "SQLite " + version.value() + " is older than the required " + kMinSqliteVersion);

    // Identify the file before changing anything in it.
    auto tables = pragmaInt(im, "SELECT count(*) FROM sqlite_schema");
    if (!tables.ok()) return tables.error();
    auto appId = pragmaInt(im, "PRAGMA application_id");
    auto userVersion = pragmaInt(im, "PRAGMA user_version");
    if (!appId.ok()) return appId.error();
    if (!userVersion.ok()) return userVersion.error();
    if (tables.value() > 0 && appId.value() != kApplicationId)
        return R::fail("ws.store.not_workspace", "the file is a database of another application");
    if (options.integrityCheckOnly && !options.readOnly)
        return R::fail("ws.store.invalid", "an integrity-check-only open must be read-only");
    if (tables.value() == 0 && options.integrityCheckOnly) im.schemaPending = true;  // MG-4049: nothing to check yet
    else if (tables.value() == 0 && options.readOnly) return R::fail("ws.store.not_workspace", "the file holds no workspace");
    if (userVersion.value() > kSchemaVersion)
        return R::fail("ws.schema.newer", "workspace schema " + std::to_string(userVersion.value()) + " was written by a newer MidiGenesis");
    // MG-352: an existing workspace at an older schema gets a verified safety copy of its unchanged state before this
    // open changes anything (journal mode, limits, rows); a read-only open cannot upgrade and writes nothing.
    {
        auto state = classifySchema(tables.value(), userVersion.value());
        if (!state.ok()) return state.error();
        if (state.value() == SchemaState::Upgrade && options.integrityCheckOnly) {
            im.schemaPending = true;  // MG-4049: checked as it is; the real open upgrades it after its safety copy
        } else if (state.value() == SchemaState::Upgrade) {
            if (options.readOnly)
                return R::fail("ws.store.read_only", "the song has an older format (" + std::to_string(userVersion.value()) + "; this program uses " +
                                                         std::to_string(kSchemaVersion) +
                                                         ") and needs a schema upgrade, which reading cannot make. Open it once in the studio, or "
                                                         "run a command that writes to it, for example midigenesis_ws backup DIR; a safety copy "
                                                         "is made first");
            if (auto plan = planMigrations(userVersion.value()); !plan.ok()) return plan.error();
            // MG-4947: compared before the safety copy and the first step. Compared only afterwards, the song was already
            // changed when the open was refused, and no program could open it again.
            auto same = recordedStepsMatch(im, userVersion.value());
            if (!same.ok()) return same.error();
            if (!same.value()) return alteredStepsError(static_cast<int>(userVersion.value()));
            if (options.checkBeforeUpgrade) {  // MG-4961: nothing is written into a damaged song, and its upgrade is a write
                im.schemaPending = true;
                auto older = store->olderFormat();
                im.schemaPending = false;
                if (!older.ok()) return older.error();
                if (!older->problems.empty()) return R::fail("ws.health.corrupt", damagedOlderText(userVersion.value(), older->problems));
            }
            if (options.safetyCopy) {
                auto copy = writeMigrationBackup(*store, im, options, userVersion.value());
                if (!copy.ok()) return copy.error();
                im.migrationBackup = std::move(copy).take();
            }
        }
    }

    // Connection settings, outside any transaction, then read back (effective values, not requests). MG-337: the
    // rollback journal is requested only when WAL did not take effect and the caller explicitly chose the fallback.
    if (!options.readOnly) {
        if (!options.simulateWalUnavailableForTest) {
            auto wal = pragmaText(im, "PRAGMA journal_mode = WAL");
            if (!wal.ok()) return wal.error();
        }
        auto current = pragmaText(im, "PRAGMA journal_mode");
        if (!current.ok()) return current.error();
        if (current.value() != "wal" && options.allowRollbackFallback) {
            auto del = pragmaText(im, "PRAGMA journal_mode = DELETE");
            if (!del.ok()) return del.error();
        }
    }
    if (auto s = runPlain(im, QStringLiteral("PRAGMA synchronous = FULL")); !s.ok()) return s.error();
    if (auto s = runPlain(im, QStringLiteral("PRAGMA foreign_keys = ON")); !s.ok()) return s.error();
    // MG-491: deleted content (e.g. transcript ciphertext) is overwritten with zeros in the database file.
    if (auto s = runPlain(im, QStringLiteral("PRAGMA secure_delete = ON")); !s.ok()) return s.error();
    auto secure = pragmaInt(im, "PRAGMA secure_delete");
    if (!secure.ok()) return secure.error();
    if (secure.value() != 1) return R::fail("ws.store.pragma", "secure_delete could not be enabled");
    // MG-344: bound the journal file kept after a reset (read back; refused when it does not take effect).
    if (!options.readOnly) {
        static_assert(kJournalSizeLimit == 67108864);  // the literal below
        if (auto s = runPlain(im, QStringLiteral("PRAGMA journal_size_limit = 67108864")); !s.ok()) return s.error();
        auto limit = pragmaText(im, "PRAGMA journal_size_limit");
        if (!limit.ok()) return limit.error();
        if (limit.value() != std::to_string(kJournalSizeLimit)) return R::fail("ws.store.pragma", "journal_size_limit could not be set");
    }
    auto jm = pragmaText(im, "PRAGMA journal_mode");
    auto sync = pragmaInt(im, "PRAGMA synchronous");
    auto fk = pragmaInt(im, "PRAGMA foreign_keys");
    if (!jm.ok()) return jm.error();
    if (!sync.ok()) return sync.error();
    if (!fk.ok()) return fk.error();
    EffectiveModes modes{version.value(), jm.value(), sync.value(), fk.value() == 1, options.readOnly};
    const auto place = locationRisk(str(QFileInfo(QString::fromStdString(path)).absoluteFilePath()));
    DurabilityRequest request{options.readOnly, options.allowRollbackFallback, isNetworkPath(path),
                              place && place->kind == LocationRiskKind::SyncFolder};
    DurabilityReport report = assessDurability(modes, request);
    if (report.refusal) return *report.refusal;
    im.durability = report;

    if (!im.schemaPending)
        if (auto s = migrate(im, userVersion.value(), options.migrationHookForTest); !s.ok()) return s.error();
    if (!options.readOnly)
        if (auto s = recordDurability(im); !s.ok()) return s.error();
    return store;
}

Result<bool> SqliteWorkspaceStore::holdsNoSong(const std::string& path) {
    SqliteOptions options;
    options.readOnly = true;
    options.integrityCheckOnly = true;  // an old song is a song; a file without tables opens too
    auto store = openImpl(path, options, true, false);
    if (!store.ok()) return store.error();
    return store.value()->withoutSong();
}

Result<bool> SqliteWorkspaceStore::withoutSong() const {
    const Impl& im = *impl_;
    auto table = pragmaInt(im, "SELECT count(*) FROM sqlite_schema WHERE type = 'table' AND name = 'workspace'");
    if (!table.ok()) return table.error();
    if (table.value() == 0) return true;
    auto rows = pragmaInt(im, "SELECT count(*) FROM workspace");
    if (!rows.ok()) return rows.error();
    return rows.value() == 0;
}

Result<std::unique_ptr<StoreReader>> SqliteWorkspaceStore::read() {
    using R = Result<std::unique_ptr<StoreReader>>;
    if (auto t = threadCheck(*impl_); !t.ok()) return t.error();
    if (impl_->inTransaction) return R::fail("ws.store.busy", "this store already has an open transaction");
    if (auto s = runPlain(*impl_, QStringLiteral("BEGIN")); !s.ok()) return s.error();
    // The first read pins the WAL snapshot for the whole read transaction.
    auto pin = runSql(*impl_, "SELECT count(*) FROM workspace");
    if (!pin.ok()) {
        (void)runPlain(*impl_, QStringLiteral("ROLLBACK"));
        return pin.error();
    }
    impl_->inTransaction = true;
    impl_->brokeOff.reset();
    impl_->branchesBrokeOff = false;
    return std::unique_ptr<StoreReader>(std::make_unique<SqlReader>(*impl_));
}

Result<std::unique_ptr<StoreTransaction>> SqliteWorkspaceStore::write() {
    using R = Result<std::unique_ptr<StoreTransaction>>;
    if (auto t = threadCheck(*impl_); !t.ok()) return t.error();
    // MG-1146: no song workspace write inside a GEN tool call (the guard records it; nothing is written).
    if (mg::core::guardWrite("ws.store.write")) return R::fail("gen.not_read_only", "a GEN tool call may not write the song workspace");
    if (impl_->readOnly) return R::fail("ws.store.read_only", "workspace database is open read-only");
    if (impl_->inTransaction) return R::fail("ws.store.busy", "this store already has an open transaction");
    // MG-5402: only the wait for the lock is shared. Everything after it has the usual time again, so no commit is hurried.
    const Status begun = withWriteWait(writeWait_, impl_->busyTimeoutMs, [&](int ms) {
        const bool less = ms != impl_->busyTimeoutMs;
        if (less) (void)setLockWait(*impl_, ms);
        Status s = runPlain(*impl_, QStringLiteral("BEGIN IMMEDIATE"));
        if (less) (void)setLockWait(*impl_, impl_->busyTimeoutMs);
        if (impl_->watchWrites) impl_->watchWrites(ms, s.ok());
        return s;
    });
    if (!begun.ok()) return begun.error();
    impl_->inTransaction = true;
    impl_->inWrite = true;
    impl_->statementIndex = 0;
    impl_->brokeOff.reset();
    impl_->branchesBrokeOff = false;
    return std::unique_ptr<StoreTransaction>(std::make_unique<SqlTransaction>(*impl_));
}

bool SqliteWorkspaceStore::readOnly() const { return impl_->readOnly; }
WorkspaceStore::ReadingOpener SqliteWorkspaceStore::readingOpener() const {
    return [path = impl_->path.toStdString()]() -> Result<std::unique_ptr<WorkspaceStore>> {
        SqliteOptions onlyRead;
        onlyRead.readOnly = true;
        auto s = open(path, onlyRead);
        if (!s.ok()) return s.error();
        return std::unique_ptr<WorkspaceStore>(std::move(s).take());
    };
}

const DurabilityReport& SqliteWorkspaceStore::durability() const { return impl_->durability; }

const std::optional<MigrationBackupInfo>& SqliteWorkspaceStore::migrationBackup() const { return impl_->migrationBackup; }

// MG-344: journal status; read-only opens and non-WAL journals report supported = false (never maintained there).
Result<JournalStatus> SqliteWorkspaceStore::journalStatus() {
    if (auto t = threadCheck(*impl_); !t.ok()) return t.error();
    JournalStatus s;
    auto jm = pragmaText(*impl_, "PRAGMA journal_mode");
    if (!jm.ok()) return jm.error();
    s.journalMode = jm.value();
    s.supported = !impl_->readOnly && s.journalMode == "wal";
    s.walBytes = walFileBytes(*impl_);
    auto limit = pragmaText(*impl_, "PRAGMA journal_size_limit");
    if (!limit.ok()) return limit.error();
    s.journalSizeLimit = std::stoll(limit.value());
    auto pages = pragmaInt(*impl_, "PRAGMA wal_autocheckpoint");
    if (!pages.ok()) return pages.error();
    s.autoCheckpointPages = pages.value();
    return s;
}

// MG-344: folds the journal back into the database file. PASSIVE never waits; TRUNCATE waits at most this connection's
// busy timeout for readers and otherwise reports busy (it then folds what it can). Never inside a transaction; never
// deletes or rewrites rows.
Result<JournalCheckpointResult> SqliteWorkspaceStore::checkpointJournal(JournalCheckpointMode mode) {
    using R = Result<JournalCheckpointResult>;
    if (auto t = threadCheck(*impl_); !t.ok()) return t.error();
    if (impl_->inTransaction) return R::fail("ws.store.busy", "this store has an open transaction");
    JournalCheckpointResult r;
    r.mode = mode;
    auto st = journalStatus();
    if (!st.ok()) return st.error();
    if (!st->supported) return r;
    r.supported = true;
    r.walBytesBefore = st->walBytes;
    auto q = runSql(*impl_, mode == JournalCheckpointMode::Truncate ? "PRAGMA wal_checkpoint(TRUNCATE)" : "PRAGMA wal_checkpoint(PASSIVE)");
    if (!q.ok()) return q.error();
    if (!q.value().next()) return R::fail("ws.store.pragma", "wal_checkpoint returned no row");
    r.busy = q.value().value(0).toInt() != 0;
    r.logFrames = q.value().value(1).toInt();
    r.foldedFrames = q.value().value(2).toInt();
    q.value().finish();
    r.walBytesAfter = walFileBytes(*impl_);
    return r;
}
void SqliteWorkspaceStore::setStatementHookForTest(StatementHook hook) { impl_->hook = std::move(hook); }
void SqliteWorkspaceStore::watchWritesForTest(std::function<void(int, bool)> watch) { impl_->watchWrites = std::move(watch); }

Result<SqliteDiagnostics> SqliteWorkspaceStore::diagnostics() {
    SqliteDiagnostics d;
    auto v = pragmaText(*impl_, "SELECT sqlite_version()");
    auto jm = pragmaText(*impl_, "PRAGMA journal_mode");
    auto sync = pragmaInt(*impl_, "PRAGMA synchronous");
    auto fk = pragmaInt(*impl_, "PRAGMA foreign_keys");
    auto app = pragmaInt(*impl_, "PRAGMA application_id");
    auto uv = pragmaInt(*impl_, "PRAGMA user_version");
    auto sd = pragmaInt(*impl_, "PRAGMA secure_delete");
    if (!sd.ok()) return sd.error();
    d.secureDelete = sd.value() == 1;
    for (const Error* e : {v.ok() ? nullptr : &v.error(), jm.ok() ? nullptr : &jm.error(), sync.ok() ? nullptr : &sync.error(),
                           fk.ok() ? nullptr : &fk.error(), app.ok() ? nullptr : &app.error(), uv.ok() ? nullptr : &uv.error()})
        if (e) return *e;
    d.sqliteVersion = v.value();
    d.journalMode = jm.value();
    d.synchronous = sync.value();
    d.foreignKeys = fk.value() == 1;
    d.applicationId = app.value();
    d.userVersion = uv.value();
    d.readOnlyFallback = impl_->readOnlyFallback;
    if (impl_->readOnlyFallback) d.fallbackNotice = kFallbackNotice;
    return d;
}

// MG-2784: explicit close compaction (see the header).
Result<CloseCompaction> SqliteWorkspaceStore::closeCompacted() {
    using R = Result<CloseCompaction>;
    if (auto t = threadCheck(*impl_); !t.ok()) return t.error();
    if (impl_->inTransaction) return R::fail("ws.store.busy", "this store has an open transaction");
    CloseCompaction c;
    const QString path = impl_->path;
    if (impl_->readOnly) {
        c.outcome = CloseCompactionOutcome::NotApplicable;
        c.message = "This window opened the song read-only, so there was nothing to tidy.";
    } else {
        auto jm = pragmaText(*impl_, "PRAGMA journal_mode");
        if (!jm.ok()) return jm.error();
        if (jm.value() != "wal") {
            c.outcome = CloseCompactionOutcome::Done;
            c.message = "The song file was already tidy; no version changed.";
        } else {
            c.journalBytesBefore = walFileBytes(*impl_);
            // Allowed by the engine only when no other connection has the song open; it folds the journal first.
            auto sw = pragmaText(*impl_, "PRAGMA journal_mode = DELETE");
            if (sw.ok() && sw.value() == "delete") {
                c.outcome = CloseCompactionOutcome::Done;
                c.message = "The song file was tidied on close: its journal was folded in and its helper files removed; no version changed.";
            } else {
                c.outcome = CloseCompactionOutcome::Deferred;
                c.message = "The song is still open elsewhere, so its journal files stay until it is closed there; no version changed.";
            }
        }
    }
    if (c.outcome == CloseCompactionOutcome::Done) {
        // Apple's system SQLite (the one Qt's driver links on macOS) keeps the -shm index after the switch to DELETE and
        // the last close; with no -wal left it indexes nothing, and every later WAL open rebuilds it. Other builds
        // already removed it, so this changes nothing there. MG-4167: it is removed while this connection still has the
        // song to itself (the rollback journal's exclusive lock), so no writer can open the song and map that index
        // between this close and the removal; with a journal file, a mode other than "delete" or the lock refused,
        // nothing is removed and sidecarsRemoved below says so.
        if (runPlain(*impl_, QStringLiteral("BEGIN EXCLUSIVE")).ok()) {
            if (impl_->closeCompactionRemovalHook) impl_->closeCompactionRemovalHook();
            auto mode = pragmaText(*impl_, "PRAGMA journal_mode");
            if (mode.ok() && mode.value() == "delete" && !QFileInfo::exists(path + QStringLiteral("-wal")))
                QFile::remove(path + QStringLiteral("-shm"));
            (void)runPlain(*impl_, QStringLiteral("ROLLBACK"));
        }
    }
    { impl_->db().close(); }
    QSqlDatabase::removeDatabase(impl_->conn);
    impl_->closed = true;
    removeOpenSong(impl_->openKey);  // MG-4167: after the close
    if (c.outcome == CloseCompactionOutcome::Done) {
        c.sidecarsRemoved = !QFileInfo::exists(path + QStringLiteral("-wal")) && !QFileInfo::exists(path + QStringLiteral("-shm"));
    }
    return c;
}

// MG-564: record well-formedness. integrity_check verifies the b-tree structure and CHECK constraints but not the shape
// of values: a damaged byte inside a timestamp or a JSON document leaves a structurally valid row. Every timestamp column
// must keep the exact UTC form and every non-empty JSON column must parse (the record types allow an empty string for
// "not set"; constant statements, one per column of the schema).
#define MG_UTC_GLOB "[0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9]T[0-9][0-9]:[0-9][0-9]:[0-9][0-9].[0-9][0-9][0-9]Z"
struct RecordCheck {
    const char* what;
    const char* sql;
};
constexpr RecordCheck kRecordChecks[] = {
    {"schema_migrations.applied_at", "SELECT count(*) FROM schema_migrations WHERE applied_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"workspace.created_at", "SELECT count(*) FROM workspace WHERE created_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"blobs.created_at", "SELECT count(*) FROM blobs WHERE created_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"branches.created_at", "SELECT count(*) FROM branches WHERE created_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"revisions.created_at", "SELECT count(*) FROM revisions WHERE created_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"sessions.created_at", "SELECT count(*) FROM sessions WHERE created_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"sessions.updated_at", "SELECT count(*) FROM sessions WHERE updated_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"tasks.created_at", "SELECT count(*) FROM tasks WHERE created_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"tasks.updated_at", "SELECT count(*) FROM tasks WHERE updated_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"attempts.created_at", "SELECT count(*) FROM attempts WHERE created_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"attempts.updated_at", "SELECT count(*) FROM attempts WHERE updated_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"candidates.created_at", "SELECT count(*) FROM candidates WHERE created_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"proposals.created_at", "SELECT count(*) FROM proposals WHERE created_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"proposals.updated_at", "SELECT count(*) FROM proposals WHERE updated_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"decisions.created_at", "SELECT count(*) FROM decisions WHERE created_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"events.created_at", "SELECT count(*) FROM events WHERE created_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"checkpoints.created_at", "SELECT count(*) FROM checkpoints WHERE created_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"audit.created_at", "SELECT count(*) FROM audit WHERE created_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"view_preferences.updated_at", "SELECT count(*) FROM view_preferences WHERE updated_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"provider_budgets.created_at", "SELECT count(*) FROM provider_budgets WHERE created_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"provider_attempts.created_at", "SELECT count(*) FROM provider_attempts WHERE created_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"provider_attempts.updated_at", "SELECT count(*) FROM provider_attempts WHERE updated_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"provider_audit.created_at", "SELECT count(*) FROM provider_audit WHERE created_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"provider_audit.linked_at", "SELECT count(*) FROM provider_audit WHERE linked_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"transcript_settings.updated_at", "SELECT count(*) FROM transcript_settings WHERE updated_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"provider_transcripts.created_at", "SELECT count(*) FROM provider_transcripts WHERE created_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"provider_transcripts.expires_at", "SELECT count(*) FROM provider_transcripts WHERE expires_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"request_journal.dispatched_at", "SELECT count(*) FROM request_journal WHERE dispatched_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"request_journal.created_at", "SELECT count(*) FROM request_journal WHERE created_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"request_journal.updated_at", "SELECT count(*) FROM request_journal WHERE updated_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"prompt_history.created_at", "SELECT count(*) FROM prompt_history WHERE created_at NOT GLOB '" MG_UTC_GLOB "'"},
    {"prompt_history.erased_at", "SELECT count(*) FROM prompt_history WHERE erased_at NOT GLOB '" MG_UTC_GLOB "'"},
    // Schema 9 (research mismatch item 8): the engine identity is exactly "midigenesis <dotted numeric version>", so a
    // changed byte in it is detected (MG-564 fault corruption: two silent copies before this check).
    {"revisions.engine_version", "SELECT count(*) FROM revisions WHERE engine_version IS NOT NULL AND (engine_version NOT GLOB "
                                 "'midigenesis [0-9]*' OR substr(engine_version, 13) GLOB '*[^0-9.]*')"},
    // Schema 10 (MG-645): /fp mode and build type are words from fixed sets, so a changed byte in them is detected.
    {"revisions.build_fp_mode", "SELECT count(*) FROM revisions WHERE build_fp_mode NOT IN ('precise', 'fast', 'strict', 'unknown')"},
    {"revisions.build_type", "SELECT count(*) FROM revisions WHERE build_type NOT IN ('Debug', 'Release', 'RelWithDebInfo', 'MinSizeRel', "
                             "'unknown')"},
    {"sessions.policy", "SELECT count(*) FROM sessions WHERE policy <> '' AND json_valid(policy) = 0"},
    {"tasks.read_set", "SELECT count(*) FROM tasks WHERE read_set <> '' AND json_valid(read_set) = 0"},
    {"tasks.write_set", "SELECT count(*) FROM tasks WHERE write_set <> '' AND json_valid(write_set) = 0"},
    {"candidates.metrics", "SELECT count(*) FROM candidates WHERE metrics <> '' AND json_valid(metrics) = 0"},
    {"candidates.provenance", "SELECT count(*) FROM candidates WHERE provenance <> '' AND json_valid(provenance) = 0"},
    {"events.payload", "SELECT count(*) FROM events WHERE payload <> '' AND json_valid(payload) = 0"},
    {"prompt_history.brief_json", "SELECT count(*) FROM prompt_history WHERE json_valid(brief_json) = 0 AND brief_json <> ''"},
};
#undef MG_UTC_GLOB

// MG-4909: true when this error of a check means that the file is damaged, not that it could not be read now.
static bool stoppedByDamage(const Error& e) { return e.code == "ws.store.corrupt" || e.code == "ws.store.sql"; }

// MG-4909: adds the lines of one of the engine's own checks. Damage can stop the check itself: that is a finding, and
// what was found before stays. A fault of another kind (busy, I/O, permission) is an error only while nothing was found.
static Status addCheckLines(const Impl& impl, const char* pragma, const std::string& name, std::vector<std::string>& out,
                            const std::function<std::string(const QSqlQuery&)>& line) {
    auto q = runSql(impl, pragma);
    std::optional<Error> stopped;
    if (!q.ok()) {
        stopped = q.error();
    } else {
        while (q.value().next())
            if (const std::string l = line(q.value()); !l.empty()) out.push_back(name + ": " + l);
        if (q.value().lastError().isValid()) stopped = mapError(q.value().lastError(), "the check stopped");
    }
    if (!stopped) return okStatus();
    if (out.empty() && !stoppedByDamage(*stopped)) return *stopped;
    out.push_back(name + ": could not be finished (" + stopped->code + ")");
    return okStatus();
}

// Adds what the record checks find. `existingOnly` (MG-4909, a file of an older format): a check whose column the file
// does not have yet is left out. `namesDamage`: damage that stops a check is a finding of its own, not an error (MG-5015).
static Status addRecordProblems(const Impl& impl, std::vector<std::string>& out, bool existingOnly, bool namesDamage) {
    for (const auto& c : kRecordChecks) {
        if (existingOnly) {
            const std::string what = c.what;  // "table.column"
            const auto dot = what.find('.');
            auto col = runSql(impl, "SELECT count(*) FROM pragma_table_info(?) WHERE name = ?", {text(what.substr(0, dot)), text(what.substr(dot + 1))});
            if (!col.ok()) {
                if (out.empty() && !stoppedByDamage(col.error())) return col.error();
                out.push_back("record_check: could not read " + what + " (" + col.error().code + ")");
                continue;
            }
            if (!col.value().next() || col.value().value(0).toLongLong() == 0) continue;
        }
        auto q = runSql(impl, c.sql);
        if (!q.ok()) {
            // A record check that cannot read a damaged file is itself a corruption finding; keep what was already
            // found instead of reporting the integrity as unknown. Other errors (I/O, busy) stay errors. In an older
            // file the column was there a moment ago, so a statement that fails on it means damage too (MG-4909).
            if (q.error().code == "ws.store.corrupt" || !out.empty() || (namesDamage && stoppedByDamage(q.error()))) {
                out.push_back(std::string("record_check: could not read ") + c.what + " (" + q.error().code + ")");
                continue;
            }
            return q.error();
        }
        if (q.value().next() && q.value().value(0).toLongLong() > 0)
            out.push_back(std::string("record_check: malformed ") + c.what + " in " + str(q.value().value(0)) + " row(s)");
    }
    return okStatus();
}

Result<std::vector<std::string>> SqliteWorkspaceStore::integrityProblems() {
    std::vector<std::string> out;
    auto ic = runSql(*impl_, "PRAGMA integrity_check");
    if (!ic.ok()) return ic.error();
    while (ic.value().next()) {
        const std::string line = str(ic.value().value(0));
        if (line != "ok") out.push_back("integrity_check: " + line);
    }
    auto fk = runSql(*impl_, "PRAGMA foreign_key_check");
    if (!fk.ok()) return fk.error();
    while (fk.value().next())
        out.push_back("foreign_key_check: table " + str(fk.value().value(0)) + " row " + str(fk.value().value(1)) + " references " +
                      str(fk.value().value(2)));
    SqlBlobStore blobs(*impl_, false);
    for (const auto& p : blobs.verifyAll()) out.push_back(p.code + " " + p.hash);
    if (auto s = addRecordProblems(*impl_, out, false, false); !s.ok()) return s.error();
    return out;
}

Result<std::vector<std::string>> SqliteWorkspaceStore::songProblems() {
    auto out = fileProblems();
    if (!out.ok()) return out;
    // fileProblems() leaves the objects out when their table is not complete; in this program's format that is damage.
    auto cols = pragmaInt(*impl_, "SELECT count(*) FROM pragma_table_info('blobs') WHERE name IN ('hash', 'kind', 'data')");
    if (cols.ok() && cols.value() != 3) out->push_back("the stored objects could not be read (ws.store.corrupt)");
    if (auto s = addRecordProblems(*impl_, out.value(), false, true); !s.ok()) return s.error();
    return out;
}

bool songCouldNotBeRead(const std::string& code) {
    return code == "ws.store.busy" || code == "ws.store.io" || code == "ws.store.permission";
}

bool SqliteWorkspaceStore::schemaPending() const { return impl_->schemaPending; }

Result<std::vector<std::string>> SqliteWorkspaceStore::fileProblems() {
    if (auto t = threadCheck(*impl_); !t.ok()) return t.error();
    std::vector<std::string> out;
    if (auto s = addCheckLines(*impl_, "PRAGMA integrity_check", "integrity_check", out,
                               [](const QSqlQuery& q) { const std::string l = str(q.value(0)); return l == "ok" ? std::string() : l; });
        !s.ok())
        return s.error();
    if (auto s = addCheckLines(*impl_, "PRAGMA foreign_key_check", "foreign_key_check", out,
                               [](const QSqlQuery& q) {
                                   return "table " + str(q.value(0)) + " row " + str(q.value(1)) + " references " + str(q.value(2));
                               });
        !s.ok())
        return s.error();
    auto cols = runSql(*impl_, "SELECT count(*) FROM pragma_table_info('blobs') WHERE name IN ('hash', 'kind', 'data')");
    if (!cols.ok()) {
        if (out.empty() && !stoppedByDamage(cols.error())) return cols.error();
        out.push_back("the stored objects could not be read (" + cols.error().code + ")");
        return out;
    }
    if (cols.value().next() && cols.value().value(0).toLongLong() == 3) {
        SqlBlobStore blobs(*impl_, false);
        for (const auto& p : blobs.verifyAll()) {
            // MG-4909: without a hash the objects could not be read; only a corrupt file makes that damage.
            if (p.hash.empty() && p.code != "ws.store.corrupt" && out.empty()) return Error{p.code, "the stored objects could not be read"};
            out.push_back(p.code + " " + p.hash);
        }
    }
    return out;
}

Result<SqliteWorkspaceStore::OlderFormat> SqliteWorkspaceStore::olderFormat() {
    using R = Result<OlderFormat>;
    if (auto t = threadCheck(*impl_); !t.ok()) return t.error();
    if (impl_->inTransaction) return R::fail("ws.store.busy", "this store already has an open transaction");
    // One read transaction: another window may upgrade the song meanwhile, and the check must see one state of it.
    if (auto s = runPlain(*impl_, QStringLiteral("BEGIN")); !s.ok()) return s.error();
    auto out = olderFormatInTransaction();
    (void)runPlain(*impl_, QStringLiteral("ROLLBACK"));
    return out;
}

Result<SqliteWorkspaceStore::OlderFormat> SqliteWorkspaceStore::olderFormatInTransaction() {
    using R = Result<OlderFormat>;
    auto version = pragmaInt(*impl_, "PRAGMA user_version");
    if (!version.ok()) return version.error();
    if (impl_->duringOlderCheckForTest) impl_->duringOlderCheckForTest();
    if (!impl_->schemaPending || version.value() < 1 || version.value() >= kSchemaVersion)
        return R::fail("ws.store.invalid", "the song file does not have an older format");
    OlderFormat out;
    out.schema = static_cast<int>(version.value());
    auto file = fileProblems();
    if (!file.ok()) return file.error();
    out.problems = std::move(file).take();
    // A file that another program holds, or that cannot be read, is not a damaged one: such a fault ends the check. Damage
    // that was found before the fault is still named.
    const auto unreadable = [&out](const Error& e) { return out.problems.empty() && !stoppedByDamage(e); };
    if (auto s = addRecordProblems(*impl_, out.problems, true, true); !s.ok()) return s.error();
    auto song = pragmaInt(*impl_, "SELECT count(*) FROM workspace");
    if (!song.ok() && unreadable(song.error())) return song.error();
    if (!song.ok()) out.problems.push_back("song record: " + song.error().code + ": " + song.error().message);
    else if (song.value() != 1) out.problems.push_back("song record: the file holds " + std::to_string(song.value()) + " song records instead of one");
    auto same = recordedStepsMatch(*impl_, out.schema);
    if (!same.ok()) {
        if (unreadable(same.error())) return same.error();
        out.problems.push_back("upgrade steps: " + same.error().code + ": " + same.error().message);
    } else if (!same.value()) {
        out.problems.push_back("upgrade steps: the recorded steps do not match format " + std::to_string(out.schema) +
                               "; the record of earlier upgrades was changed");
    }
    return out;
}

Result<SqliteWorkspaceStore::OlderSong> SqliteWorkspaceStore::olderSong() {
    using R = Result<OlderSong>;
    if (auto t = threadCheck(*impl_); !t.ok()) return t.error();
    // One statement, so one state of the file. The first format already has these columns.
    auto q = runSql(*impl_, "SELECT uuid, title, (SELECT count(*) FROM branches), (SELECT count(*) FROM revisions), "
                            "(SELECT coalesce(max(sequence), 0) FROM revisions), (SELECT max(created_at) FROM revisions), "
                            "(SELECT user_version FROM pragma_user_version) FROM workspace WHERE singleton = 1");
    if (!q.ok()) return q.error();
    if (!q.value().next()) return R::fail("ws.store.corrupt", "the song file holds no song record");
    const int version = q.value().value(6).toInt();
    if (!impl_->schemaPending || version < 1 || version >= kSchemaVersion)
        return R::fail("ws.store.invalid", "the song file does not have an older format");
    auto id = idOf<IdKind::Workspace>(q.value().value(0));
    if (!id.ok()) return id.error();
    OlderSong s;
    s.id = id.value();
    s.title = str(q.value().value(1));
    s.branches = static_cast<std::size_t>(q.value().value(2).toULongLong());
    s.versions = static_cast<std::size_t>(q.value().value(3).toULongLong());
    s.headSequence = q.value().value(4).toULongLong();
    if (!q.value().value(5).isNull()) {
        auto t = timeOf(q.value().value(5));
        if (!t.ok()) return t.error();
        s.lastCommit = t.value();
    }
    return s;
}

// MG-347: consistent snapshot into a new file; the copy alone is scrubbed and compacted.
Status SqliteWorkspaceStore::snapshotInto(const std::string& path, const std::vector<std::string>& scrubTables) {
    if (auto t = threadCheck(*impl_); !t.ok()) return t;
    if (impl_->inTransaction) return Status::fail("ws.store.busy", "this store has an open transaction; a backup is taken outside it");
    // Only the export-excluded tables may be scrubbed; each maps to a constant statement.
    std::vector<QString> deletes;
    for (const auto& t : scrubTables) {
        if (t == kLocalOnlyDraftsExclusion) {  // MG-624: never a checkpoint's draft
            deletes.push_back(QStringLiteral(
                "DELETE FROM blobs WHERE kind = 'draft' AND hash IN (SELECT json_extract(payload, '$.localOnlyDraft') FROM events "
                "WHERE json_valid(payload) AND json_type(payload, '$.localOnlyDraft') = 'text') AND hash NOT IN "
                "(SELECT draft_hash FROM checkpoints WHERE draft_hash IS NOT NULL)"));
            continue;
        }
        if (t == kExchangeRecordsExclusion) {  // MG-4207; transcripts refer to these rows, so they must go as well
            if (std::find(scrubTables.begin(), scrubTables.end(), "provider_transcripts") == scrubTables.end())
                return Status::fail("ws.store.invalid", "the records of AI exchanges are left out only together with the transcripts");
            deletes.push_back(QStringLiteral("DELETE FROM provider_audit"));
            deletes.push_back(QStringLiteral("DELETE FROM events WHERE kind = '%1'")
                                  .arg(QString::fromUtf8(kAuditBuildEvent.data(), static_cast<qsizetype>(kAuditBuildEvent.size()))));
            deletes.push_back(QStringLiteral("DELETE FROM view_preferences WHERE scope = '%1'").arg(QString::fromUtf8(kExchangeRecordsScope)));
            continue;
        }
        const auto& allowed = workspaceExportExclusions();
        if (std::find(allowed.begin(), allowed.end(), t) == allowed.end())
            return Status::fail("ws.store.invalid", "only export-excluded tables can be removed from a backup copy");
        deletes.push_back(t == "provider_transcripts" ? QStringLiteral("DELETE FROM provider_transcripts")
                                                      : QStringLiteral("DELETE FROM transcript_settings"));
    }
    const auto targetText = noFollowOpenText(path);
    if (!targetText.ok()) return targetText.error();
    const QString target = targetText.value();
    if (QFileInfo::exists(target)) return Status::fail("ws.backup.exists", "the snapshot target already exists; nothing is overwritten");
    {
        auto q = runSql(*impl_, "VACUUM INTO ?", {QVariant(target)});
        if (!q.ok()) return q.error();
    }
    // The copy, on its own connection: never the live database.
    const QString conn = QStringLiteral("mg_backup_copy_%1").arg(++g_connectionCounter);
    Status result = okStatus();
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), conn);
        db.setDatabaseName(target);
        db.setConnectOptions(QStringLiteral("QSQLITE_BUSY_TIMEOUT=5000;QSQLITE_OPEN_NOFOLLOW"));
        if (!db.open()) {
            result = mapError(db.lastError(), "cannot open the snapshot copy");
        } else {
            std::vector<QString> steps = {QStringLiteral("PRAGMA journal_mode=DELETE"), QStringLiteral("PRAGMA secure_delete=ON")};
            steps.insert(steps.end(), deletes.begin(), deletes.end());
            if (!deletes.empty()) steps.push_back(QStringLiteral("VACUUM"));
            for (const auto& sql : steps) {
                QSqlQuery q(db);
                if (!q.exec(sql)) {
                    result = mapError(q.lastError(), "snapshot copy step failed");
                    break;
                }
                q.finish();
            }
            db.close();
        }
    }
    QSqlDatabase::removeDatabase(conn);
    return result;
}

Status SqliteWorkspaceStore::limitPagesForTest(std::int64_t maxPages) {
    if (auto t = threadCheck(*impl_); !t.ok()) return t;
    if (impl_->inTransaction) return Status::fail("ws.store.busy", "this store has an open transaction");
    if (maxPages <= 0) {
        auto pc = pragmaInt(*impl_, "PRAGMA page_count");
        if (!pc.ok()) return pc.error();
        maxPages = pc.value();
    }
    // Test only. PRAGMA arguments cannot be bound; the statement holds nothing but this 64-bit integer, formatted here.
    const QString pragma = QStringLiteral("PRAGMA max_page_count = ") + QString::number(static_cast<qlonglong>(maxPages));
    return runPlain(*impl_, pragma);
}

StoreOpener sqliteStoreOpener() {
    return [](const std::string& path, bool readOnly) -> Result<std::unique_ptr<WorkspaceStore>> {
        SqliteOptions o;
        o.readOnly = readOnly;
        o.leaveFolderAsItIs = readOnly;  // ruling 619: a read leaves the song folder as it is (MG-2278 way, when no writer is active)
        auto s = SqliteWorkspaceStore::open(path, o);
        if (!s.ok()) return s.error();
        return std::unique_ptr<WorkspaceStore>(std::move(s).take());
    };
}

}  // namespace mg::ws
