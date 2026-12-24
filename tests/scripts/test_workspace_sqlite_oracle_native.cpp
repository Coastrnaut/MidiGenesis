// MG-1083h governance.workspace_sqlite_oracle_native: native form of the MG-323 independent SQLite workspace oracle
// (tests/scripts/test_workspace_sqlite_oracle.py, which stays registered until research reviews this file; D2 ruling in
// specs/967-mg-967-convert-workspace-oracles/evidence/retained.md). It runs the product fixture
// (workspace_sqlite_fixture) as a separate process, then opens the produced workspace.sqlite read-only through Qt's
// QSQLITE driver and checks it against hand-written constants only: the pinned (version, sha256) list of the ten
// migrations, the table set, the application id and the durability payload keys. No workspace header or library is
// included or linked, and src/workspace is never read at run time (D2 conditions a and b). `--plant schema` changes the
// highest recorded migration hash on a copy and `--plant corrupt` overwrites 64 bytes at offset 4096 of a checkpointed
// copy; both must make the oracle fail (D2 condition d). Ids WSO-<n> name line <n> of the Python oracle.
// Usage: mg_qt_tests workspace_sqlite_oracle_native <fixture-exe> <work-dir> [--program NAME] [--plant schema|corrupt]
// Prints `workspace_sqlite_oracle_native: OK checks=<n>` only when every check passed.
// Assertion map: specs/1083h-mg-1083h-workspace-oracles/evidence/test_workspace_sqlite_oracle.assertion-map.md
#include "files.h"
#include "mg_test_main.h"
#include "report.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QProcess>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QString>
#include <QStringList>
#include <QVariant>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <regex>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

namespace {

// Pinned by hand from the LF-normalised text of src/workspace/schema/NNNN_*.sql (reviewed against the pins in
// src/workspace/schema.cpp when written; never read from either file at run time).
const std::vector<std::pair<int, std::string>> kMigrations = {
    {1, "6706ef98b7844d57cd31a75254febf5a2344b06051caeb210bef46cede570e89"},
    {2, "5aa27547ec9131a28f991029f591281ea94aff7c0631701848e95282fcb34595"},
    {3, "6f45545a3a5176c0101f5c9083a0e4a8046c6b16442ab16ef5e3b20514184bc9"},
    {4, "5df1bd8e8227b0c185b3211564ee37a9fdb8c5a2f97e30de14ccd6506b0a2dc4"},
    {5, "8ab533a5f8755f7d0d6354a76bb65df83ea64bbb6218a963d8c1a6dd8be33d19"},
    {6, "a5d761cec59011a211133ec6a5551a8154c3d87288be13fd7195b99c616a0286"},
    {7, "708b3f77a1447332efc87de8b4ddcafcc5cd2b22e678e7f8814144ccf152ab9d"},
    {8, "dad1545f9d839f65723d0edf1b155763f12f165e512f58c20f90c71b82d528fc"},
    {9, "e95805643ac5e1fa84f872ae57c22db08a7625cf0ec156a224db388a901f5d63"},
    {10, "bbfc3fd60f435947e5a91fa46324de402f25d598a40bff345186e0e711dcf31b"},
    {11, "cfa3ae155cdeeeea7a6d25b46d4b52979cc1640d22ae8146edf65ced0f46eb02"},  // MG-1718 provider audit hash chain
    {12, "ef394a19d312a732d2bf6daa7b6978d15db7913d4c1ff855f5b278bbf9a253f7"},  // MG-2529 concurrent budget guards
};
const std::set<std::string> kTables = {
    "schema_migrations", "workspace", "blobs", "branches", "revisions", "revision_parents", "sessions", "tasks",
    "task_dependencies", "attempts", "candidates", "proposals", "decisions", "events", "checkpoints", "audit",
    "view_preferences", "provider_budgets", "provider_attempts", "provider_audit", "transcript_settings",
    "provider_transcripts", "request_journal", "prompt_history"};
const std::set<std::string> kDurabilityKeys = {"actor", "class", "engine", "foreign_keys", "journal_mode",
                                               "synchronous", "warnings"};
constexpr long long kApplicationId = 1296520011;

std::string str(const QVariant& v) { return v.toString().toStdString(); }

// One connection per path; read-only unless `writable`.
class Db {
public:
    Db(const fs::path& file, bool writable) : name_(QString::fromStdString("wso_" + std::to_string(++counter_))) {
        QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", name_);
        db.setDatabaseName(QString::fromStdWString(file.wstring()));
        if (!writable) {
            db.setConnectOptions("QSQLITE_OPEN_READONLY");
        }
        ok_ = db.open();
    }
    ~Db() {
        {
            QSqlDatabase db = QSqlDatabase::database(name_, false);
            db.close();
        }
        QSqlDatabase::removeDatabase(name_);
    }
    bool ok() const { return ok_; }
    // All rows of a statement (empty on error; `failed` reports an error).
    std::vector<std::vector<QVariant>> rows(const QString& sql, const std::vector<QVariant>& binds = {},
                                            bool* failed = nullptr) {
        QSqlQuery q(QSqlDatabase::database(name_, false));
        q.setForwardOnly(true);
        std::vector<std::vector<QVariant>> out;
        bool good = q.prepare(sql);
        for (const auto& b : binds) {
            q.addBindValue(b);
        }
        good = good && q.exec();
        while (good && q.next()) {
            std::vector<QVariant> row;
            for (int i = 0; i < q.record().count(); ++i) {
                row.push_back(q.value(i));
            }
            out.push_back(std::move(row));
        }
        if (failed) {
            *failed = !good;
        }
        return out;
    }
    QVariant one(const QString& sql) {
        auto r = rows(sql);
        return r.empty() || r[0].empty() ? QVariant() : r[0][0];
    }

private:
    static inline int counter_ = 0;
    QString name_;
    bool ok_ = false;
};

// Copies the produced workspace into <work>/planted and applies one planted defect; returns the planted file.
fs::path plant(const fs::path& work, const std::string& kind) {
    const fs::path dir = work / "planted";
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir);
    for (const char* suffix : {"", "-wal", "-shm"}) {
        const fs::path src = work / (std::string("workspace.sqlite") + suffix);
        if (fs::exists(src)) {
            fs::copy_file(src, dir / src.filename(), fs::copy_options::overwrite_existing);
        }
    }
    const fs::path file = dir / "workspace.sqlite";
    {
        Db db(file, true);
        db.rows("PRAGMA wal_checkpoint(TRUNCATE)");
        if (kind == "schema") {
            db.rows("UPDATE schema_migrations SET sha256 = '0000000000000000000000000000000000000000000000000000000000000000' "
                    "WHERE version = (SELECT max(version) FROM schema_migrations)");
            db.rows("PRAGMA wal_checkpoint(TRUNCATE)");
        }
    }
    if (kind == "corrupt") {
        std::fstream f(file, std::ios::in | std::ios::out | std::ios::binary);
        f.seekp(4096);
        const std::string junk(64, '\xFF');
        f.write(junk.data(), static_cast<std::streamsize>(junk.size()));
    }
    std::printf("planted %s defect in %s\n", kind.c_str(), file.string().c_str());
    return file;
}

}  // namespace

