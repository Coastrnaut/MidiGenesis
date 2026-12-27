// MG-5223 cli.factory_stop_during_usage: `midigenesis_ws factory run --auto-usage --jobs 1` over the fake Claude Code program
// (absolute path; every record a mock; no model, no network). The fake's first usage reading answers only when a file appears.
// The test writes the STOP file while that reading is under way and then the fake's file, so the stop came after the runner's
// first look: no song may start, and the end reads as with a STOP file from before. NOT: without STOP both songs are sent.
// KILL: the runner ended during the reading and started again sends nothing while STOP is there, and each song once without it.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QTemporaryDir>
#include <cstdio>
#include <functional>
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
                          "FAKE_CLAUDE_USAGE_EXIT", "FAKE_CLAUDE_MODE", "FAKE_CLAUDE_USAGE_DELAY_MS", "FAKE_CLAUDE_COUNT",
                          "FAKE_CLAUDE_USAGE_WAIT_FILE"})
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
    QString text;
};
Out finish(QProcess& p) {
    if (!p.waitForFinished(180000)) {
        p.kill();
        p.waitForFinished(5000);
    }
    Out o;
    o.code = p.exitStatus() == QProcess::NormalExit ? p.exitCode() : -2;
    o.text = QString::fromUtf8(p.readAllStandardOutput()) + QString::fromUtf8(p.readAllStandardError());
    return o;
}
Out run(const QString& exe, const QStringList& args, const QStringList& addEnv = {}) {
    QProcess p;
    p.setProcessEnvironment(environment(addEnv));
    p.start(exe, args);
    return finish(p);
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
bool sent(const QString& run, int cell, int attempt = 1) {
    return QFileInfo::exists(QStringLiteral("%1/cells/00%2/attempt-%3").arg(run).arg(cell).arg(attempt));
}
int starts(const QString& run, int cell) {
    return static_cast<int>(read(run + "/events.log").count("\tstart\t" + QByteArray::number(cell) + "\t"));
}
// Waits until the fake has begun its first usage reading (its line is in the count file). False: it did not within 60 s.
bool readingBegan(QProcess& p, const QString& count) {
    QElapsedTimer t;
    t.start();
    while (!read(count).contains("/usage"))
        if (t.elapsed() > 60000 || p.waitForFinished(10)) return false;
    return true;
}

}  // namespace

MG_TEST_MAIN_ARGS(factory_stop_during_usage, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir tmp;
    const QString ws = QStringLiteral(MG_WS_EXE), fake = QStringLiteral(MG_FAKE_CLAUDE);
    const QString d = tmp.path();
    gHome = d + "/home";
    QDir().mkpath(gHome);
    write(d + "/arm.json", R"({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"high",)"
                           R"J("max_tokens":8192,"pause_limit":90,"cli_version":"0.0.0-fake (Claude Code)"})J");
    write(d + "/pool.json", R"({"schema":"mg.factory.cells/1","cells":[)"
                            R"({"number":1,"title":"One","brief":"a short funk song","seed":1},)"
                            R"({"number":2,"title":"Two","brief":"a second funk song","seed":2}]})");
    write(d + "/ok.txt", "Usage\nCurrent session: 10% used\nresets 3pm\nCurrent week (all models): 20% used\n");
    const QString usage = "FAKE_CLAUDE_USAGE_FIXTURE=" + d + "/ok.txt";

    auto runArgs = [&](const QString& runDir) {
        return QStringList{"factory", "run", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", runDir,
                           "--fake-claude", fake, "--auto-usage", "--jobs", "1"};
    };
    auto prepared = [&](const QString& runDir) {
        const Out plan = run(ws, {"factory", "plan", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", runDir, "--auto-usage"});
        const qsizetype at = plan.text.indexOf("plan sha256 ");
        check(plan.code == 0 && at >= 0 && run(ws, {"factory", "consent", "--run", runDir, "--plan-sha256", plan.text.mid(at + 12, 64)}).code == 0,
              "plan and consent");
        return runArgs(runDir);
    };
    // The run whose first usage reading is held; `during` acts while it is.
    auto held = [&](const QString& name, const std::function<void(QProcess&, const QString& runDir)>& during) {
        const QString runDir = d + "/" + name, count = d + "/" + name + "-count.txt", go = d + "/" + name + "-go";
        QProcess p;
        const QStringList args = prepared(runDir);
        p.setProcessEnvironment(environment({usage, "FAKE_CLAUDE_COUNT=" + count, "FAKE_CLAUDE_USAGE_WAIT_FILE=" + go + "@1"}));
        p.start(ws, args);
        check(readingBegan(p, count), name.toStdString() + ": the first usage reading has begun");
        check(!sent(runDir, 1), name.toStdString() + ": no song has started while the usage is read");
        during(p, runDir);
        write(go, "go\n");
        return finish(p);
    };

    // ---- how the run ends with a STOP file that was there before the start: the text to compare with ----
    QString early;
    {
        const QString r = d + "/early";
        const QStringList args = prepared(r);
        write(r + "/STOP", "");
        const Out o = run(ws, args, {usage});
        check(o.code == 5 && o.text.contains("the STOP file is set") && !sent(r, 1), "a STOP file from before: exit 5, nothing sent\n" + o.text.toStdString());
        early = o.text;
        early.replace(r, "RUN");
    }

    // ---- the user path: STOP while the first reading is under way ----
    {
        Out o = held("stop", [](QProcess&, const QString& runDir) { write(runDir + "/STOP", ""); });
        const QString r = d + "/stop";
        check(o.code == 5 && o.text.contains("the STOP file is set"), "STOP during the reading: exit " + std::to_string(o.code) + "\n" + o.text.toStdString());
        check(!sent(r, 1) && !sent(r, 2) && starts(r, 1) == 0, "STOP during the reading: no song is sent\n" + read(r + "/events.log").toStdString());
        check(QString(o.text).replace(r, "RUN") == early, "the person reads the same as with a STOP file from before\n" + o.text.toStdString() + "\nbefore:\n" + early.toStdString());
    }

    // ---- NOT: the same run without STOP sends both songs ----
    {
        const Out o = held("free", [](QProcess&, const QString&) {});
        const QString r = d + "/free";
        check(o.code == 0 && starts(r, 1) == 1 && starts(r, 2) == 1, "NOT: without STOP both songs are sent: exit " + std::to_string(o.code) + "\n" + o.text.toStdString());
    }

    // ---- KILL: ended during the reading, then the same command again with STOP and without it ----
    {
        (void)held("kill", [](QProcess& p, const QString& runDir) {
            write(runDir + "/STOP", "");
            p.kill();
            p.waitForFinished(10000);
        });
        const QString r = d + "/kill";
        const Out still = run(ws, runArgs(r), {usage});
        check(still.code == 5 && !sent(r, 1) && !sent(r, 2), "KILL: with STOP the new start sends nothing: exit " + std::to_string(still.code) + "\n" + still.text.toStdString());
        QFile::remove(r + "/STOP");
        const Out on = run(ws, runArgs(r), {usage});
        check(on.code == 0 && starts(r, 1) == 1 && starts(r, 2) == 1 && !sent(r, 1, 2) && !sent(r, 2, 2),
              "KILL: without STOP each song is sent once: exit " + std::to_string(on.code) + "\n" + read(r + "/events.log").toStdString());
    }

    if (failures == 0) std::printf("factory_stop_during_usage: OK\n");
    return failures == 0 ? 0 : 1;
}
