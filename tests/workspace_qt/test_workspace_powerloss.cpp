// MG-351: process-termination and simulated write-failure tests at transaction boundaries (real SQLite files).
// 1. A helper process (tests/tools/workspace_powerloss_child.cpp) saves versions and acknowledges each one ("ACK") only
//    after the commit returned. It is terminated (TerminateProcess on itself, from the statement hook) before and after
//    EVERY statement of its third save's write transaction. After each termination the file is reopened from this
//    process: every acknowledged version is present with the same envelope hash; the version being saved is present
//    only when the commit statement had run, and then complete; the integrity check is clean; a new save works.
// 2. Ten cycles on one file, killing the helper from outside right after it printed READY or an ACK: no acknowledged
//    version is ever lost, integrity stays clean.
// 3. In-process simulated write failure (ws.store.io from the statement hook) at every statement of one commit: the
//    commit fails, nothing of it is visible (head, versions, events, blob list unchanged), integrity is clean, a retry
//    commits.
// Process termination does not model drive caches or power loss: NO hardware power-cut result is produced or claimed.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>

#include <map>
#include <string>
#include <vector>

#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {

struct Run {
    int exitCode = -1;
    std::vector<std::pair<std::string, std::string>> acks;  // version id, envelope hash
    std::map<int, int> statements;                          // save -> statement count (--count)
    QString err;
};

Run runChild(const QString& db, int saves, const QStringList& extra) {
    QProcess p;
    p.start(QStringLiteral(MG_POWERLOSS_CHILD), QStringList{QStringLiteral(MG_POWERLOSS_CHILD_PROGRAM), db, QString::number(saves)} + extra);
    Run r;
    if (!p.waitForFinished(60000)) {
        p.kill();
        p.waitForFinished();
    }
    r.exitCode = p.exitCode();
    for (const QByteArray& line : p.readAllStandardOutput().split('\n')) {
        const QList<QByteArray> f = line.trimmed().split(' ');
        if (f.size() == 4 && f[0] == "ACK") r.acks.emplace_back(f[2].toStdString(), f[3].toStdString());
        if (f.size() == 3 && f[0] == "STATEMENTS") r.statements[f[1].toInt()] = f[2].toInt();
    }
    r.err = QString::fromUtf8(p.readAllStandardError());
    return r;
}

struct Reopened {
    std::map<std::string, std::string> versions;  // id -> envelope hash
    std::size_t count = 0;
    std::size_t problems = 999;
    bool allDecode = false;
    bool nextSaveOk = false;
};

Reopened reopen(const QString& db, bool trySave) {
    Reopened o;
    auto store = SqliteWorkspaceStore::open(db.toStdString());
    if (!store.ok()) return o;
    auto svc = WorkspaceService::open(*store.value());
    if (!svc.ok()) return o;
    auto h = svc.value().history("main", kMaxHistoryLimit);
    if (!h.ok()) return o;
    o.allDecode = true;
    for (const auto& v : h.value()) {
        o.versions[v.record.id.str()] = v.record.envelopeHash;
        if (!svc.value().snapshotAt(v.record.id.str()).ok()) o.allDecode = false;
    }
    o.count = h.value().size();
    auto p = store.value()->integrityProblems();
    if (p.ok()) o.problems = p.value().size();
    if (trySave) {
        auto head = svc.value().snapshot("main");
        mg::Composition c = head.value().envelope.score;
        c.title = "after reopen";
        ChangeRequest r;
        r.branch = "main";
        r.baseToken = head.value().token.str();
        r.proposed = envelopeFromScore(c).value();
        r.reason = "after reopen";
        o.nextSaveOk = svc.value().commit(r, Actor::user()).ok();
    }
    return o;
}

}  // namespace

class TestWorkspacePowerloss : public QObject {
    Q_OBJECT
private slots:
    void terminationAtEveryStatement();
    void repeatedKillsBetweenSaves();
    void simulatedWriteFailureAtEveryStatement();
};

