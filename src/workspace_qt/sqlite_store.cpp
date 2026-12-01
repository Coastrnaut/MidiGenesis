// MG-323: SQLite workspace store over Qt Sql (QSQLITE). See include/midigenesis/workspace_qt/sqlite_store.h and
// specs/323-mg-323-sqlite-adapter/contracts/sqlite-store.md. Every statement carrying values goes through runSql() with
// a constant SQL text and bound parameters (scripts/workspace_access_check.py rejects concatenation in those calls).
#include "midigenesis/workspace_qt/sqlite_store.h"

#include <QFileInfo>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QString>
#include <QVariant>

#include <algorithm>
#include <atomic>
#include <initializer_list>
#include <sstream>
#include <thread>

#include "midigenesis/workspace/content_hash.h"
#include "midigenesis/workspace/schema.h"

namespace mg::ws {

struct SqliteWorkspaceStore::Impl {
    QString conn;
    std::thread::id owner;
    bool readOnly = false;
    bool inTransaction = false;
    DurabilityReport durability;  // MG-337: computed at open from the read-back settings
    // MG-337/MG-338 test-only statement hook; active between a successful BEGIN IMMEDIATE and the end of that
    // write transaction. Mutable: statement helpers take the Impl by const reference.
    StatementHook hook;
    mutable bool inWrite = false;
    mutable int statementIndex = 0;
    QSqlDatabase db() const { return QSqlDatabase::database(conn, false); }
};

namespace {

using Impl = SqliteWorkspaceStore::Impl;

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

class SqlBlobStore final : public BlobStore {
public:
    SqlBlobStore(const Impl& impl, bool writable) : impl_(impl), writable_(writable) {}

