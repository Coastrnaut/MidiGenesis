// MG-490: provider audit persistence on real SQLite workspace files (mg_workspace_qt). Entries survive close and
// reopen with identical fields; an entry linked to a committed revision's score is found from that score after reopen
// and the stored score bytes re-hash to it exactly; a candidate link works against a candidate row (seeded with raw
// SQL here because candidate creation arrives with MG-363); no prompt or answer marker reaches the database files;
// a version-2 workspace upgrades to the current schema.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include "midigenesis/workspace/content_hash.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/schema.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;
namespace ai = mg::ai;

namespace {
const char* kPromptMarker = "PROMPT-MARKER-5e2a";
const char* kAnswerMarker = "ANSWER-MARKER-c41f";

class FixedProvider : public ai::ModelProvider {
public:
    std::string name() const override { return "mock:fixed"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::offlineCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ai::StructuredResponse r;
        r.ok = true;
        r.text = kAnswerMarker;
        r.providerName = name();
        r.isMock = true;
        r.model = "local-model";
        r.usage.inputTokens = 5;
        r.usage.outputTokens = 9;
        r.usage.reported = true;
        return r;
    }
};

ai::StructuredRequest request() {
    ai::StructuredRequest r;
    r.model = "local-model";
    r.system = "system";
    r.turns.push_back(ai::ChatTurn{"user", kPromptMarker, {}, {}});
    r.maxTokens = 16;
    return r;
}

QByteArray allBytes(const QString& dir) {
    QByteArray out;
    for (const auto& name : QDir(dir).entryList(QDir::Files)) {
        QFile f(QDir(dir).filePath(name));
        if (f.open(QIODevice::ReadOnly)) out += f.readAll();
    }
    return out;
}
}  // namespace

class TestProviderAuditSqlite : public QObject {
    Q_OBJECT
private slots:
    void auditSurvivesRestartAndLinksExactResult() {
        QTemporaryDir dir;
        const std::string path = dir.filePath(QStringLiteral("workspace.sqlite")).toUtf8().toStdString();
        std::vector<ProviderAuditRecord> before;
        std::string scoreHash;
        RevisionId revision;
        std::int64_t linkedSeq = 0;
        {
            auto store = SqliteWorkspaceStore::open(path);
            QVERIFY(store.ok());
            auto svc = WorkspaceService::create(*store.value(), "audit");
            QVERIFY(svc.ok());
            auto snap = svc->snapshot("main");
            QVERIFY(snap.ok());
            scoreHash = snap->revision.scoreHash;
            revision = snap->revision.id;
            DirectAuditPort port(*store.value());
            FixedProvider inner;
            PersistentAuditProvider audited(inner, port, AuditBinding{"song", "arranger", "prof_local"});
            QVERIFY(audited.send(request()).ok);
            QVERIFY(audited.send(request()).ok);
            QCOMPARE(audited.auditFailures(), 0);
            ProviderAuditLog log(*store.value());
            linkedSeq = *audited.lastSeq();
            QVERIFY(log.link(linkedSeq, ResultLink{scoreHash, std::nullopt, revision}).ok());
            before = log.entries(100).value();
        }
        {
        auto store = SqliteWorkspaceStore::open(path);
        QVERIFY(store.ok());
        ProviderAuditLog log(*store.value());
        const auto after = log.entries(100).value();
        QCOMPARE(after.size(), before.size());
        QCOMPARE(after.size(), std::size_t(2));
        for (std::size_t i = 0; i < after.size(); ++i) {
            QCOMPARE(after[i].seq, before[i].seq);
            QCOMPARE(after[i].requestHash, before[i].requestHash);
            QVERIFY(after[i].responseHash == before[i].responseHash);
            QCOMPARE(after[i].model, before[i].model);
            QVERIFY(after[i].inputTokens == before[i].inputTokens);
            QVERIFY(after[i].resultHash == before[i].resultHash);
            QVERIFY(after[i].outcome == AuditOutcome::Completed);
        }
        const auto linked = log.forResult(scoreHash).value();
        QCOMPARE(linked.size(), std::size_t(1));
        QCOMPARE(linked.front().seq, linkedSeq);
        QVERIFY(linked.front().revision && *linked.front().revision == revision);
        {
            auto rd = store.value()->read();
            QVERIFY(rd.ok());
            auto bytes = rd.value()->blobs().get(scoreHash, BlobKind::Score);
            QVERIFY(bytes.ok());
            QCOMPARE(contentHash(BlobKind::Score, bytes.value()), scoreHash);
            auto rev = rd.value()->revision(revision);
            QVERIFY(rev.ok() && rev.value() && rev.value()->scoreHash == scoreHash);
        }
        auto problems = store.value()->integrityProblems();
        QVERIFY(problems.ok() && problems.value().empty());
        }  // store closed: the WAL is checkpointed into the database file
        const QByteArray files = allBytes(dir.path());
        QVERIFY(!files.contains(kPromptMarker));
        QVERIFY(!files.contains(kAnswerMarker));
    }

