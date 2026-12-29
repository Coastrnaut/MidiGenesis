// MG-546 workspace database scale (evidence tool; CTest runs a smoke pass). Builds real workspaces through the
// workspace service and the storage port, profiles them and checks the store's query plans:
//   build SIZE DIR SAMPLES  child: create DIR/workspace.sqlite with SIZE committed versions of a 300-note, 16-bar
//                           stress song (one velocity change each), one session per 50 versions, one task and one
//                           candidate per version, a proposal and a reject decision for every tenth candidate; samples
//                           the write-ahead log every 250 versions; times the last SAMPLES commits. Prints RESULT {json}.
//   probe DIR SAMPLES       child: row counts and version ids (read-only connection), open (store + service), timed
//                           lookups, PASSIVE then TRUNCATE journal fold, close, reopen, counts and ids again, verified
//                           read of every version; peak working set of this process. Prints RESULT {json}.
//   plans DIR               EXPLAIN QUERY PLAN (S758) of the store's statements on growing tables, read-only connection.
//   statements SOURCE       every statement of the plan check stands in SOURCE (src/workspace_qt/sqlite_store.cpp).
//   --out FILE [--sizes 1000,5000] [--samples N]   parent: build + probe per size (separate processes), plans on the
//                           largest, memory ratio; writes mg.workspace.scale.v1. Exit 0 ok, 1 a check failed, 2 usage,
//                           3 FILE exists.
// Nothing is deleted: no VACUUM, no DELETE; the journal folds are the engine checkpoints the studio already uses.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QSysInfo>
#include <QTemporaryDir>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <optional>
#include <random>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/core/platform.h"

#include "midigenesis/pianoroll/backend_select.h"
#include "midigenesis/pianoroll/stress.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

#define MG_STR2(x) #x
#define MG_STR(x) MG_STR2(x)
#ifndef MG_BUILD_CONFIG
#define MG_BUILD_CONFIG unknown
#endif

using namespace mg;
using namespace mg::ws;
using Clock = std::chrono::steady_clock;