MG_TEST_MAIN_ARGS(workspace_sqlite_oracle_native, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    std::vector<std::string> pos;
    std::string program;
    std::string plantKind;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--program" && i + 1 < argc) {
            program = argv[++i];
        } else if (a == "--plant" && i + 1 < argc) {
            plantKind = argv[++i];
        } else if (a != "workspace_sqlite_oracle_native") {
            pos.push_back(a);
        }
    }
    mgh::Report R("workspace_sqlite_oracle_native");
    if (!R.check(pos.size() == 2, "WSO-ARGS", "usage: <fixture-exe> <work-dir> [--program NAME] [--plant schema|corrupt]") ||
        !R.check(plantKind.empty() || plantKind == "schema" || plantKind == "corrupt", "WSO-ARGS", "unknown plant")) {
        return R.finish();
    }
    const std::string workText = pos[1];
    const fs::path work = fs::path(workText);

    // WSO-053..056: run the fixture; its last stdout line is the expected counts.
    QProcess proc;
    QStringList args;
    if (!program.empty()) {
        args << QString::fromStdString(program);
    }
    args << QString::fromStdWString(work.wstring());
    proc.start(QString::fromStdString(pos[0]), args);
    const bool finished = proc.waitForFinished(120000);
    if (!R.check(finished && proc.exitStatus() == QProcess::NormalExit && proc.exitCode() == 0, "WSO-056",
                 "fixture exited " + std::to_string(proc.exitCode()) + ": " +
                     QString::fromUtf8(proc.readAllStandardError()).trimmed().toStdString())) {
        return R.finish();
    }
    const QList<QByteArray> outLines = proc.readAllStandardOutput().trimmed().split('\n');
    const QJsonObject expected = QJsonDocument::fromJson(outLines.isEmpty() ? QByteArray() : outLines.last().trimmed()).object();
    if (!R.check(!expected.isEmpty(), "WSO-059", "fixture printed no JSON report")) {
        return R.finish();
    }

    fs::path file = work / "workspace.sqlite";
    if (!plantKind.empty()) {
        file = plant(work, plantKind);
    }
    int revisionCount = 0;
    int blobCount = 0;
    {
        Db con(file, false);
        if (!R.check(con.ok(), "WSO-061", "QSQLITE could not open the workspace read-only")) {
            return R.finish();
        }
        R.check(str(con.one("PRAGMA journal_mode")) == "wal", "WSO-068", "journal_mode is not wal");
        R.check(con.one("PRAGMA application_id").toLongLong() == kApplicationId, "WSO-069", "application_id mismatch");
        // WSO-072: the pinned list is versions 1..n without gaps (the Python compared the product files with its list).
        bool consecutive = true;
        for (size_t i = 0; i < kMigrations.size(); ++i) {
            consecutive = consecutive && kMigrations[i].first == static_cast<int>(i + 1) && kMigrations[i].second.size() == 64;
        }
        R.check(consecutive, "WSO-072", "pinned migration list is not 1..n with 64-hex hashes");
        R.check(con.one("PRAGMA user_version").toInt() == kMigrations.back().first, "WSO-074",
                "user_version is not the highest migration");
        R.check(str(con.one("PRAGMA integrity_check")) == "ok", "WSO-075", "integrity_check failed");
        bool fkFailed = false;
        const auto fk = con.rows("PRAGMA foreign_key_check", {}, &fkFailed);
        R.check(!fkFailed && fk.empty(), "WSO-076", "foreign_key_check reported violations");
        std::set<std::string> tables;
        for (const auto& r : con.rows("SELECT name FROM sqlite_schema WHERE type = 'table'")) {
            tables.insert(str(r[0]));
        }
        std::string missing;
        for (const auto& t : kTables) {
            if (!tables.count(t)) {
                missing += t + " ";
            }
        }
        R.check(missing.empty(), "WSO-078", "missing tables " + missing);
        std::vector<std::pair<int, std::string>> rec;
        for (const auto& r : con.rows("SELECT version, sha256 FROM schema_migrations ORDER BY version")) {
            rec.emplace_back(r[0].toInt(), str(r[1]));
        }
        R.check(rec == kMigrations, "WSO-080", "schema_migrations rows differ from the pinned list");

        const auto blobs = con.rows("SELECT hash, kind, size, data FROM blobs");
        blobCount = static_cast<int>(blobs.size());
        std::map<std::string, std::string> kinds;
        for (const auto& b : blobs) {
            const std::string h = str(b[0]);
            const std::string kind = str(b[1]);
            const long long size = b[2].toLongLong();
            const QByteArray data = b[3].toByteArray();
            const std::string header = "mgblob1 " + kind + " " + std::to_string(size) + std::string(1, '\0');
            const std::string name = mgh::sha256Hex(header + std::string(data.constData(), static_cast<size_t>(data.size())));
            R.check(name == h && data.size() == size, "WSO-085", "blob " + h + " does not match its content address");
            kinds[h] = kind;
        }
        const auto revs = con.rows("SELECT id, sequence, envelope_hash FROM revisions ORDER BY sequence");
        revisionCount = static_cast<int>(revs.size());
        bool seqOk = true;
        std::map<std::string, long long> seqOf;
        for (size_t i = 0; i < revs.size(); ++i) {
            seqOk = seqOk && revs[i][1].toLongLong() == static_cast<long long>(i + 1);
            seqOf[str(revs[i][0])] = revs[i][1].toLongLong();
        }
        R.check(seqOk, "WSO-088", "sequences not 1..n");
        R.check(revisionCount == expected.value("revisions").toInt(-1), "WSO-089",
                "revisions " + std::to_string(revisionCount) + " != " + std::to_string(expected.value("revisions").toInt(-1)));
        for (const auto& r : revs) {
            const std::string rid = str(r[0]);
            const std::string env = str(r[2]);
            R.check(kinds.count(env) && kinds[env] == "envelope", "WSO-092", "revision " + rid + " envelope blob missing or wrong kind");
            const auto data = con.rows("SELECT data FROM blobs WHERE hash = ?", {QVariant(QString::fromStdString(env))});
            const QJsonObject envelope =
                QJsonDocument::fromJson(data.empty() ? QByteArray() : data[0][0].toByteArray()).object();
            R.check(envelope.value("schema").toString() == "mg.revision.envelope/1", "WSO-094", "revision " + rid + " envelope schema");
            for (const char* part : {"score", "constraints", "locks"}) {
                const std::string ref = envelope.value(part).toString().toStdString();
                R.check(kinds.count(ref) && kinds[ref] == part, "WSO-096", "revision " + rid + " component " + part + " missing");
            }
        }
        std::map<std::string, std::map<int, std::string>> parents;
        for (const auto& p : con.rows("SELECT revision_id, ordinal, parent_id FROM revision_parents")) {
            parents[str(p[0])][p[1].toInt()] = str(p[2]);
        }
        int merges = 0;
        for (const auto& [rid, ps] : parents) {
            merges += ps.size() > 1 ? 1 : 0;
        }
        R.check(merges == expected.value("mergeParents").toInt(-1), "WSO-101", "merge revisions " + std::to_string(merges));
        const auto branches = con.rows("SELECT name, head_revision FROM branches");
        R.check(static_cast<int>(branches.size()) == expected.value("branches").toInt(-1), "WSO-104",
                "branches " + std::to_string(branches.size()));
        for (const auto& b : branches) {
            const std::string name = str(b[0]);
            std::string cur = str(b[1]);
            int steps = 0;
            while (parents.count(cur) && parents[cur].count(0) && steps < 1000) {
                const std::string nxt = parents[cur][0];
                R.check(seqOf.count(nxt) && seqOf.count(cur) && seqOf[nxt] < seqOf[cur], "WSO-109",
                        "branch " + name + ": parent sequence not lower");
                cur = nxt;
                ++steps;
            }
            R.check(seqOf.count(cur) && seqOf[cur] == 1, "WSO-111", "branch " + name + " does not reach the initial revision");
        }
        R.check(con.one("SELECT count(*) FROM checkpoints").toInt() == expected.value("checkpoints").toInt(-1), "WSO-112",
                "checkpoint count");
        const auto draft = con.rows("SELECT b.kind FROM checkpoints c JOIN blobs b ON b.hash = c.draft_hash");
        R.check(draft.size() == 1 && str(draft[0][0]) == "draft", "WSO-114", "checkpoint draft blob missing");
        std::vector<std::string> dur;
        for (const auto& r : con.rows("SELECT payload FROM events WHERE kind = 'durability.verified' ORDER BY seq")) {
            dur.push_back(str(r[0]));
        }
        R.check(!dur.empty(), "WSO-118", "no durability.verified event recorded");
        if (!dur.empty()) {
            const QJsonObject rec2 = QJsonDocument::fromJson(QByteArray::fromStdString(dur.back())).object();
            std::set<std::string> keys;
            for (const QString& k : rec2.keys()) {
                keys.insert(k.toStdString());
            }
            R.check(keys == kDurabilityKeys, "WSO-121", "durability payload keys differ");
            R.check(rec2.value("journal_mode").toString().toStdString() == str(con.one("PRAGMA journal_mode")), "WSO-123",
                    "recorded journal mode differs from the file's");
            const QJsonValue sync = rec2.value("synchronous");
            const bool syncOk = sync.isDouble() && (sync.toDouble() == 2.0 || sync.toDouble() == 3.0);
            R.check(rec2.value("class").toString() == "durable" && syncOk && rec2.value("foreign_keys") == QJsonValue(true),
                    "WSO-124", "durability record class/synchronous/foreign_keys");
            const QJsonValue engine = rec2.value("engine");
            R.check(engine.isString() && std::regex_match(engine.toString().toStdString(), std::regex(R"(\d+\.\d+\.\d+)")),
                    "WSO-126", "engine version format");
            std::string native = workText;
            std::string back = workText;
            for (auto& c : back) {
                c = c == '/' ? '\\' : c;
            }
            for (auto& c : native) {
                c = c == '\\' ? '/' : c;
            }
            bool noPath = true;
            for (const auto& p : dur) {
                noPath = noPath && p.find(native) == std::string::npos && p.find(back) == std::string::npos &&
                         p.find("workspace.sqlite") == std::string::npos;
            }
            R.check(noPath, "WSO-127", "durability record contains a path");
        }
    }
    std::printf("workspace_sqlite_oracle_native: qt sqlite; %d revisions, %d blobs\n", revisionCount, blobCount);
    return R.finish();
}