    Result<PutResult> put(BlobKind kind, std::string_view bytes) override {
        if (!writable_) return Result<PutResult>::fail("ws.store.read_only", "blob writes need a write transaction");
        if (bytes.size() > kMaxBlobBytes) return Result<PutResult>::fail("ws.blob.too_large", "blob exceeds 64 MiB");
        const std::string h = contentHash(kind, bytes);
        BlobRef ref{h, kind, bytes.size()};
        auto q = runSql(impl_, "SELECT kind, data FROM blobs WHERE hash = ?", {text(h)});
        if (!q.ok()) return q.error();
        if (q.value().next()) {
            const std::string storedKind = str(q.value().value(0));
            const QByteArray data = q.value().value(1).toByteArray();
            const std::string stored(data.constData(), static_cast<std::size_t>(data.size()));
            auto k = blobKindFromName(storedKind);
            if (!k || contentHash(*k, stored) != h)
                return Result<PutResult>::fail("ws.blob.corrupt", "stored copy of " + h + " no longer matches its hash");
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
    while (q.value().next()) {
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
    return out;
}

Result<std::optional<RevisionRecord>> readRevision(const Impl& impl, const RevisionId& rid) {
    auto q = runSql(impl,
                    "SELECT id, sequence, branch_id, envelope_hash, score_hash, plan_state, plan_hash, constraint_hash, lock_hash, "
                    "author, reason, scope, created_at FROM revisions WHERE id = ?",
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
    else return corrupt("plan_state");
    if (!r.value(6).isNull()) rec.planHash = str(r.value(6));
    rec.constraintHash = str(r.value(7));
    rec.lockHash = str(r.value(8));
    rec.author = str(r.value(9));
    rec.reason = str(r.value(10));
    rec.scope = str(r.value(11));
    auto t = timeOf(r.value(12));
    if (!t.ok()) return t.error();
    rec.createdAt = t.value();
    auto p = runSql(impl, "SELECT parent_id FROM revision_parents WHERE revision_id = ? ORDER BY ordinal", {text(rid.str())});
    if (!p.ok()) return p.error();
    while (p.value().next()) {
        auto pid = idOf<IdKind::Revision>(p.value().value(0));
        if (!pid.ok()) return pid.error();
        rec.parents.push_back(pid.value());
    }
    return std::optional<RevisionRecord>(std::move(rec));
}

Result<std::optional<CheckpointRecord>> readLatestCheckpoint(const Impl& impl, const BranchId& branch) {
    auto q = runSql(impl,
                    "SELECT id, branch_id, revision_id, session_id, draft_hash, reason, created_at FROM checkpoints "
                    "WHERE branch_id = ? ORDER BY created_at DESC, rowid DESC LIMIT 1",
                    {text(branch.str())});
    if (!q.ok()) return q.error();
    if (!q.value().next()) return std::optional<CheckpointRecord>{};
    const QSqlQuery& r = q.value();
    auto id = idOf<IdKind::Checkpoint>(r.value(0));
    auto rev = idOf<IdKind::Revision>(r.value(2));
    auto ses = optIdOf<IdKind::Session>(r.value(3));
    auto reason = checkpointReasonFromName(str(r.value(5)));
    auto t = timeOf(r.value(6));
    if (!id.ok()) return id.error();
    if (!rev.ok()) return rev.error();
    if (!ses.ok()) return ses.error();
    if (!t.ok()) return t.error();
    if (!reason) return corrupt("checkpoint reason");
    CheckpointRecord c{id.value(), branch, rev.value(), ses.value(), std::nullopt, *reason, t.value()};
    if (!r.value(4).isNull()) c.draftHash = str(r.value(4));
    return std::optional<CheckpointRecord>(c);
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
    while (q.value().next()) {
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

Result<std::optional<SessionRecord>> readSession(const Impl& impl, const SessionId& id) {
    auto q = runSql(impl, "SELECT branch_id, mode, brief_hash, policy, status, created_at, updated_at FROM sessions WHERE id = ?", {text(id.str())});
    if (!q.ok()) return q.error();
    if (!q.value().next()) return std::optional<SessionRecord>{};
    const QSqlQuery& r = q.value();
    auto br = idOf<IdKind::Branch>(r.value(0));
    auto mode = enumOf(sessionModeFromName(str(r.value(1))), "session mode");
    auto status = enumOf(sessionStatusFromName(str(r.value(4))), "session status");
    auto c = timeOf(r.value(5));
    auto u = timeOf(r.value(6));
    for (const Error* e : {br.ok() ? nullptr : &br.error(), mode.ok() ? nullptr : &mode.error(), status.ok() ? nullptr : &status.error(),
                           c.ok() ? nullptr : &c.error(), u.ok() ? nullptr : &u.error()})
        if (e) return *e;
    SessionRecord s{id, br.value(), mode.value(), std::nullopt, str(r.value(3)), status.value(), c.value(), u.value()};
    if (!r.value(2).isNull()) s.briefHash = str(r.value(2));
    return std::optional<SessionRecord>(std::move(s));
}

Result<std::optional<TaskRecord>> readTask(const Impl& impl, const TaskId& id) {
    auto q = runSql(impl,
                    "SELECT session_id, role, scope, base_revision, read_set, write_set, provider_profile, seed, call_budget, status, reason, "
                    "created_at, updated_at FROM tasks WHERE id = ?",
                    {text(id.str())});
    if (!q.ok()) return q.error();
    if (!q.value().next()) return std::optional<TaskRecord>{};
    const QSqlQuery& r = q.value();
    auto ses = idOf<IdKind::Session>(r.value(0));
    auto base = idOf<IdKind::Revision>(r.value(3));
    auto status = enumOf(taskStatusFromName(str(r.value(9))), "task status");
    auto c = timeOf(r.value(11));
    auto u = timeOf(r.value(12));
    for (const Error* e : {ses.ok() ? nullptr : &ses.error(), base.ok() ? nullptr : &base.error(), status.ok() ? nullptr : &status.error(),
                           c.ok() ? nullptr : &c.error(), u.ok() ? nullptr : &u.error()})
        if (e) return *e;
    return std::optional<TaskRecord>(TaskRecord{id, ses.value(), str(r.value(1)), str(r.value(2)), base.value(), str(r.value(4)), str(r.value(5)),
                                                str(r.value(6)), r.value(7).toLongLong(), r.value(8).toLongLong(), status.value(), str(r.value(10)),
                                                c.value(), u.value()});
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

QVariant optInt(const std::optional<std::int64_t>& v) { return v ? integer(*v) : QVariant(QMetaType::fromType<qlonglong>()); }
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
    while (q.value().next()) {
        auto a = attemptRow(q.value());
        if (!a.ok()) return a.error();
        out.push_back(std::move(a).take());
    }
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

// ---------------- MG-340 request journal ----------------

QVariant optTime(const std::optional<UtcTime>& t) { return t ? timeText(*t) : QVariant(QMetaType::fromType<QString>()); }

// Bind values in column order; `idLast` puts attempt_id last (UPDATE ... WHERE attempt_id = ?).
std::vector<QVariant> journalValues(const JournalEntry& e, bool idLast) {
    std::vector<QVariant> v{integer(e.billable ? 1 : 0), text(e.requestDigest),
                            optText(e.retryOf ? std::optional<std::string>(e.retryOf->str()) : std::nullopt), optTime(e.dispatchedAt),
                            text(std::string(responseStateName(e.responseState))),
                            optText(e.resolution ? std::optional<std::string>(std::string(resolutionName(*e.resolution))) : std::nullopt),
                            optText(e.resolvedBy), timeText(e.createdAt), timeText(e.updatedAt)};
    if (idLast) v.push_back(text(e.attempt.str()));
    else v.insert(v.begin(), text(e.attempt.str()));
    return v;
}

Result<std::optional<JournalEntry>> readJournalEntry(const Impl& impl, const AttemptId& id) {
    auto q = runSql(impl,
                    "SELECT billable, request_digest, retry_of, dispatched_at, response_state, resolution, resolved_by, created_at, "
                    "updated_at FROM request_journal WHERE attempt_id = ?",
                    {text(id.str())});
    if (!q.ok()) return q.error();
    if (!q.value().next()) return std::optional<JournalEntry>{};
    const QSqlQuery& r = q.value();
    auto retry = optIdOf<IdKind::Attempt>(r.value(2));
    auto state = enumOf(responseStateFromName(str(r.value(4))), "response state");
    auto c = timeOf(r.value(7));
    auto u = timeOf(r.value(8));
    for (const Error* e : {retry.ok() ? nullptr : &retry.error(), state.ok() ? nullptr : &state.error(), c.ok() ? nullptr : &c.error(),
                           u.ok() ? nullptr : &u.error()})
        if (e) return *e;
    JournalEntry e{id, r.value(0).toLongLong() == 1, str(r.value(1)), retry.value(), std::nullopt, state.value(), std::nullopt, std::nullopt,
                   c.value(), u.value()};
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
    while (q.value().next()) {
        auto a = attemptRow(q.value());
        if (!a.ok()) return a.error();
        out.push_back(std::move(a).take());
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
    Result<std::uint64_t> maxSequence() override { return readMaxSequence(impl_); }                                    \
    Result<std::vector<EventRecord>> events(std::size_t limit) override { return readEvents(impl_, limit); }

class SqlReader final : public StoreReader {
public:
    explicit SqlReader(Impl& impl) : impl_(impl), blobs_(impl, false) {}
    // MG-338
    Result<std::optional<SessionRecord>> session(const SessionId& id) override { return readSession(impl_, id); }
    Result<std::optional<TaskRecord>> task(const TaskId& id) override { return readTask(impl_, id); }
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
    Result<std::optional<SessionRecord>> session(const SessionId& id) override { return readSession(impl_, id); }
    Result<std::optional<TaskRecord>> task(const TaskId& id) override { return readTask(impl_, id); }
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
    Result<std::vector<AttemptRecord>> attemptsForSession(const SessionId& session) override { return readAttemptsForSession(impl_, session); }
    Status insertJournalEntry(const JournalEntry& e) override {
        if (done_) return closed();
        return statusOf(runSql(impl_,
                               "INSERT INTO request_journal (attempt_id, billable, request_digest, retry_of, dispatched_at, response_state, "
                               "resolution, resolved_by, created_at, updated_at) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
                               journalValues(e, false)));
    }
    Status updateJournalEntry(const JournalEntry& e) override {
        if (done_) return closed();
        auto q = runSql(impl_,
                        "UPDATE request_journal SET billable = ?, request_digest = ?, retry_of = ?, dispatched_at = ?, response_state = ?, "
                        "resolution = ?, resolved_by = ?, created_at = ?, updated_at = ? WHERE attempt_id = ?",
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
    // MG-338: bound parameters only; foreign keys and CHECKs are enforced by the schema.
    Status insertSession(const SessionRecord& s) override {
        if (done_) return closed();
        return statusOf(runSql(impl_,
                               "INSERT INTO sessions (id, branch_id, mode, brief_hash, policy, status, created_at, updated_at) "
                               "VALUES (?, ?, ?, ?, ?, ?, ?, ?)",
                               {text(s.id.str()), text(s.branch.str()), text(std::string(sessionModeName(s.mode))), optText(s.briefHash),
                                text(s.policy), text(std::string(sessionStatusName(s.status))), timeText(s.createdAt), timeText(s.updatedAt)}));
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
                          "constraint_hash, lock_hash, author, reason, scope, created_at) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
                          {text(r.id.str()), integer(static_cast<long long>(r.sequence)), text(r.branch.str()), text(r.envelopeHash),
                           text(r.scoreHash), text(std::string(planStateName(r.planState))), optText(r.planHash), text(r.constraintHash),
                           text(r.lockHash), text(r.author), text(r.reason), text(r.scope), timeText(r.createdAt)});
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

// Applies pending migrations atomically and verifies the recorded migration hashes.
Status migrate(Impl& impl, int userVersion) {
    auto plan = planMigrations(userVersion);
    if (!plan.ok()) return plan.error();
    if (!plan.value().empty()) {
        if (impl.readOnly) return Status::fail("ws.store.read_only", "the workspace needs a schema upgrade, which a read-only open cannot apply");
        if (auto s = runPlain(impl, QStringLiteral("BEGIN IMMEDIATE")); !s.ok()) return s;
        for (const auto& m : plan.value()) {
            for (const auto& stmt : splitSqlStatements(std::string(m.sql))) {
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

}  // namespace

SqliteWorkspaceStore::SqliteWorkspaceStore(std::unique_ptr<Impl> impl) : impl_(std::move(impl)) {}

SqliteWorkspaceStore::~SqliteWorkspaceStore() {
    if (!impl_) return;
    { QSqlDatabase::database(impl_->conn, false).close(); }
    QSqlDatabase::removeDatabase(impl_->conn);
}

Result<std::unique_ptr<SqliteWorkspaceStore>> SqliteWorkspaceStore::open(const std::string& path, SqliteOptions options) {
    using R = Result<std::unique_ptr<SqliteWorkspaceStore>>;
    if (options.busyTimeoutMs < 0 || options.busyTimeoutMs > 600000) return R::fail("ws.store.open", "busy timeout must be 0..600000 ms");
    const QString qpath = QString::fromUtf8(path.c_str());
    const QFileInfo info(qpath);
    if (info.isSymLink()) return R::fail("ws.store.open", "the workspace database path is a symbolic link");
    if (options.readOnly && !info.exists()) return R::fail("ws.store.open", "workspace database does not exist");

    auto impl = std::make_unique<Impl>();
    impl->conn = QStringLiteral("mg_workspace_%1").arg(++g_connectionCounter);
    impl->owner = std::this_thread::get_id();
    impl->readOnly = options.readOnly;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), impl->conn);
        db.setDatabaseName(qpath);
        QString opts = QStringLiteral("QSQLITE_BUSY_TIMEOUT=%1;QSQLITE_OPEN_NOFOLLOW").arg(options.busyTimeoutMs);
        if (options.readOnly) opts += QStringLiteral(";QSQLITE_OPEN_READONLY");
        db.setConnectOptions(opts);
        if (!db.open()) {
            Error e = mapError(db.lastError(), "cannot open the workspace database");
            if (e.code == "ws.store.sql") e.code = "ws.store.open";
            db = QSqlDatabase();
            QSqlDatabase::removeDatabase(impl->conn);
            return e;
        }
    }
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
    if (tables.value() == 0 && options.readOnly) return R::fail("ws.store.not_workspace", "the file holds no workspace");
    if (userVersion.value() > kSchemaVersion)
        return R::fail("ws.schema.newer", "workspace schema " + std::to_string(userVersion.value()) + " was written by a newer MidiGenesis");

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
    auto jm = pragmaText(im, "PRAGMA journal_mode");
    auto sync = pragmaInt(im, "PRAGMA synchronous");
    auto fk = pragmaInt(im, "PRAGMA foreign_keys");
    if (!jm.ok()) return jm.error();
    if (!sync.ok()) return sync.error();
    if (!fk.ok()) return fk.error();
    EffectiveModes modes{version.value(), jm.value(), sync.value(), fk.value() == 1, options.readOnly};
    DurabilityRequest request{options.readOnly, options.allowRollbackFallback, isNetworkPath(path)};
    DurabilityReport report = assessDurability(modes, request);
    if (report.refusal) return *report.refusal;
    im.durability = report;

    if (auto s = migrate(im, userVersion.value()); !s.ok()) return s.error();
    if (!options.readOnly)
        if (auto s = recordDurability(im); !s.ok()) return s.error();
    return store;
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
    return std::unique_ptr<StoreReader>(std::make_unique<SqlReader>(*impl_));
}

Result<std::unique_ptr<StoreTransaction>> SqliteWorkspaceStore::write() {
    using R = Result<std::unique_ptr<StoreTransaction>>;
    if (auto t = threadCheck(*impl_); !t.ok()) return t.error();
    if (impl_->readOnly) return R::fail("ws.store.read_only", "workspace database is open read-only");
    if (impl_->inTransaction) return R::fail("ws.store.busy", "this store already has an open transaction");
    if (auto s = runPlain(*impl_, QStringLiteral("BEGIN IMMEDIATE")); !s.ok()) return s.error();
    impl_->inTransaction = true;
    impl_->inWrite = true;
    impl_->statementIndex = 0;
    return std::unique_ptr<StoreTransaction>(std::make_unique<SqlTransaction>(*impl_));
}

bool SqliteWorkspaceStore::readOnly() const { return impl_->readOnly; }

const DurabilityReport& SqliteWorkspaceStore::durability() const { return impl_->durability; }
void SqliteWorkspaceStore::setStatementHookForTest(StatementHook hook) { impl_->hook = std::move(hook); }

Result<SqliteDiagnostics> SqliteWorkspaceStore::diagnostics() {
    SqliteDiagnostics d;
    auto v = pragmaText(*impl_, "SELECT sqlite_version()");
    auto jm = pragmaText(*impl_, "PRAGMA journal_mode");
    auto sync = pragmaInt(*impl_, "PRAGMA synchronous");
    auto fk = pragmaInt(*impl_, "PRAGMA foreign_keys");
    auto app = pragmaInt(*impl_, "PRAGMA application_id");
    auto uv = pragmaInt(*impl_, "PRAGMA user_version");
    for (const Error* e : {v.ok() ? nullptr : &v.error(), jm.ok() ? nullptr : &jm.error(), sync.ok() ? nullptr : &sync.error(),
                           fk.ok() ? nullptr : &fk.error(), app.ok() ? nullptr : &app.error(), uv.ok() ? nullptr : &uv.error()})
        if (e) return *e;
    d.sqliteVersion = v.value();
    d.journalMode = jm.value();
    d.synchronous = sync.value();
    d.foreignKeys = fk.value() == 1;
    d.applicationId = app.value();
    d.userVersion = uv.value();
    return d;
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
    return out;
}

}  // namespace mg::ws