namespace {

const char* const kTables[] = {"revisions", "revision_parents", "branches", "checkpoints", "sessions", "tasks",
                               "candidates", "proposals", "decisions", "events", "blobs"};

double msSince(Clock::time_point t0) { return std::chrono::duration<double, std::milli>(Clock::now() - t0).count(); }
double r4(double v) { return std::round(v * 10000.0) / 10000.0; }

// Processor brand and host load through the platform seam (chore C47a; Windows: CPUID and GetSystemTimes as before).
std::string cpuName() { return mg::platform::cpuBrand().value_or("unknown CPU"); }
double cpuLoad() { return mg::platform::hostCpuLoad(std::chrono::seconds(1)).value_or(0.0); }
qint64 peakWorkingSet() { return qint64(mg::platform::processMemory().peakWorkingSet); }

QJsonObject stats(const char* name, std::vector<double> ms) {
    const roll::FrameStats s = roll::summarize(std::move(ms));
    QJsonObject o;
    o["name"] = QString::fromLatin1(name);
    o["samples"] = qint64(s.n);
    o["p50_ms"] = r4(s.median);
    o["p95_ms"] = r4(s.p95);
    o["max_ms"] = r4(s.max);
    return o;
}

int fail(const std::string& what) {
    QJsonObject o;
    o["status"] = "failed";
    o["error"] = QString::fromStdString(what);
    std::printf("RESULT %s\n", QJsonDocument(o).toJson(QJsonDocument::Compact).constData());
    return 1;
}

// Read-only side connection (never used for writes): counts, version ids, plans.
struct ReadConn {
    QString name;
    QSqlDatabase db;
    explicit ReadConn(const QString& path) : name(QStringLiteral("scale-ro-%1").arg(QDateTime::currentMSecsSinceEpoch())) {
        db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
        db.setDatabaseName(path);
        db.setConnectOptions(QStringLiteral("QSQLITE_OPEN_READONLY"));
        db.open();
    }
    ~ReadConn() {
        db.close();
        db = QSqlDatabase();
        QSqlDatabase::removeDatabase(name);
    }
    qint64 count(const char* table) {
        QSqlQuery q(db);
        return q.exec(QStringLiteral("SELECT count(*) FROM %1").arg(QLatin1String(table))) && q.next() ? q.value(0).toLongLong() : -1;
    }
    QJsonObject counts() {
        QJsonObject o;
        for (const char* t : kTables) o[QLatin1String(t)] = count(t);
        return o;
    }
    QStringList revisionIds() {
        QStringList ids;
        QSqlQuery q(db);
        if (q.exec(QStringLiteral("SELECT id FROM revisions ORDER BY sequence")))
            while (q.next()) ids << q.value(0).toString();
        return ids;
    }
};

Composition contentSong() { return roll::makeStressSong(546, 300, 16).value(); }

int runBuild(int size, const QString& dir, int samples) {
    const QString path = QDir(dir).filePath(QStringLiteral("workspace.sqlite"));
    auto opened = SqliteWorkspaceStore::open(path.toUtf8().toStdString());
    if (!opened.ok()) return fail(opened.error().code);
    auto store = std::move(opened).take();
    auto svcR = WorkspaceService::create(*store, "MG-546 scale");
    if (!svcR.ok()) return fail(svcR.error().code);
    WorkspaceService svc = std::move(svcR).take();
    Composition song = contentSong();
    std::vector<Note*> notes;
    for (Track& t : song.tracks)
        for (Note& n : t.notes) notes.push_back(&n);
    QJsonArray wal;
    std::vector<double> commitMs;
    const auto b0 = Clock::now();
    std::optional<SessionId> session;
    std::int64_t blobBytes = 0;
    for (int k = 1; k <= size; ++k) {
        Note* n = notes[std::size_t(k) % notes.size()];
        n->velocity = n->velocity >= 100 ? n->velocity - 37 : n->velocity + 1;
        auto head = svc.snapshot("main");
        if (!head.ok()) return fail(head.error().code);
        ChangeRequest req;
        req.branch = "main";
        req.baseToken = head->token.str();
        auto env = envelopeFromScore(song);
        if (!env.ok()) return fail(env.error().code);
        req.proposed = std::move(env).take();
        req.reason = "scale edit";
        const auto c0 = Clock::now();
        auto committed = svc.commit(req, Actor::user());
        const double cms = msSince(c0);
        if (!committed.ok()) return fail(committed.error().code);
        if (k > size - samples) commitMs.push_back(cms);
        // Orchestration records through the storage port (the MG-338 record types).
        {
        auto tx = store->write();
        if (!tx.ok()) return fail(tx.error().code);
        auto& w = *tx.value();
        const UtcTime t = utcNow();
        if ((k - 1) % 50 == 0) {
            const WorkspaceSessionRecord s{processIdGenerator().next<IdKind::Session>().value(), head->branch.id, SessionMode::Collaborative,
                                           std::nullopt, "{}", SessionStatus::Active, t, t};
            if (auto r = w.insertSession(s); !r.ok()) return fail(r.error().code);
            session = s.id;
        }
        const TaskRecord task{processIdGenerator().next<IdKind::Task>().value(), *session, "composer", "bar " + std::to_string(k),
                              committed->revision, "[]", "[\"score\"]", "offline", k, 1, TaskStatus::WaitingReview, "", t, t};
        auto blob = w.writeBlobs().put(BlobKind::Candidate, "{\"candidate\":" + std::to_string(k) + "}");
        if (!blob.ok()) return fail(blob.error().code);
        const CandidateRecord cand{processIdGenerator().next<IdKind::Candidate>().value(), task.id, std::nullopt, committed->revision,
                                   blob->ref.hash, std::nullopt, CandidateValidation::Valid, "{}", "{\"provider\":\"offline\"}", t};
        if (auto r = w.insertTask(task); !r.ok()) return fail(r.error().code);
        if (auto r = w.insertCandidate(cand); !r.ok()) return fail(r.error().code);
        if (k % 10 == 0) {
            const ProposalRecord prop{processIdGenerator().next<IdKind::Proposal>().value(), cand.id, ProposalStatus::Pending, t, t};
            const DecisionRecord dec{processIdGenerator().next<IdKind::Decision>().value(), DecisionKind::Reject, prop.id,
                                     committed->revision, std::nullopt, "user", "scale profile", t};
            if (auto r = w.insertProposal(prop); !r.ok()) return fail(r.error().code);
            if (auto r = w.insertDecision(dec); !r.ok()) return fail(r.error().code);
        }
        if (auto r = w.commit(); !r.ok()) return fail(r.error().code);
        }  // the write transaction ends here
        if (k % 25 == 0) {
            auto cp = svc.checkpoint("main", CheckpointReason::Timer, std::nullopt, Actor::user());
            if (!cp.ok()) return fail("checkpoint: " + cp.error().code + ": " + cp.error().message);
        }
        if (k % 250 == 0 || k == size) {
            auto js = store->journalStatus();
            QJsonObject s;
            s["after_versions"] = k;
            s["wal_bytes"] = js.ok() ? qint64(js->walBytes) : qint64(-1);
            wal.append(s);
        }
    }
    (void)blobBytes;
    QJsonObject o;
    o["status"] = "ok";
    o["versions"] = size;
    o["build_ms"] = r4(msSince(b0));
    o["wal_samples"] = wal;
    o["commit"] = stats("commit", commitMs);
    std::printf("RESULT %s\n", QJsonDocument(o).toJson(QJsonDocument::Compact).constData());
    return 0;
}

int runProbe(const QString& dir, int samples) {
    const QString path = QDir(dir).filePath(QStringLiteral("workspace.sqlite"));
    QJsonObject countsBefore;
    QStringList idsBefore;
    std::vector<std::string> candidateIds;
    {
        ReadConn rc(path);
        countsBefore = rc.counts();
        idsBefore = rc.revisionIds();
        QSqlQuery q(rc.db);
        if (q.exec(QStringLiteral("SELECT id FROM candidates")))
            while (q.next()) candidateIds.push_back(q.value(0).toString().toStdString());
    }
    std::mt19937_64 rng(546);
    QJsonArray lookups;
    const auto o0 = Clock::now();
    auto opened = SqliteWorkspaceStore::open(path.toUtf8().toStdString());
    if (!opened.ok()) return fail(opened.error().code);
    auto store = std::move(opened).take();
    auto svcR = WorkspaceService::open(*store);
    if (!svcR.ok()) return fail(svcR.error().code);
    WorkspaceService svc = std::move(svcR).take();
    const double openMs = msSince(o0);
    std::vector<double> ms;
    std::string failedLookup;
    auto timeIt = [&](const char* name, auto&& fn) -> bool {
        ms.clear();
        for (int i = 0; i < samples; ++i) {
            const auto t0 = Clock::now();
            if (!fn()) {
                failedLookup = name;
                return false;
            }
            ms.push_back(msSince(t0));
        }
        lookups.append(stats(name, ms));
        return true;
    };
    auto reader = store->read();
    if (!reader.ok()) return fail(reader.error().code);
    auto& rd = *reader.value();
    const auto sessions = rd.sessions();
    if (!sessions.ok() || sessions.value().empty()) return fail("sessions");
    std::vector<TaskRecord> someTasks;
    {
        const auto& ss = sessions.value();
        auto ts = rd.tasks(ss[ss.size() / 2].id);
        if (!ts.ok()) return fail("tasks");
        someTasks = ts.value();
    }
    reader = Result<std::unique_ptr<StoreReader>>::fail("closed", "closed");  // release the snapshot before timing
    const bool ok =
        timeIt("history_page_100", [&] {
            auto h = svc.history("main", 100);
            return h.ok() && h.value().size() == std::min<std::size_t>(100, std::size_t(idsBefore.size()));
        }) &&
        timeIt("old_version_verified", [&] {
            const QString id = idsBefore[int(rng() % std::uint64_t(idsBefore.size()))];
            return svc.snapshotAt(id.toStdString()).ok();
        }) &&
        timeIt("latest_checkpoint", [&] { return svc.latestCheckpoint("main").ok(); }) &&
        timeIt("session_tasks", [&] {
            auto r = store->read();
            if (!r.ok()) return false;
            const auto& ss = sessions.value();
            return r.value()->tasks(ss[std::size_t(rng() % ss.size())].id).ok();
        }) &&
        timeIt("candidate_by_id", [&] {
            auto r = store->read();
            if (!r.ok() || candidateIds.empty()) return false;
            auto id = CandidateId::parse(candidateIds[std::size_t(rng() % candidateIds.size())]);
            if (!id.ok()) return false;
            auto c = r.value()->candidate(id.value());
            return c.ok() && c.value().has_value();
        }) &&
        timeIt("proposals_pending_100", [&] {
            auto r = store->read();
            return r.ok() && r.value()->proposals(ProposalStatus::Pending, 100).ok();
        }) &&
        timeIt("decisions_page_100", [&] {
            auto r = store->read();
            return r.ok() && r.value()->decisions(100).ok();
        }) &&
        timeIt("events_page_100", [&] {
            auto r = store->read();
            return r.ok() && r.value()->events(100).ok();
        });
    if (!ok) return fail("lookup failed: " + failedLookup);
    (void)someTasks;
    // Journal folds (engine checkpoints; nothing is deleted).
    auto passive = store->checkpointJournal(JournalCheckpointMode::Passive);
    auto truncate = store->checkpointJournal(JournalCheckpointMode::Truncate);
    auto js = store->journalStatus();
    const qint64 walAfter = js.ok() ? qint64(js->walBytes) : -1;
    const bool foldBusy = (truncate.ok() && truncate->busy) || !truncate.ok() || !passive.ok();
    store.reset();
    // Reopen, recount, verify every version.
    auto again = SqliteWorkspaceStore::open(path.toUtf8().toStdString());
    if (!again.ok()) return fail(again.error().code);
    auto store2 = std::move(again).take();
    auto svc2R = WorkspaceService::open(*store2);
    if (!svc2R.ok()) return fail(svc2R.error().code);
    WorkspaceService svc2 = std::move(svc2R).take();
    QJsonObject countsAfter;
    QStringList idsAfter;
    {
        ReadConn rc(path);
        countsAfter = rc.counts();
        idsAfter = rc.revisionIds();
    }
    qint64 verified = 0;
    for (const QString& id : idsAfter)
        if (svc2.snapshotAt(id.toStdString()).ok()) ++verified;
    // The durability check at open may append one durability event when the modes changed; it never removes rows.
    QJsonObject pruning;
    pruning["before"] = countsBefore;
    pruning["after"] = countsAfter;
    bool identical = idsBefore == idsAfter;
    for (const char* t : kTables) {
        const qint64 b = countsBefore[QLatin1String(t)].toInteger(), a = countsAfter[QLatin1String(t)].toInteger();
        if (std::strcmp(t, "events") == 0 ? a < b : a != b) identical = false;
    }
    pruning["identical"] = identical;
    pruning["versions_verified"] = verified;
    QJsonObject o;
    o["status"] = "ok";
    o["open_ms"] = r4(openMs);
    o["lookups"] = lookups;
    o["wal_after_truncate_bytes"] = walAfter;
    o["fold_busy"] = foldBusy;
    o["pruning"] = pruning;
    o["db_bytes"] = qint64(QFileInfo(path).size());
    o["peak_working_set_bytes"] = peakWorkingSet();
    std::printf("RESULT %s\n", QJsonDocument(o).toJson(QJsonDocument::Compact).constData());
    return 0;
}

// The store's statements on growing tables (texts as in src/workspace_qt/sqlite_store.cpp). kind: lookup (must SEARCH
// through an index or key), page (ordered page with LIMIT: may SCAN in key/index order, no temporary sort), bounded
// (SEARCH through an index; a temporary sort is allowed because it orders only the rows of one session).
struct Stmt {
    const char* name;
    const char* kind;
    const char* sql;
};
const Stmt kStatements[] = {
    {"revision_by_id", "lookup", "SELECT id, sequence, branch_id FROM revisions WHERE id = ?"},
    {"revision_parents", "lookup", "SELECT parent_id FROM revision_parents WHERE revision_id = ? ORDER BY ordinal"},
    {"max_sequence", "lookup", "SELECT COALESCE(MAX(sequence), 0) FROM revisions"},
    {"latest_checkpoint", "lookup",
     "SELECT id, branch_id, revision_id, session_id, draft_hash, reason, created_at FROM checkpoints WHERE branch_id = ? "
     "ORDER BY created_at DESC, rowid DESC LIMIT 1"},
    {"events_page", "page", "SELECT id, kind, subject, payload, created_at FROM events ORDER BY seq DESC LIMIT ?"},
    {"events_for_subject", "lookup", "SELECT id, kind, subject, payload, created_at FROM events WHERE subject = ? ORDER BY seq"},
    {"latest_event_of_kind", "lookup", "SELECT payload FROM events WHERE kind = ? ORDER BY seq DESC LIMIT 1"},
    {"session_by_id", "lookup", "SELECT id, branch_id, mode, brief_hash, policy, status, created_at, updated_at FROM sessions WHERE id = ?"},
    {"tasks_of_session", "lookup", "SELECT id, role FROM tasks WHERE session_id = ? ORDER BY rowid"},
    {"task_by_id", "lookup", "SELECT id, role FROM tasks WHERE id = ?"},
    {"task_dependencies_of_session", "bounded",
     "SELECT d.task_id, d.depends_on FROM task_dependencies d JOIN tasks t ON t.id = d.task_id WHERE t.session_id = ? ORDER BY d.rowid"},
    {"candidate_by_id", "lookup",
     "SELECT task_id, attempt_id, base_revision, result_hash, patch_hash, validation, metrics, provenance, created_at FROM candidates WHERE id = ?"},
    {"candidate_exists", "lookup", "SELECT 1 FROM candidates WHERE id = ?"},
    {"candidate_for_attempt", "lookup", "SELECT id FROM candidates WHERE attempt_id = ? ORDER BY rowid LIMIT 1"},
    {"proposal_by_id", "lookup", "SELECT candidate_id, status, created_at, updated_at FROM proposals WHERE id = ?"},
    {"proposals_by_status", "lookup", "SELECT id FROM proposals WHERE status = ? ORDER BY rowid LIMIT ?"},
    {"proposals_page", "page", "SELECT id FROM proposals ORDER BY rowid LIMIT ?"},
    {"decisions_page", "page",
     "SELECT id, kind, proposal_id, base_revision, result_revision, actor, rationale, created_at FROM decisions "
     "ORDER BY created_at DESC, rowid DESC LIMIT ?"},
    {"blob_by_hash", "lookup", "SELECT kind, data FROM blobs WHERE hash = ?"},
};

// The list above is a copy, so a statement of it that the store no longer has would prove nothing: each one, or its part
// from FROM on where the list shortens the columns, must stand in the store's source. Returns 0 when all do.
int runStatements(const QString& source) {
    QFile f(source);
    if (!f.open(QIODevice::ReadOnly)) {
        std::fprintf(stderr, "workspace_scale_bench: cannot read %s\n", qPrintable(source));
        return 2;
    }
    QString text = QString::fromUtf8(f.readAll());
    text.remove(QRegularExpression(QStringLiteral("\"\\s*\"")));  // one text over several lines
    int missing = 0;
    for (const Stmt& s : kStatements) {
        const QString sql = QString::fromLatin1(s.sql), rows = sql.mid(sql.indexOf(QLatin1String(" FROM ")));
        if (text.contains(sql) || (rows.contains(QLatin1String(" WHERE ")) && text.contains(rows))) continue;
        std::fprintf(stderr, "not a statement of the store: %s: %s\n", s.name, s.sql);
        ++missing;
    }
    if (missing) return 1;
    std::printf("workspace_scale statements: OK\n");
    return 0;
}

QJsonArray plansOf(const QString& path, bool* allIndexed) {
    QJsonArray out;
    *allIndexed = true;
    ReadConn rc(path);
    for (const Stmt& s : kStatements) {
        QSqlQuery q(rc.db);
        QJsonArray lines;
        bool indexed = true;
        // Placeholders bound with dummy values: EXPLAIN QUERY PLAN plans the statement without running it.
        q.prepare(QStringLiteral("EXPLAIN QUERY PLAN ") + QLatin1String(s.sql));
        for (const char* ch = s.sql; *ch; ++ch)
            if (*ch == '?') q.addBindValue(QStringLiteral("x"));
        if (!q.exec()) {
            lines.append(QStringLiteral("error: ") + q.lastError().text());
            indexed = false;
        }
        while (q.next()) {
            const QString detail = q.value(3).toString();
            lines.append(detail);
            // A plain SCAN of a table (no index) or a temporary sort reads/sorts the whole table.
            const bool scan = detail.startsWith(QLatin1String("SCAN ")) && !detail.contains(QLatin1String(" USING "));
            if (detail.contains(QLatin1String("TEMP B-TREE")) && std::strcmp(s.kind, "bounded") != 0) indexed = false;
            if (scan && std::strcmp(s.kind, "page") != 0) indexed = false;
        }
        QJsonObject o;
        o["name"] = QString::fromLatin1(s.name);
        o["kind"] = QString::fromLatin1(s.kind);
        o["sql"] = QString::fromLatin1(s.sql);
        o["lines"] = lines;
        o["indexed"] = indexed;
        out.append(o);
        if (!indexed) *allIndexed = false;
        std::printf("plan %-30s %-6s %s:", s.name, s.kind, indexed ? "indexed" : "NOT INDEXED");
        for (const auto& l : lines) std::printf(" [%s]", qPrintable(l.toString()));
        std::printf("\n");
    }
    return out;
}

QString sqliteVersion(const QString& path) {
    ReadConn rc(path);
    QSqlQuery q(rc.db);
    return q.exec(QStringLiteral("SELECT sqlite_version()")) && q.next() ? q.value(0).toString() : QString();
}

QJsonObject runChild(const QStringList& args, bool* ok) {
    QProcess p;
    p.start(QCoreApplication::applicationFilePath(), QStringList{QStringLiteral("workspace_scale_bench")} + args);
    *ok = p.waitForStarted(30000) && p.waitForFinished(-1);
    QJsonObject r;
    for (const QByteArray& line : p.readAllStandardOutput().split('\n'))
        if (line.startsWith("RESULT ")) r = QJsonDocument::fromJson(line.mid(7).trimmed()).object();
    if (r.value(QStringLiteral("status")).toString() != QLatin1String("ok")) *ok = false;
    if (r.isEmpty()) r["status"] = "failed";
    return r;
}

int usage() {
    std::fprintf(stderr, "usage: workspace_scale_bench --out FILE [--sizes 1000,5000] [--samples N] | plans DIR | statements SOURCE\n");
    return 2;
}

}  // namespace

