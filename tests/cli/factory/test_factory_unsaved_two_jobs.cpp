// MG-4562 cli.factory_unsaved_two_jobs: `midigenesis_ws factory run --auto-usage --jobs 2` over the fake Claude Code program
// (absolute path; every record a mock; no model, no network). A folder stands where cell 1's stream.jsonl goes. The usage
// readings are not shared here, so the third usage start of the fake is the first after-send reading; it answers after 5 s.
// The stop of MG-3930 must come before that reading: its reply_unsaved event is in events.log while the reading is still
// held, no start line follows it, the run ends with exit 5, and the printed line names the file. NOT: the same run without
// the folder sends all 4. KILL: the runner ended during the held reading. Started again it can't read cell 1's output, so it says that
// and stops before any send (MG-5006 FR-013); the start after it sends the songs that are left, no cell twice, and cell 1 not again.
// The checks go by the order of the events, not by a number of sends: when cell 2 ends before cell 1, its job may start
// cell 3 before cell 1's failure is known, and that is allowed. When cell 1's reply comes while the second job is still reading the
// usage for cell 2, cell 2 rightly never starts (MG-5223); core.factory_run holds a second send under way with a barrier.
// Not seen here: a job that is reading the usage for its own start when cell 1 fails looks at every stop again (MG-4562, MG-5223).
// An extra start line would come before the reply_unsaved line, because that line waits for the same lock, so the order alone
// would look right. core.factory_run and cli.factory_stop_during_usage hold that reading and see it.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLockFile>
#include <QProcess>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <cstdio>
#include <string>

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

QString gHome;

QProcessEnvironment environment(const QStringList& addEnv) {
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    for (const char* k : {"ANTHROPIC_API_KEY", "ANTHROPIC_AUTH_TOKEN", "ANTHROPIC_BASE_URL", "ANTHROPIC_BEDROCK_BASE_URL",
                          "ANTHROPIC_VERTEX_BASE_URL", "ANTHROPIC_FOUNDRY_BASE_URL", "CLAUDE_CODE_OAUTH_TOKEN", "CLAUDE_CODE_USE_BEDROCK",
                          "CLAUDE_CODE_USE_VERTEX", "CLAUDE_CODE_USE_FOUNDRY", "AWS_BEARER_TOKEN_BEDROCK", "FAKE_CLAUDE_USAGE_FIXTURE",
                          "FAKE_CLAUDE_USAGE_EXIT", "FAKE_CLAUDE_MODE", "FAKE_CLAUDE_USAGE_DELAY_MS", "FAKE_CLAUDE_COUNT"})
        env.remove(QString::fromLatin1(k));
    env.remove(QStringLiteral("MG_BUILD_TOKEN_DIR"));
    env.insert("MG_FACTORY_USAGE_RETRY_MS", "50");
    env.insert("MG_TEST_USAGE_LOCK_DIR", gHome);  // the lock only: every reading starts the fake
    env.remove(QStringLiteral("MG_TEST_USAGE_SHARE_DIR"));
    env.insert("FAKE_CLAUDE_FIXTURE", QStringLiteral(MG_CLAUDE_CLI_FIXTURES "/success.jsonl"));
    env.insert("HOME", gHome);
    env.insert("USERPROFILE", gHome);
    env.insert("APPDATA", gHome + "/AppData/Roaming");
    env.insert("LOCALAPPDATA", gHome + "/AppData/Local");
    for (const QString& kv : addEnv) env.insert(kv.section('=', 0, 0), kv.section('=', 1));
    return env;
}

struct Out {
    int code = -1;
    QString out, err;
};
Out run(const QString& exe, const QStringList& args, const QStringList& addEnv = {}) {
    QProcess p;
    p.setProcessEnvironment(environment(addEnv));
    p.start(exe, args);
    if (!p.waitForFinished(180000)) {
        p.kill();
        p.waitForFinished(5000);
    }
    Out o;
    o.code = p.exitStatus() == QProcess::NormalExit ? p.exitCode() : -2;
    o.out = QString::fromUtf8(p.readAllStandardOutput());
    o.err = QString::fromUtf8(p.readAllStandardError());
    return o;
}