void TestWorkspacePowerloss::terminationAtEveryStatement() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    // Counting run on a scratch file: statements of save 3.
    const Run counting = runChild(dir.filePath("count.sqlite"), 3, {QStringLiteral("--count")});
    QCOMPARE(counting.exitCode, 0);
    const int k = counting.statements.at(3);
    QVERIFY2(k >= 3, "a save is expected to need several statements");
    // The base file: a workspace with two saves.
    const QString base = dir.filePath("base.sqlite");
    const Run prep = runChild(base, 2, {});
    QCOMPARE(prep.exitCode, 0);
    QCOMPARE(prep.acks.size(), std::size_t(2));
    const Reopened baseState = reopen(base, false);
    int cases = 0, inflightPresent = 0;
    for (int statement = 1; statement <= k; ++statement) {
        for (const bool after : {false, true}) {
            const QString db = dir.filePath(QStringLiteral("kill-%1-%2.sqlite").arg(statement).arg(after ? "after" : "before"));
            QVERIFY(QFile::copy(base, db));
            const Run r = runChild(db, 5, {QStringLiteral("--kill"), QStringLiteral("3"), QString::number(statement), after ? "after" : "before"});
            QVERIFY2(r.exitCode == 9, qPrintable(QStringLiteral("statement %1: exit %2 %3").arg(statement).arg(r.exitCode).arg(r.err)));
            QCOMPARE(r.acks.size(), std::size_t(2));  // saves 1 and 2 of this run were acknowledged; save 3 never was
            const Reopened o = reopen(db, true);
            // Every acknowledged version (base + this run) is present with the same content.
            for (const auto& [id, hash] : baseState.versions) QCOMPARE(QString::fromStdString(o.versions.count(id) ? o.versions.at(id) : ""), QString::fromStdString(hash));
            for (const auto& [id, hash] : r.acks) QCOMPARE(QString::fromStdString(o.versions.count(id) ? o.versions.at(id) : ""), QString::fromStdString(hash));
            const std::size_t acked = baseState.count + r.acks.size();
            const bool extra = o.count == acked + 1;
            QVERIFY2(o.count == acked || (extra && after && statement == k),
                     qPrintable(QStringLiteral("statement %1 %2: %3 versions, %4 acknowledged").arg(statement).arg(after ? "after" : "before").arg(o.count).arg(acked)));
            if (extra) ++inflightPresent;
            QVERIFY(o.allDecode);  // nothing partial: every stored version decodes completely
            QCOMPARE(o.problems, std::size_t(0));
            QVERIFY(o.nextSaveOk);
            qInfo("MG-351 kill save 3 statement %d/%d %s: acked kept, %s, integrity ok", statement, k, after ? "after " : "before",
                  extra ? "in-flight version complete" : "in-flight version absent");
            ++cases;
        }
    }
    qInfo("MG-351 termination points tested: %d (in-flight present in %d, only after the commit statement)", cases, inflightPresent);
}