    void candidateLink() {
        QTemporaryDir dir;
        const QString file = dir.filePath(QStringLiteral("workspace.sqlite"));
        const std::string path = file.toUtf8().toStdString();
        std::string scoreHash, revision, branch;
        std::int64_t seq = 0;
        {
            auto store = SqliteWorkspaceStore::open(path);
            auto svc = WorkspaceService::create(*store.value(), "audit");
            QVERIFY(svc.ok());
            auto snap = svc->snapshot("main").value();
            scoreHash = snap.revision.scoreHash;
            revision = snap.revision.id.str();
            branch = snap.branch.id.str();
            FixedProvider p;
            auto e = auditEntryFromExchange(AuditBinding{"song", "melody", "prof"}, p, request(), p.send(request()), std::nullopt, utcNow());
            seq = ProviderAuditLog(*store.value()).append(e).value();
        }
        const std::string ses = processIdGenerator().next<IdKind::Session>().value().str();
        const std::string tsk = processIdGenerator().next<IdKind::Task>().value().str();
        const CandidateId cnd = processIdGenerator().next<IdKind::Candidate>().value();
        {
            QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("seed"));
            db.setDatabaseName(file);
            QVERIFY(db.open());
            QSqlQuery q(db);
            const QString ts = QStringLiteral("2026-11-30T00:00:00.000Z");
            QVERIFY(q.prepare(QStringLiteral("INSERT INTO sessions VALUES (?, ?, 'guided', NULL, '', 'active', ?, ?)")));
            for (const QString& v : {QString::fromStdString(ses), QString::fromStdString(branch), ts, ts}) q.addBindValue(v);
            QVERIFY(q.exec());
            QVERIFY(q.prepare(QStringLiteral("INSERT INTO tasks VALUES (?, ?, 'melody', '', ?, '', '', 'prof', 0, 1, 'waiting_review', '', ?, ?)")));
            for (const QString& v : {QString::fromStdString(tsk), QString::fromStdString(ses), QString::fromStdString(revision), ts, ts})
                q.addBindValue(v);
            QVERIFY(q.exec());
            QVERIFY(q.prepare(QStringLiteral("INSERT INTO candidates VALUES (?, ?, NULL, ?, ?, NULL, 'valid', '{}', '', ?)")));
            for (const QString& v : {QString::fromStdString(cnd.str()), QString::fromStdString(tsk), QString::fromStdString(revision),
                                     QString::fromStdString(scoreHash), ts})
                q.addBindValue(v);
            QVERIFY(q.exec());
            q = QSqlQuery();
            db.close();
        }
        QSqlDatabase::removeDatabase(QStringLiteral("seed"));
        auto store = SqliteWorkspaceStore::open(path);
        ProviderAuditLog log(*store.value());
        const CandidateId missing = processIdGenerator().next<IdKind::Candidate>().value();
        QCOMPARE(QString::fromStdString(log.link(seq, ResultLink{scoreHash, missing, std::nullopt}).error().code), QStringLiteral("ws.audit.candidate"));
        QVERIFY(log.link(seq, ResultLink{scoreHash, cnd, std::nullopt}).ok());
        auto e = log.entry(seq).value();
        QVERIFY(e && e->candidate && *e->candidate == cnd);
    }

    void versionTwoWorkspaceUpgrades() {
        QTemporaryDir dir;
        const QString file = dir.filePath(QStringLiteral("v2.sqlite"));
        {
            QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("v2_builder"));
            db.setDatabaseName(file);
            QVERIFY(db.open());
            QSqlQuery q(db);
            QVERIFY(q.exec(QStringLiteral("PRAGMA journal_mode = WAL")));
            QVERIFY(q.exec(QStringLiteral("BEGIN")));
            for (std::size_t i = 0; i < 2; ++i) {
                const auto& m = migrations()[i];
                for (const auto& stmt : splitSqlStatements(std::string(m.sql))) QVERIFY2(q.exec(QString::fromStdString(stmt)), stmt.c_str());
                QVERIFY(q.prepare(QStringLiteral("INSERT INTO schema_migrations (version, name, sha256, applied_at) VALUES (?, ?, ?, ?)")));
                q.addBindValue(m.version);
                q.addBindValue(QString::fromUtf8(m.name.data(), static_cast<qsizetype>(m.name.size())));
                q.addBindValue(QString::fromUtf8(m.sha256.data(), static_cast<qsizetype>(m.sha256.size())));
                q.addBindValue(QStringLiteral("2026-11-30T00:00:00.000Z"));
                QVERIFY(q.exec());
            }
            QVERIFY(q.exec(QStringLiteral("COMMIT")));
            q = QSqlQuery();
            db.close();
        }
        QSqlDatabase::removeDatabase(QStringLiteral("v2_builder"));
        auto store = SqliteWorkspaceStore::open(file.toUtf8().toStdString());
        QVERIFY2(store.ok(), store.ok() ? "" : store.error().message.c_str());
        QCOMPARE(store.value()->diagnostics()->userVersion, kSchemaVersion);
        QVERIFY(WorkspaceService::create(*store.value(), "upgraded").ok());
        FixedProvider p;
        QVERIFY(ProviderAuditLog(*store.value())
                    .append(auditEntryFromExchange(AuditBinding{"s", "r", "p"}, p, request(), p.send(request()), std::nullopt, utcNow()))
                    .ok());
    }
};

MG_QTEST_GUILESS_MAIN(test_provider_audit_sqlite, TestProviderAuditSqlite)
#include "test_provider_audit_sqlite.moc"
