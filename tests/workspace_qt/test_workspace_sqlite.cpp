// MG-323: SQLite workspace store (mg_workspace_qt) end to end through WorkspaceService on real files: reopen round trip,
// verified pragmas, effective foreign keys, hostile text, read-only store, busy writer, rollback on drop, corrupt blob,
// foreign/newer/pin-mismatched databases, thread affinity, one transaction per store, and the DDL splitter.
// Direct SQL below is test-only tampering through a separate connection; production code never does this.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QVersionNumber>
#include <QtTest>

#include <atomic>
#include <chrono>
#include <thread>

#include "midigenesis/core/build_provenance.h"
#include "midigenesis/workspace/revision_provenance.h"
#include "midigenesis/workspace/schema.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {

mg::Composition scoreWith(int offset, bool lockSecond = false) {
    mg::Composition c;
    c.title = "Sqlite";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = mg::TrackRole::Lead;
    for (int i = 0; i < 3; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i + offset;
        n.locked = lockSecond && i == 1;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

ChangeRequest change(const Snapshot& base, mg::Composition score, ChangeKind kind = ChangeKind::ManualEdit, std::string reason = "edit") {
    ChangeRequest r;
    r.branch = base.branch.name;
    r.baseToken = base.token.str();
    r.proposed = envelopeFromScore(std::move(score)).value();
    r.kind = kind;
    r.reason = std::move(reason);
    return r;
}

std::string code(const mg::Error& e) { return e.code; }

// Test-only raw connection for tampering; removed when the guard goes out of scope.
class Raw {
public:
    explicit Raw(const QString& path) : name_(QStringLiteral("raw_%1").arg(++counter_)) {
        auto db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name_);
        db.setDatabaseName(path);
        ok_ = db.open();
    }
    ~Raw() {
        { QSqlDatabase::database(name_).close(); }
        QSqlDatabase::removeDatabase(name_);
    }
    bool ok() const { return ok_; }
    bool exec(const QString& sql) {
        QSqlQuery q(QSqlDatabase::database(name_));
        const bool r = q.exec(sql);
        if (!r) qWarning() << "raw exec failed:" << sql << q.lastError().text();
        return r;
    }

private:
    static inline int counter_ = 0;
    QString name_;
    bool ok_ = false;
};

QByteArray fileHash(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256);
}

}  // namespace

class TestWorkspaceSqlite : public QObject {
    Q_OBJECT

    QString dbPath(const QTemporaryDir& d) const { return d.filePath(QStringLiteral("workspace.sqlite")); }
    std::string utf8(const QString& s) const { return s.toUtf8().toStdString(); }

private slots:
    void splitterHandlesCommentsAndQuotes() {
        const auto parts = splitSqlStatements("-- a; comment\nCREATE TABLE a (x TEXT CHECK (x <> ';'));\n\n"
                                              "PRAGMA user_version = 1; -- trailing;\nINSERT INTO a VALUES ('it''s; fine');");
        QCOMPARE(parts.size(), std::size_t(3));
        QVERIFY(parts[0].rfind("CREATE TABLE a", 0) == 0);
        QVERIFY(parts[2].find("'it''s; fine'") != std::string::npos);
        // The embedded initial migration splits into every CREATE plus the two pragmas.
        const auto mig = splitSqlStatements(std::string(migrations().front().sql));
        std::size_t creates = 0;
        for (const auto& s : mig) creates += s.rfind("CREATE", 0) == 0 ? 1 : 0;
        QVERIFY(creates >= 20);
        QCOMPARE(mig.size(), creates + 2);
    }

