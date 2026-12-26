// MG-4562 cli.factory_unsaved_two_jobs: `midigenesis_ws factory run --auto-usage --jobs 2` over the fake Claude Code program
// (absolute path; every record a mock; no model, no network). A folder stands where cell 1's stream.jsonl goes; the third
// usage start of the fake (the first after-send reading) answers after 5 s. The stop of MG-3930 must come before that
// reading: its reply_unsaved event is in events.log while the reading is still held, no send starts after it (2 sends of
// 4, exit 5), and the printed line names the file. NOT: the same run without the folder sends all 4. KILL: the runner ended
// during the held reading and started again leaves cell 1 unsent again and sends every other cell once.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QThread>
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
    env.insert("MG_TEST_USAGE_LOCK_DIR", gHome);
    env.insert("MG_TEST_USAGE_SHARE_DIR", gHome + "/share");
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
int lines(const QString& path) {
    int n = 0;
    for (const QByteArray& l : read(path).split('\n'))
        if (!l.trimmed().isEmpty()) ++n;
    return n;
}
QString planSha(const QString& text) {
    const qsizetype at = text.indexOf("plan sha256 ");
    return at < 0 ? QString() : text.mid(at + 12, 64);
}

// A run of the factory with cell 1's stream.jsonl blocked: the folder is made as soon as cell 1's attempt folder appears
// (before the route opens the stream file). Returns false when the folder came too late (the rig lost; the caller tries
// again in a fresh folder). killAfterStop ends the runner while the held reading runs.
struct Blocked {
    bool rigged = false;
    bool eventDuringRead = false;  // reply_unsaved in events.log while the slow reading was still held
    int code = -1;
    QString out;
};
Blocked runBlocked(const QString& ws, const QStringList& args, const QStringList& env, const QString& runDir, const QString& count,
                   bool killAfterStop) {
    Blocked b;
    QProcess p;
    p.setProcessEnvironment(environment(env));
    p.start(ws, args);
    if (!p.waitForStarted(30000)) return b;
    const QString dir1 = cellDir(runDir, 1, 1);
    QElapsedTimer t;
    t.start();
    while (!QFileInfo::exists(dir1) && t.elapsed() < 60000 && p.state() != QProcess::NotRunning) {}
    QDir().mkpath(dir1 + "/stream.jsonl/in-the-way");
    b.rigged = QFileInfo(dir1 + "/stream.jsonl").isDir();
    // the third usage start is the first after-send reading; it answers after 5 s
    while (lines(count) < 3 && t.elapsed() < 120000 && p.state() != QProcess::NotRunning) QThread::msleep(10);
    QThread::msleep(1500);
    b.eventDuringRead = read(runDir + "/events.log").contains("\treply_unsaved\t1\t1\tstopped\tstream.jsonl");
    if (killAfterStop) {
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
    QDir().mkpath(gHome + "/share");
    write(d + "/arm.json", R"({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"high",)"
                           R"J("max_tokens":8192,"pause_limit":90,"cli_version":"0.0.0-fake (Claude Code)"})J");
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
            b = runBlocked(ws, prepared(r), {ok, "FAKE_CLAUDE_COUNT=" + count, "FAKE_CLAUDE_USAGE_DELAY_MS=5000@3"}, r, count, false);
        }
        check(b.rigged, "the rig blocked cell 1's stream.jsonl in time");
        const QJsonObject rec = record(r, 1, 1);
        check(b.code == 5 && b.out.contains("stream.jsonl could not be stored; its text is in the attempt's record.json; the run stops"),
              "exit 5 and the line names the file and that the run stops: exit " + std::to_string(b.code) + "\n" + b.out.toStdString());
        check(sent(r, 1, 1) && sent(r, 2, 1) && !sent(r, 3, 1) && !sent(r, 4, 1), "SC-001: 2 sends, cell 3 never started");
        check(rec.value("state").toString() == "held" && rec.value("code").toString() == "factory.reply_unsaved" &&
                  rec.value("unsaved").toArray().size() == 1 && rec.value("unsaved").toArray().at(0).toObject().value("file").toString() == "stream.jsonl",
              "cell 1's record: held, factory.reply_unsaved, unsaved[0].file stream.jsonl");
        check(record(r, 2, 1).value("state").toString() == "replied", "FR-003: the send under way finished and was stored");
        check(b.eventDuringRead, "FR-004: the reply_unsaved event is in events.log while the after-send reading is still held");
        check(!read(r + "/events.log").contains("\tstart\t3\t"), "no start of cell 3 in events.log");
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
            b = runBlocked(ws, prepared(r), {ok, "FAKE_CLAUDE_COUNT=" + count, "FAKE_CLAUDE_USAGE_DELAY_MS=5000@3"}, r, count, true);
        }
        check(b.rigged && b.eventDuringRead, "KILL: the stop was recorded before the runner was ended");
        check(sent(r, 1, 1), "KILL: cell 1 was sent before the runner was ended");
        check(!sent(r, 3, 1) && !sent(r, 4, 1), "KILL: no cell started after the stop, before the restart");
        // On a busy machine the second job may not have begun yet; cell 2 is then sent after the restart, and only then.
        Out again = run(ws, runArgs(r), {ok});
        check(!sent(r, 1, 2) && sent(r, 2, 1) && !sent(r, 2, 2) && sent(r, 3, 1) && sent(r, 4, 1) && !sent(r, 3, 2) && !sent(r, 4, 2),
              "KILL: cell 1 is not sent again; every other cell is sent once: exit " + std::to_string(again.code));
        check(again.code == 3 && QRegularExpression("(^|\\n)1\\t[^\\n]*uncertain").match(QString::fromUtf8(read(r + "/status.tsv"))).hasMatch(),
              "KILL: cell 1 is shown as uncertain (exit 3): exit " + std::to_string(again.code) + "\n" + read(r + "/status.tsv").toStdString());
    }

    if (failures == 0) std::printf("factory_unsaved_two_jobs: OK\n");
    return failures == 0 ? 0 : 1;
}