MG_TEST_MAIN_ARGS(workspace_scale_bench, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const QStringList args = QCoreApplication::arguments().mid(1);
    if (args.size() == 4 && args[0] == QLatin1String("build")) return runBuild(args[1].toInt(), args[2], args[3].toInt());
    if (args.size() == 3 && args[0] == QLatin1String("probe")) return runProbe(args[1], args[2].toInt());
    if (args.size() == 2 && args[0] == QLatin1String("statements")) return runStatements(args[1]);
    if (args.size() == 2 && args[0] == QLatin1String("plans")) {
        bool all = false;
        plansOf(QDir(args[1]).filePath(QStringLiteral("workspace.sqlite")), &all);
        return all ? 0 : 1;
    }
    QString out;
    QList<int> sizes{1000, 5000};
    int samples = 100;
    for (int i = 0; i + 1 < args.size(); i += 2) {
        if (args[i] == "--out") out = args[i + 1];
        else if (args[i] == "--samples") samples = std::max(1, args[i + 1].toInt());
        else if (args[i] == "--sizes") {
            sizes.clear();
            for (const QString& s : args[i + 1].split(QLatin1Char(','), Qt::SkipEmptyParts)) sizes << std::max(10, s.toInt());
        } else return usage();
    }
    if (args.size() % 2 != 0 || out.isEmpty() || sizes.isEmpty()) return usage();
    if (QFile::exists(out)) {
        std::fprintf(stderr, "workspace_scale_bench: %s exists; refusing to overwrite\n", qPrintable(out));
        return 3;
    }
    const double loadBefore = cpuLoad();
    bool allOk = true;
    QJsonArray sizeArr;
    QJsonArray plans;
    bool allIndexed = false;
    QString sqlite;
    std::vector<qint64> peaks;
    for (int size : sizes) {
        QTemporaryDir dir;
        if (!dir.isValid()) return 1;
        bool ok = false;
        QJsonObject b = runChild({QStringLiteral("build"), QString::number(size), dir.path(), QString::number(std::min(samples, size))}, &ok);
        std::printf("build %d: %s\n", size, QJsonDocument(b).toJson(QJsonDocument::Compact).constData());
        allOk = allOk && ok;
        bool okp = false;
        QJsonObject pr = runChild({QStringLiteral("probe"), dir.path(), QString::number(samples)}, &okp);
        std::printf("probe %d: %s\n", size, QJsonDocument(pr).toJson(QJsonDocument::Compact).constData());
        allOk = allOk && okp;
        QJsonObject s = pr;
        s["versions"] = size;
        s["build_ms"] = b["build_ms"];
        s["wal_samples"] = b["wal_samples"];
        QJsonArray lk = s["lookups"].toArray();
        lk.append(b["commit"]);
        s["lookups"] = lk;
        s["counts"] = pr["pruning"].toObject()["after"];
        sizeArr.append(s);
        peaks.push_back(pr["peak_working_set_bytes"].toInteger());
        if (size == sizes.back()) {
            const QString path = QDir(dir.path()).filePath(QStringLiteral("workspace.sqlite"));
            plans = plansOf(path, &allIndexed);
            sqlite = sqliteVersion(path);
        }
    }
    const double loadAfter = cpuLoad();
    const double ratio = peaks.size() >= 2 && peaks.front() > 0 ? double(peaks.back()) / double(peaks.front()) : 1.0;
    QJsonObject meta;
    meta["cpu"] = QString::fromStdString(cpuName());
    meta["os"] = QSysInfo::prettyProductName() + QStringLiteral(" kernel ") + QSysInfo::kernelVersion();
    meta["compiler"] = QString::fromStdString(mg::platform::compilerDescription());
    meta["qt"] = QString::fromLatin1(qVersion());
    meta["sqlite"] = sqlite;
    meta["build_config"] = QStringLiteral(MG_STR(MG_BUILD_CONFIG));
    meta["timestamp_utc"] = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    meta["load_before"] = r4(loadBefore);
    meta["load_after"] = r4(loadAfter);
    meta["loaded_host"] = loadBefore > 0.5 || loadAfter > 0.5;
    QJsonObject report;
    report["schema"] = "mg.workspace.scale.v1";
    report["metadata"] = meta;
    report["sizes"] = sizeArr;
    report["plans"] = plans;
    report["memory_ratio"] = r4(ratio);
    report["memory_ratio_ok"] = r4(ratio) <= 1.25;
    QSaveFile f(out);
    if (!f.open(QIODevice::WriteOnly) || f.write(QJsonDocument(report).toJson(QJsonDocument::Indented)) < 0 || !f.commit()) return 1;
    std::printf("workspace_scale_bench: report written (sizes %d, plans %s, memory ratio %.3f)\n", int(sizeArr.size()),
                allIndexed ? "all indexed" : "NOT ALL INDEXED", ratio);
    return allOk && allIndexed ? 0 : 1;
}