    void roundTripAndReopen() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        std::string firstToken, branchHead;
        {
            auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
            QVERIFY2(store.ok(), store.ok() ? "" : store.error().message.c_str());
            auto svc = WorkspaceService::create(*store.value(), "Persistent song");
            QVERIFY(svc.ok());
            auto base = svc->snapshot("main").value();
            QVERIFY(svc->commit(change(base, scoreWith(0)), Actor::user()).ok());
            auto h1 = svc->snapshot("main").value();
            QVERIFY(svc->commit(change(h1, scoreWith(0, true), ChangeKind::LockChange, "lock"), Actor::user()).ok());
            auto br = svc->createBranch("idea", BranchKind::Draft, "main", Actor::user());
            QVERIFY(br.ok());
            QVERIFY(svc->checkpoint("main", CheckpointReason::Timer, std::string("MGL 1\n"), Actor::user()).ok());
            // Stale and locked refusals behave as with the reference store.
            QCOMPARE(code(svc->commit(change(h1, scoreWith(5)), Actor::user()).error()), std::string("ws.service.stale"));
            auto h2 = svc->snapshot("main").value();
            auto touch = scoreWith(0, true);
            touch.tracks[0].notes[1].pitch += 1;
            QCOMPARE(code(svc->commit(change(h2, touch), Actor::user()).error()), std::string("ws.service.locked"));
            firstToken = h2.token.str();
            branchHead = br->head->str();
        }
        auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
        QVERIFY(store.ok());
        auto svc = WorkspaceService::open(*store.value());
        QVERIFY(svc.ok());
        QCOMPARE(svc->info().title, std::string("Persistent song"));
        auto head = svc->snapshot("main").value();
        QCOMPARE(head.token.str(), firstToken);
        QCOMPARE(mg::toJson(head.envelope.score).dump(), mg::toJson(scoreWith(0, true)).dump());
        QCOMPARE(head.envelope.locks.notes.size(), std::size_t(1));
        auto hist = svc->history("main", 10).value();
        QCOMPARE(hist.size(), std::size_t(3));
        QCOMPARE(hist[0].record.sequence, std::uint64_t(3));
        QCOMPARE(hist[2].record.sequence, std::uint64_t(1));
        QCOMPARE(hist[0].record.parents.front(), hist[1].record.id);
        for (const auto& h : hist)  // research mismatch item 8: the engine version of every revision survives the reopen
            QVERIFY(h.record.engineVersion && *h.record.engineVersion == std::string(kEngineVersion));
        for (const auto& h : hist) {  // MG-2609: author, model and the whole toolchain survive the reopen
            const auto m = svc->revisionMetadata(h.record.id.str());
            QVERIFY2(m.ok(), m.ok() ? "" : m.error().message.c_str());
            QVERIFY(m->build == mg::thisToolchain());
            QCOMPARE(m->author, h.record.author);
        }
        auto branches = svc->branches().value();
        QCOMPARE(branches.size(), std::size_t(2));
        QCOMPARE(branches[1].name, std::string("idea"));
        QCOMPARE(branches[1].head->str(), branchHead);
        auto cp = svc->latestCheckpoint("main").value();
        QVERIFY(cp.has_value() && cp->draft && *cp->draft == "MGL 1\n");
        auto problems = store.value()->integrityProblems();
        QVERIFY(problems.ok());
        QVERIFY2(problems->empty(), problems->empty() ? "" : problems->front().c_str());
    }

    void pragmasVerified() {
        QTemporaryDir dir;
        auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
        QVERIFY(store.ok());
        auto d = store.value()->diagnostics();
        QVERIFY(d.ok());
        QCOMPARE(d->journalMode, std::string("wal"));
        QCOMPARE(d->synchronous, 2);
        QVERIFY(d->foreignKeys);
        QCOMPARE(d->applicationId, kApplicationId);
        QCOMPARE(d->userVersion, kSchemaVersion);
        const QVersionNumber effective = QVersionNumber::fromString(QString::fromStdString(d->sqliteVersion));
        QVERIFY(effective >= QVersionNumber::fromString(QString::fromLatin1(kMinSqliteVersion)));
        qInfo() << "effective SQLite" << QString::fromStdString(d->sqliteVersion);
    }

    void foreignKeysEffective() {
        QTemporaryDir dir;
        auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
        QVERIFY(store.ok());
        auto svc = WorkspaceService::create(*store.value(), "fk").value();
        auto snap = svc.snapshot("main").value();
        auto tx = store.value()->write();
        QVERIFY(tx.ok());
        RevisionRecord r = snap.revision;
        r.id = processIdGenerator().next<IdKind::Revision>().value();
        r.sequence = 2;
        r.parents = {snap.revision.id};
        r.scoreHash = contentHash(BlobKind::Score, "never stored");  // references a missing blob
        auto s = tx.value()->insertRevision(r);
        QVERIFY(!s.ok());
        QCOMPARE(s.error().code, std::string("ws.store.constraint"));
    }

    void hostileTextRoundTrips() {
        QTemporaryDir dir;
        const std::string title = "Robert'); DROP TABLE revisions;--";
        const std::string reason = "it's \"quoted\"; DELETE FROM blobs; --";
        const std::string branchName = "x'; UPDATE branches SET name='y";
        {
            auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
            QVERIFY(store.ok());
            auto svc = WorkspaceService::create(*store.value(), title).value();
            auto base = svc.snapshot("main").value();
            QVERIFY(svc.commit(change(base, scoreWith(1), ChangeKind::ManualEdit, reason), Actor::user()).ok());
            QVERIFY(svc.createBranch(branchName, BranchKind::Alternative, "main", Actor::user()).ok());
        }
        auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
        QVERIFY(store.ok());
        auto svc = WorkspaceService::open(*store.value()).value();
        QCOMPARE(svc.info().title, title);
        QCOMPARE(svc.history("main", 1).value().front().record.reason, reason);
        QVERIFY(svc.snapshot(branchName).ok());
        QVERIFY(store.value()->integrityProblems().value().empty());
    }

    void readOnlyStoreNeverWrites() {
        QTemporaryDir dir;
        {
            auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
            QVERIFY(store.ok());
            auto svc = WorkspaceService::create(*store.value(), "ro").value();
            auto base = svc.snapshot("main").value();
            QVERIFY(svc.commit(change(base, scoreWith(0)), Actor::user()).ok());
        }
        const QByteArray before = fileHash(dbPath(dir));
        {
            SqliteOptions o;
            o.readOnly = true;
            auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)), o);
            QVERIFY2(store.ok(), store.ok() ? "" : store.error().message.c_str());
            QVERIFY(store.value()->readOnly());
            auto svc = WorkspaceService::open(*store.value());
            QVERIFY(svc.ok());
            auto head = svc->snapshot("main");
            QVERIFY(head.ok());
            QCOMPARE(code(svc->commit(change(head.value(), scoreWith(3)), Actor::user()).error()), std::string("ws.service.read_only"));
            QCOMPARE(code(store.value()->write().error()), std::string("ws.store.read_only"));
            QVERIFY(svc->history("main", 5).ok());
        }
        QCOMPARE(fileHash(dbPath(dir)), before);
        SqliteOptions o;
        o.readOnly = true;
        auto missing = SqliteWorkspaceStore::open(utf8(dir.filePath(QStringLiteral("absent.sqlite"))), o);
        QVERIFY(!missing.ok());
        QCOMPARE(missing.error().code, std::string("ws.store.open"));
    }

    void busyWriterAndRollback() {
        QTemporaryDir dir;
        auto a = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
        QVERIFY(a.ok());
        auto svc = WorkspaceService::create(*a.value(), "busy").value();
        SqliteOptions quick;
        quick.busyTimeoutMs = 100;
        auto b = SqliteWorkspaceStore::open(utf8(dbPath(dir)), quick);
        QVERIFY(b.ok());
        const RevisionId mainHead = svc.snapshot("main").value().revision.id;
        {
            auto held = a.value()->write();
            QVERIFY(held.ok());
            const auto t0 = std::chrono::steady_clock::now();
            auto second = b.value()->write();
            QVERIFY(!second.ok());
            QCOMPARE(second.error().code, std::string("ws.store.busy"));
            QVERIFY(std::chrono::steady_clock::now() - t0 < std::chrono::seconds(3));
            // Uncommitted branch row, dropped without commit: rolled back.
            BranchRecord br{processIdGenerator().next<IdKind::Branch>().value(), "ghost", BranchKind::Draft,
                            mainHead, std::nullopt, false, utcNow()};
            QVERIFY(held.value()->insertBranch(br).ok());
        }
        QCOMPARE(svc.branches().value().size(), std::size_t(1));
        // Readers are not blocked by a writer (WAL): b reads while a holds the write lock.
        auto held = a.value()->write();
        QVERIFY(held.ok());
        auto reader = b.value()->read();
        QVERIFY(reader.ok());
        QVERIFY(reader.value()->workspace().value().has_value());
    }

    void oneTransactionPerStoreAndThreadAffinity() {
        QTemporaryDir dir;
        auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
        QVERIFY(store.ok());
        QVERIFY(WorkspaceService::create(*store.value(), "aff").ok());
        {
            auto r = store.value()->read();
            QVERIFY(r.ok());
            auto w = store.value()->write();
            QVERIFY(!w.ok());
            QCOMPARE(w.error().code, std::string("ws.store.busy"));
        }
        std::string other;
        std::thread t([&] {
            auto r = store.value()->read();
            other = r.ok() ? "ok" : r.error().code;
        });
        t.join();
        QCOMPARE(other, std::string("ws.store.thread"));
        QVERIFY(store.value()->read().ok());  // still fine on the owner thread
    }

    void corruptBlobDetected() {
        QTemporaryDir dir;
        std::string scoreHash;
        {
            auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
            auto svc = WorkspaceService::create(*store.value(), "corrupt").value();
            auto base = svc.snapshot("main").value();
            QVERIFY(svc.commit(change(base, scoreWith(2)), Actor::user()).ok());
            scoreHash = svc.snapshot("main").value().revision.scoreHash;
        }
        {
            Raw raw(dbPath(dir));
            QVERIFY(raw.ok());
            QVERIFY(raw.exec(QStringLiteral("UPDATE blobs SET data = zeroblob(size) WHERE hash = '%1'").arg(QString::fromStdString(scoreHash))));
        }
        auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
        QVERIFY(store.ok());
        auto svc = WorkspaceService::open(*store.value()).value();
        auto snap = svc.snapshot("main");
        QVERIFY(!snap.ok());
        QCOMPARE(snap.error().code, std::string("ws.blob.corrupt"));
        auto problems = store.value()->integrityProblems().value();
        QCOMPARE(problems.size(), std::size_t(1));
        QVERIFY(problems.front().find(scoreHash) != std::string::npos);
    }

    void symlinkPathRefused() {
        QTemporaryDir dir;
        const QString real = dbPath(dir);
        { QVERIFY(SqliteWorkspaceStore::open(utf8(real)).ok()); }
        const QString link = dir.filePath(QStringLiteral("link.sqlite"));
        if (!QFile::link(real, link) || !QFileInfo(link).isSymLink())
            QSKIP("this host cannot create a symbolic link without extra privilege (a .lnk shortcut is not a symlink)");
        auto s = SqliteWorkspaceStore::open(utf8(link));
        QVERIFY(!s.ok());
        QCOMPARE(s.error().code, std::string("ws.store.open"));
    }

    void foreignNewerAndPinnedDatabasesRefused() {
        QTemporaryDir dir;
        // Not a database at all.
        const QString junk = dir.filePath(QStringLiteral("junk.sqlite"));
        {
            QFile f(junk);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(QByteArray(4096, 'x'));
        }
        auto j = SqliteWorkspaceStore::open(utf8(junk));
        QVERIFY(!j.ok());
        QVERIFY2(j.error().code == "ws.store.corrupt" || j.error().code == "ws.store.not_workspace", j.error().code.c_str());
        // Another application's database.
        const QString foreign = dir.filePath(QStringLiteral("foreign.sqlite"));
        {
            Raw raw(foreign);
            QVERIFY(raw.exec(QStringLiteral("CREATE TABLE notes (x TEXT)")));
        }
        auto f = SqliteWorkspaceStore::open(utf8(foreign));
        QVERIFY(!f.ok());
        QCOMPARE(f.error().code, std::string("ws.store.not_workspace"));
        // Newer schema.
        const QString newer = dbPath(dir);
        { QVERIFY(SqliteWorkspaceStore::open(utf8(newer)).ok()); }
        {
            Raw raw(newer);
            QVERIFY(raw.exec(QStringLiteral("PRAGMA user_version = 99")));
        }
        auto n = SqliteWorkspaceStore::open(utf8(newer));
        QVERIFY(!n.ok());
        QCOMPARE(n.error().code, std::string("ws.schema.newer"));
        // Recorded migration hash differs from the pinned one.
        const QString pinned = dir.filePath(QStringLiteral("pinned.sqlite"));
        { QVERIFY(SqliteWorkspaceStore::open(utf8(pinned)).ok()); }
        {
            Raw raw(pinned);
            QVERIFY(raw.exec(QStringLiteral("UPDATE schema_migrations SET sha256 = '%1'").arg(QString(64, QLatin1Char('0')))));
        }
        auto p = SqliteWorkspaceStore::open(utf8(pinned));
        QVERIFY(!p.ok());
        QCOMPARE(p.error().code, std::string("ws.schema.pin"));
    }

    // MG-340: a workspace written before migration 0005 (schema v4) is upgraded in place on open; its versions survive.
    // Research mismatch item 8 (C19-R1): a schema-8 workspace (revisions without an engine version) upgrades in place;
    // its revisions load with an unknown engine version, the head token is unchanged and the next commit records this
    // build's engine version.
    void schemaEightRevisionsLoadWithUnknownEngineVersion() {
        QTemporaryDir dir;
        std::string head;
        {
            auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
            QVERIFY(store.ok());
            auto svc = WorkspaceService::create(*store.value(), "schema 8 song");
            QVERIFY(svc.ok());
            QVERIFY(svc->commit(change(svc->snapshot("main").value(), scoreWith(1)), Actor::user()).ok());
            head = svc->snapshot("main").value().token.str();
        }
        {  // Turn the file back into a schema-8 workspace (test-only tampering through a separate connection).
            Raw raw(dbPath(dir));
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE provider_budgets DROP COLUMN max_call_cost_micros")));  // 0012 (MG-2529)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE provider_budgets DROP COLUMN breaker_threshold")));  // 0012 (MG-2529)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE provider_attempts DROP COLUMN retained_context_tokens")));  // 0012 (MG-2529)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE provider_audit DROP COLUMN link_hash")));  // 0011 (MG-1718)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE provider_audit DROP COLUMN chain_hash")));  // 0011 (MG-1718)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE revisions DROP COLUMN build_compiler")));  // 0010 (MG-645)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE revisions DROP COLUMN build_fp_mode")));  // 0010 (MG-645)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE revisions DROP COLUMN build_type")));  // 0010 (MG-645)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE revisions DROP COLUMN engine_version")));
            QVERIFY(raw.exec(QStringLiteral("DELETE FROM schema_migrations WHERE version > 8")));
            QVERIFY(raw.exec(QStringLiteral("PRAGMA user_version = 8")));
        }
        auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
        QVERIFY2(store.ok(), store.ok() ? "" : store.error().message.c_str());
        QCOMPARE(store.value()->diagnostics()->userVersion, kSchemaVersion);
        auto svc = WorkspaceService::open(*store.value());
        QVERIFY(svc.ok());
        auto snap = svc->snapshot("main").value();
        QCOMPARE(snap.token.str(), head);
        QVERIFY(!snap.revision.engineVersion.has_value());
        auto hist = svc->history("main", 10).value();
        QCOMPARE(hist.size(), std::size_t(2));
        for (const auto& h : hist) QVERIFY(!h.record.engineVersion.has_value());
        QVERIFY(svc->commit(change(snap, scoreWith(2)), Actor::user()).ok());
        auto next = svc->snapshot("main").value();
        QVERIFY(next.revision.engineVersion && *next.revision.engineVersion == std::string(kEngineVersion));
        QVERIFY(store.value()->integrityProblems().value().empty());
    }

    // MG-645 (R6-003): a schema-9 workspace (revisions without build provenance) upgrades in place and opens read-write;
    // its revisions read compiler, /fp mode and build type as `unknown` (engine version kept), the head token is
    // unchanged, the next commit records this build's provenance and the integrity check stays clean.
    void schemaNineRevisionsLoadWithUnknownBuildProvenance() {
        QTemporaryDir dir;
        std::string head;
        {
            auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
            QVERIFY(store.ok());
            auto svc = WorkspaceService::create(*store.value(), "schema 9 song");
            QVERIFY(svc.ok());
            QVERIFY(svc->commit(change(svc->snapshot("main").value(), scoreWith(1)), Actor::user()).ok());
            head = svc->snapshot("main").value().token.str();
        }
        {  // Turn the file back into a schema-9 workspace (test-only tampering through a separate connection).
            Raw raw(dbPath(dir));
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE provider_budgets DROP COLUMN max_call_cost_micros")));  // 0012 (MG-2529)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE provider_budgets DROP COLUMN breaker_threshold")));  // 0012 (MG-2529)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE provider_attempts DROP COLUMN retained_context_tokens")));  // 0012 (MG-2529)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE provider_audit DROP COLUMN link_hash")));  // 0011 (MG-1718)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE provider_audit DROP COLUMN chain_hash")));  // 0011 (MG-1718)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE revisions DROP COLUMN build_compiler")));
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE revisions DROP COLUMN build_fp_mode")));
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE revisions DROP COLUMN build_type")));
            QVERIFY(raw.exec(QStringLiteral("DELETE FROM schema_migrations WHERE version > 9")));
            QVERIFY(raw.exec(QStringLiteral("PRAGMA user_version = 9")));
        }
        auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
        QVERIFY2(store.ok(), store.ok() ? "" : store.error().message.c_str());
        QCOMPARE(store.value()->diagnostics()->userVersion, kSchemaVersion);
        auto svc = WorkspaceService::open(*store.value());
        QVERIFY(svc.ok());
        auto snap = svc->snapshot("main").value();
        QCOMPARE(snap.token.str(), head);
        auto hist = svc->history("main", 10).value();
        QCOMPARE(hist.size(), std::size_t(2));
        for (const auto& h : hist) {
            const auto p = revisionProvenance(h.record);
            QCOMPARE(p.compiler, std::string("unknown"));
            QCOMPARE(p.fpMode, std::string("unknown"));
            QCOMPARE(p.buildType, std::string("unknown"));
            QCOMPARE(p.engineVersion, std::string(kEngineVersion));
        }
        QVERIFY(svc->commit(change(snap, scoreWith(2)), Actor::user()).ok());
        auto next = svc->snapshot("main").value();
        const auto& b = mg::thisBuild();
        const auto np = revisionProvenance(next.revision);
        QCOMPARE(np.compiler, b.compiler);
        QCOMPARE(np.fpMode, b.fpMode);
        QCOMPARE(np.buildType, b.buildType);
        QCOMPARE(np.engineVersion, b.engineVersion);
        QVERIFY(store.value()->integrityProblems().value().empty());
        // Reopen: the stamped values survive the round trip through SQLite.
        auto again = WorkspaceService::open(*store.value());
        QVERIFY(again.ok());
        QCOMPARE(revisionProvenance(again->snapshot("main").value().revision), np);
    }

    void upgradesVersionFourWorkspaceInPlace() {
        QTemporaryDir dir;
        std::string head;
        {
            auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
            QVERIFY(store.ok());
            auto svc = WorkspaceService::create(*store.value(), "old song");
            QVERIFY(svc.ok());
            QVERIFY(svc->commit(change(svc->snapshot("main").value(), scoreWith(2)), Actor::user()).ok());
            head = svc->snapshot("main").value().token.str();
        }
        {  // Turn the file back into a schema-4 workspace (test-only tampering through a separate connection).
            Raw raw(dbPath(dir));
            QVERIFY(raw.exec(QStringLiteral("DROP TABLE request_journal")));
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE provider_budgets DROP COLUMN max_call_cost_micros")));  // 0012 (MG-2529)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE provider_budgets DROP COLUMN breaker_threshold")));  // 0012 (MG-2529)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE provider_attempts DROP COLUMN retained_context_tokens")));  // 0012 (MG-2529)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE provider_audit DROP COLUMN link_hash")));  // 0011 (MG-1718)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE provider_audit DROP COLUMN chain_hash")));  // 0011 (MG-1718)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE revisions DROP COLUMN build_compiler")));  // 0010 (MG-645)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE revisions DROP COLUMN build_fp_mode")));  // 0010 (MG-645)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE revisions DROP COLUMN build_type")));  // 0010 (MG-645)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE revisions DROP COLUMN engine_version")));  // 0009 (research item 8)
            QVERIFY(raw.exec(QStringLiteral("DROP TABLE prompt_history")));  // MG-450 (0008)
            for (const char* idx : {"checkpoints_branch_created", "events_kind", "proposals_status", "decisions_created"})  // MG-546 (0007)
                QVERIFY(raw.exec(QStringLiteral("DROP INDEX %1").arg(QLatin1String(idx))));
            QVERIFY(raw.exec(QStringLiteral("DELETE FROM schema_migrations WHERE version > 4")));
            QVERIFY(raw.exec(QStringLiteral("PRAGMA user_version = 4")));
        }
        auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
        QVERIFY2(store.ok(), store.ok() ? "" : store.error().message.c_str());
        auto diag = store.value()->diagnostics();
        QVERIFY(diag.ok());
        QCOMPARE(diag->userVersion, kSchemaVersion);
        auto svc = WorkspaceService::open(*store.value());
        QVERIFY(svc.ok());
        QCOMPARE(svc->snapshot("main").value().token.str(), head);
        QVERIFY(store.value()->integrityProblems().value().empty());
        // A read-only open of a schema-4 file refuses (it would need the upgrade).
        QTemporaryDir dir2;
        { QVERIFY(SqliteWorkspaceStore::open(utf8(dbPath(dir2))).ok()); }
        {
            Raw raw(dbPath(dir2));
            QVERIFY(raw.exec(QStringLiteral("DROP TABLE request_journal")));
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE provider_budgets DROP COLUMN max_call_cost_micros")));  // 0012 (MG-2529)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE provider_budgets DROP COLUMN breaker_threshold")));  // 0012 (MG-2529)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE provider_attempts DROP COLUMN retained_context_tokens")));  // 0012 (MG-2529)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE provider_audit DROP COLUMN link_hash")));  // 0011 (MG-1718)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE provider_audit DROP COLUMN chain_hash")));  // 0011 (MG-1718)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE revisions DROP COLUMN build_compiler")));  // 0010 (MG-645)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE revisions DROP COLUMN build_fp_mode")));  // 0010 (MG-645)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE revisions DROP COLUMN build_type")));  // 0010 (MG-645)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE revisions DROP COLUMN engine_version")));  // 0009 (research item 8)
            QVERIFY(raw.exec(QStringLiteral("DROP TABLE prompt_history")));  // MG-450 (0008)
            for (const char* idx : {"checkpoints_branch_created", "events_kind", "proposals_status", "decisions_created"})  // MG-546 (0007)
                QVERIFY(raw.exec(QStringLiteral("DROP INDEX %1").arg(QLatin1String(idx))));
            QVERIFY(raw.exec(QStringLiteral("DELETE FROM schema_migrations WHERE version > 4")));
            QVERIFY(raw.exec(QStringLiteral("PRAGMA user_version = 4")));
        }
        SqliteOptions ro;
        ro.readOnly = true;
        auto r = SqliteWorkspaceStore::open(utf8(dbPath(dir2)), ro);
        QVERIFY(!r.ok());
        QCOMPARE(r.error().code, std::string("ws.store.read_only"));
    }
};

MG_QTEST_GUILESS_MAIN(test_workspace_sqlite, TestWorkspaceSqlite)
#include "test_workspace_sqlite.moc"