void write(const QString& path, const QByteArray& bytes) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    if (f.open(QIODevice::WriteOnly)) (void)f.write(bytes);
}
QByteArray read(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
QString cellDir(const QString& run, int cell, int attempt) {
    return QStringLiteral("%1/cells/%2/attempt-%3").arg(run, QString::number(cell).rightJustified(3, '0'), QString::number(attempt));
}
QJsonObject record(const QString& run, int cell, int attempt) {
    return QJsonDocument::fromJson(read(cellDir(run, cell, attempt) + "/record.json")).object();
}
constexpr const char* kStopLine = "\treply_unsaved\t1\t1\tstopped\tstream.jsonl";
bool startAfterStop(const QByteArray& log) {
    const qsizetype at = log.indexOf(kStopLine);
    return at >= 0 && log.indexOf("\tstart\t", at) >= 0;
}
int starts(const QByteArray& log, int cell) { return static_cast<int>(log.count("\tstart\t" + QByteArray::number(cell) + "\t")); }
QString planSha(const QString& text) {
    const qsizetype at = text.indexOf("plan sha256 ");
    return at < 0 ? QString() : text.mid(at + 12, 64);
}

// A run of the factory with cell 1's stream.jsonl blocked: the folder is made as soon as cell 1's attempt folder appears
// (before the route opens the stream file). Returns false when the folder came too late (the rig lost; the caller tries
// again in a fresh folder). killAfterStop ends the runner during the held reading: the stop is in events.log and the lock of the
// readings has had its owner in it for 1 s. Ended while it takes that lock, the runner would leave a file without an owner, and on
// Linux and macOS such a file is never taken (MG-5236; cli.factory_usage_lock_leftover): the last run here would wait past its limit.
struct Blocked {
    bool rigged = false;
    bool eventDuringRead = false;  // reply_unsaved in events.log before cell 1's usage reading had ended
    bool readingHeld = false;      // killAfterStop: the lock had its owner for 1 s when the runner was ended
    int code = -1;
    QString out;
};
Blocked runBlocked(const QString& ws, const QStringList& args, const QStringList& env, const QString& runDir, bool killAfterStop) {
    Blocked b;
    QProcess p;
    p.setProcessEnvironment(environment(env));
    p.start(ws, args);
    if (!p.waitForStarted(30000)) return b;
    const QString dir1 = cellDir(runDir, 1, 1);
    QElapsedTimer t;
    t.start();
    // waitForFinished also notices that the program has ended; state() alone never changes without an event loop
    while (!QFileInfo::exists(dir1) && t.elapsed() < 60000 && !p.waitForFinished(0)) {}
    QDir().mkpath(dir1 + "/stream.jsonl/in-the-way");
    b.rigged = QFileInfo(dir1 + "/stream.jsonl").isDir();
    // cell 1's end line comes after its own usage reading, so the stop without that line was written before the reading ended
    QByteArray log;
    bool ended = false;
    while (!log.contains(kStopLine) && !ended && t.elapsed() < 120000) {
        ended = p.waitForFinished(10);
        log = read(runDir + "/events.log");
    }
    b.eventDuringRead = log.contains(kStopLine) && !log.contains("\tend\t1\t1\t");
    if (killAfterStop) {
        const QLockFile lock(gHome + "/midigenesis-claude-usage.lock");  // only read here
        QElapsedTimer owned;
        t.restart();
        while (!b.readingHeld && t.elapsed() < 20000 && !p.waitForFinished(10)) {
            qint64 pid = 0;
            QString host, program;
            if (!lock.getLockInfo(&pid, &host, &program)) owned.invalidate();
            else if (!owned.isValid()) owned.start();
            b.readingHeld = owned.isValid() && owned.elapsed() >= 1000;
        }
        p.kill();
        p.waitForFinished(10000);
        return b;
    }
    if (!p.waitForFinished(180000)) {
        p.kill();
        p.waitForFinished(5000);
    }
    b.code = p.exitStatus() == QProcess::NormalExit ? p.exitCode() : -2;
    b.out = QString::fromUtf8(p.readAllStandardOutput()) + QString::fromUtf8(p.readAllStandardError());
    return b;
}

}  // namespace