void TestWorkspacePowerloss::repeatedKillsBetweenSaves() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString db = dir.filePath("cycles.sqlite");
    std::map<std::string, std::string> acknowledged;
    for (int cycle = 0; cycle < 10; ++cycle) {
        QProcess p;
        p.start(QStringLiteral(MG_POWERLOSS_CHILD), QStringList{QStringLiteral(MG_POWERLOSS_CHILD_PROGRAM), db, QStringLiteral("1000")});
        QVERIFY(p.waitForStarted(10000));
        const int killAfterAcks = cycle % 4;  // 0 = right after READY, before any save
        int acks = 0;
        QByteArray buffer;
        bool killed = false;
        while (!killed && p.waitForReadyRead(20000)) {
            buffer += p.readAllStandardOutput();
            int nl;
            while (!killed && (nl = buffer.indexOf('\n')) >= 0) {
                const QList<QByteArray> f = buffer.left(nl).trimmed().split(' ');
                buffer.remove(0, nl + 1);
                if (f.size() == 4 && f[0] == "ACK") {
                    acknowledged[f[2].toStdString()] = f[3].toStdString();
                    ++acks;
                }
                if ((f.value(0) == "READY" && killAfterAcks == 0) || (f.value(0) == "ACK" && acks == killAfterAcks)) {
                    p.kill();  // TerminateProcess from outside, at a point after an acknowledgement
                    killed = true;
                }
            }
        }
        QVERIFY(killed);
        p.waitForFinished(10000);
        // ACK lines already in the pipe after the kill point are acknowledged too.
        buffer += p.readAllStandardOutput();
        for (const QByteArray& line : buffer.split('\n')) {
            const QList<QByteArray> f = line.trimmed().split(' ');
            if (f.size() == 4 && f[0] == "ACK") acknowledged[f[2].toStdString()] = f[3].toStdString();
        }
        const Reopened o = reopen(db, false);
        for (const auto& [id, hash] : acknowledged)
            QCOMPARE(QString::fromStdString(o.versions.count(id) ? o.versions.at(id) : ""), QString::fromStdString(hash));
        QCOMPARE(o.problems, std::size_t(0));
        QVERIFY(o.allDecode);
    }
    qInfo("MG-351 kill cycles: 10, acknowledged versions kept: %d", static_cast<int>(acknowledged.size()));
}

void TestWorkspacePowerloss::simulatedWriteFailureAtEveryStatement() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const std::string db = dir.filePath("simulated.sqlite").toStdString();
    auto store = SqliteWorkspaceStore::open(db);
    QVERIFY(store.ok());
    auto svc = WorkspaceService::create(*store.value(), "simulated");
    QVERIFY(svc.ok());
    auto commitOnce = [&](int offset) {
        auto head = svc.value().snapshot("main");
        mg::Composition c = head.value().envelope.score;
        c.title = "simulated " + std::to_string(offset);
        ChangeRequest r;
        r.branch = "main";
        r.baseToken = head.value().token.str();
        r.proposed = envelopeFromScore(c).value();
        r.reason = "simulated " + std::to_string(offset);
        return svc.value().commit(r, Actor::user());
    };
    // Count the statements of one commit.
    int k = 0;
    store.value()->setStatementHookForTest([&](const StatementInfo& i) -> std::optional<mg::Error> {
        if (i.phase == StatementPhase::Before) k = std::max(k, i.index);
        return std::nullopt;
    });
    QVERIFY(commitOnce(0).ok());
    QVERIFY(k >= 3);
    for (int statement = 1; statement <= k; ++statement) {
        auto summary = summarizeSnapshot(*store.value()->read().value());
        QVERIFY(summary.ok());
        const auto headBefore = svc.value().snapshot("main").value().revision.id;
        store.value()->setStatementHookForTest([&](const StatementInfo& i) -> std::optional<mg::Error> {
            if (i.phase == StatementPhase::Before && i.index == statement)
                return mg::Error{"ws.store.io", "simulated write failure"};
            return std::nullopt;
        });
        auto failed = commitOnce(statement);
        QVERIFY2(!failed.ok(), qPrintable(QStringLiteral("statement %1 did not fail").arg(statement)));
        store.value()->setStatementHookForTest({});
        auto after = summarizeSnapshot(*store.value()->read().value());
        QVERIFY(after.ok());
        QVERIFY(after.value() == summary.value());  // versions, blobs, events, heads: nothing partial
        QCOMPARE(svc.value().snapshot("main").value().revision.id, headBefore);
        auto problems = store.value()->integrityProblems();
        QVERIFY(problems.ok() && problems.value().empty());
        QVERIFY(commitOnce(100 + statement).ok());  // the next save works
        qInfo("MG-351 simulated write failure at statement %d/%d: nothing partial, retry ok", statement, k);
    }
}

MG_QTEST_GUILESS_MAIN(test_workspace_powerloss, TestWorkspacePowerloss)
#include "test_workspace_powerloss.moc"