MG_TEST_MAIN_ARGS(factory_unsaved_two_jobs, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir tmp;
    const QString ws = QStringLiteral(MG_WS_EXE), fake = QStringLiteral(MG_FAKE_CLAUDE);
    const QString d = tmp.path();
    gHome = d + "/home";
    QDir().mkpath(gHome);
    // MG-5323: with a planned use per song, so that both jobs make a song from the start
    write(d + "/arm.json", R"({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"high",)"
                           R"J("max_tokens":8192,"pause_limit":90,"usage_points_per_song":0.1,"cli_version":"0.0.0-fake (Claude Code)"})J");
    write(d + "/pool.json", R"({"schema":"mg.factory.cells/1","cells":[)"
                            R"({"number":1,"title":"One","brief":"a short funk song","seed":1},)"
                            R"({"number":2,"title":"Two","brief":"a second funk song","seed":2},)"
                            R"({"number":3,"title":"Three","brief":"a third funk song","seed":3},)"
                            R"({"number":4,"title":"Four","brief":"a fourth funk song","seed":4}]})");
    write(d + "/ok.txt", "Usage\nCurrent session: 10% used\nresets 3pm\nCurrent week (all models): 20% used\n");
    const QString ok = "FAKE_CLAUDE_USAGE_FIXTURE=" + d + "/ok.txt";

    auto runArgs = [&](const QString& runDir) {
        return QStringList{"factory", "run", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", runDir,
                           "--fake-claude", fake, "--auto-usage", "--jobs", "2"};
    };
    auto prepared = [&](const QString& runDir) {
        Out plan = run(ws, {"factory", "plan", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", runDir, "--auto-usage"});
        check(plan.code == 0 && run(ws, {"factory", "consent", "--run", runDir, "--plan-sha256", planSha(plan.out)}).code == 0,
              "plan and consent");
        return runArgs(runDir);
    };
    auto sent = [&](const QString& runDir, int cell, int attempt) { return QFileInfo::exists(cellDir(runDir, cell, attempt)); };

    // ---- the user path: two jobs, cell 1's stream cannot be stored, a 5 s after-send reading ----
    {
        Blocked b;
        QString r;
        for (int tryNo = 1; tryNo <= 3 && !b.rigged; ++tryNo) {
            r = d + "/run" + QString::number(tryNo);
            const QString count = d + "/count" + QString::number(tryNo) + ".txt";
            b = runBlocked(ws, prepared(r), {ok, "FAKE_CLAUDE_COUNT=" + count, "FAKE_CLAUDE_USAGE_DELAY_MS=5000@3"}, r, false);
        }
        check(b.rigged, "the rig blocked cell 1's stream.jsonl in time");
        const QJsonObject rec = record(r, 1, 1);
        check(b.code == 5 && b.out.contains("stream.jsonl could not be stored; its text is in the attempt's record.json; the run stops"),
              "exit 5 and the line names the file and that the run stops: exit " + std::to_string(b.code) + "\n" + b.out.toStdString());
        const QByteArray log = read(r + "/events.log");
        check(sent(r, 1, 1) && !startAfterStop(log), "SC-001: no send starts after the stop\n" + log.toStdString());
        check(starts(log, 1) == 1 && starts(log, 2) <= 1 && starts(log, 3) <= 1 && starts(log, 4) <= 1, "no cell is sent twice\n" + log.toStdString());
        check(rec.value("state").toString() == "held" && rec.value("code").toString() == "factory.reply_unsaved" &&
                  rec.value("unsaved").toArray().size() == 1 && rec.value("unsaved").toArray().at(0).toObject().value("file").toString() == "stream.jsonl",
              "cell 1's record: held, factory.reply_unsaved, unsaved[0].file stream.jsonl");
        // Cell 2 is under way (stored), booked while its program was still being checked (refused, MG-4562 FR-009), or never booked (MG-5223).
        const QJsonObject two = record(r, 2, 1);
        check(starts(log, 2) == 1 ? two.value("state").toString() == "replied" ||
                                        (two.value("state").toString() == "refused" && two.value("code").toString() == "factory.run_stopping")
                                  : !sent(r, 2, 1),
              "FR-003: a send under way finished and was stored; a song whose program had not started was not sent\n" + log.toStdString());
        check(b.eventDuringRead, "FR-004: the reply_unsaved event is in events.log while the after-send reading is still held");
    }

    // ---- NOT: the same run without the blocking folder sends all 4 ----
    {
        const QString r = d + "/runFree";
        Out o = run(ws, prepared(r), {ok, "FAKE_CLAUDE_COUNT=" + d + "/countFree.txt", "FAKE_CLAUDE_USAGE_DELAY_MS=5000@3"});
        check(o.code == 0 && sent(r, 1, 1) && sent(r, 2, 1) && sent(r, 3, 1) && sent(r, 4, 1) &&
                  !read(r + "/events.log").contains("reply_unsaved"),
              "NOT: without the folder all 4 cells are sent: exit " + std::to_string(o.code));
    }

    // ---- KILL: the runner ended during the held reading, then the same path again ----
    {
        Blocked b;
        QString r;
        for (int tryNo = 1; tryNo <= 3 && !b.rigged; ++tryNo) {
            r = d + "/runKill" + QString::number(tryNo);
            const QString count = d + "/countKill" + QString::number(tryNo) + ".txt";
            b = runBlocked(ws, prepared(r), {ok, "FAKE_CLAUDE_COUNT=" + count, "FAKE_CLAUDE_USAGE_DELAY_MS=5000@3"}, r, true);
        }
        check(b.rigged && b.eventDuringRead, "KILL: the stop was recorded before the runner was ended");
        check(b.readingHeld, "KILL: the runner was ended while it held the lock of the usage readings");
        // The second job may not have booked cell 2 yet; cell 2 is then sent after the restart, and only then.
        check(sent(r, 1, 1) && !startAfterStop(read(r + "/events.log")), "KILL: no send started between the stop and the end");
        const QByteArray before = read(r + "/events.log"), kept = read(cellDir(r, 1, 1) + "/record.json");
        Out told = run(ws, runArgs(r), {ok});
        check(told.code == 5 && (told.out + told.err).contains("factory.isolation_void") && (told.out + told.err).contains("(stream.jsonl) can't be read") &&
                  read(r + "/events.log").count("\tstart\t") == before.count("\tstart\t"),
              "KILL: the next start names the output that can't be read and stops before any send: exit " + std::to_string(told.code) + "\n" +
                  told.out.toStdString() + told.err.toStdString());
        Out again = run(ws, runArgs(r), {ok});
        const QByteArray log = read(r + "/events.log");
        bool once = true;
        for (int cell = 1; cell <= 4; ++cell) once = once && starts(log, cell) == 1 && sent(r, cell, 1) && !sent(r, cell, 2);
        check(once, "KILL: every cell is sent exactly once in all, cell 1 is not sent again: exit " + std::to_string(again.code) + "\n" + log.toStdString() + again.err.toStdString());
        const QString state = record(r, 1, 1).value("state").toString();
        check(again.code == 3 && log.contains("\trecovered\t1\t1\tfailed\tcli.isolation_void") && state != "replied" && read(cellDir(r, 1, 1) + "/record.json") == kept &&
                  QRegularExpression("(^|\\n)1\\t[^\\n]*\\tfailed\\t").match(QString::fromUtf8(read(r + "/status.tsv"))).hasMatch(),
              "KILL: cell 1 stays open for a person, shown as failed, its record as it was (exit 3): exit " + std::to_string(again.code) + ", state " +
                  state.toStdString() + "\n" + read(r + "/status.tsv").toStdString());
    }

    if (failures == 0) std::printf("factory_unsaved_two_jobs: OK\n");
    return failures == 0 ? 0 : 1;
}
