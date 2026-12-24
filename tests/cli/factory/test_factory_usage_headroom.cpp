// MG-4573 cli.factory_usage_headroom: `midigenesis_ws factory run --auto-usage` over the fake Claude Code program (absolute
// path; every record a mock; no model, no network). Two songs each use 4 five-hour and 4 weekly points (the fake's planted
// usage reports before and after each), then the report says 93% five-hour with the arm's pause limit 95: cell 3 is not
// started, the run pauses (exit 4) and the output, `factory status` and one usage_headroom event name the figure, the
// limit, the estimate and the cell. Run again: still nothing sent. No option starts the song. Weekly 97%: the run stops
// (exit 5). Before any song and with no planned estimate, a figure at the limit says "no estimate yet". NOT: at 85% cell 3 is
// sent once. --wait-for-reset: the run waits and sends the next cell once after the reset.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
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
                          "FAKE_CLAUDE_USAGE_EXIT", "FAKE_CLAUDE_MODE", "FAKE_CLAUDE_USAGE_DELAY_MS", "FAKE_CLAUDE_COUNT", "FAKE_CLAUDE_USAGE_ONCE"})
        env.remove(QString::fromLatin1(k));
    env.remove(QStringLiteral("MG_BUILD_TOKEN_DIR"));
    env.insert("MG_FACTORY_USAGE_RETRY_MS", "50");
    env.insert("MG_TEST_USAGE_LOCK_DIR", gHome);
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
    QString out;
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
    o.out = QString::fromUtf8(p.readAllStandardOutput()) + QString::fromUtf8(p.readAllStandardError());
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
QString planSha(const QString& text) {
    const qsizetype at = text.indexOf("plan sha256 ");
    return at < 0 ? QString() : text.mid(at + 12, 64);
}
QByteArray report(int fiveHour, int weekly) {
    return QStringLiteral("Usage\nCurrent session: %1% used\nresets 3pm\nCurrent week (all models): %2% used\n").arg(fiveHour).arg(weekly).toUtf8();
}
}  // namespace

MG_TEST_MAIN_ARGS(factory_usage_headroom, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir tmp;
    const QString ws = QStringLiteral(MG_WS_EXE), fake = QStringLiteral(MG_FAKE_CLAUDE);
    const QString d = tmp.path();
    gHome = d + "/home";
    QDir().mkpath(gHome);  // the usage lock folder (MG_TEST_USAGE_LOCK_DIR) must exist
    write(d + "/arm.json", R"({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"high",)"
                           R"J("max_tokens":8192,"pause_limit":95,"cli_version":"0.0.0-fake (Claude Code)"})J");
    write(d + "/pool.json", R"({"schema":"mg.factory.cells/1","cells":[)"
                            R"({"number":1,"title":"One","brief":"a short funk song","seed":1},)"
                            R"({"number":2,"title":"Two","brief":"a second funk song","seed":2},)"
                            R"({"number":3,"title":"Three","brief":"a third funk song","seed":3},)"
                            R"({"number":4,"title":"Four","brief":"a fourth funk song","seed":4}]})");
    const QString r = d + "/run";
    Out plan = run(ws, {"factory", "plan", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", r, "--auto-usage"});
    check(plan.code == 0 && run(ws, {"factory", "consent", "--run", r, "--plan-sha256", planSha(plan.out)}).code == 0, "plan and consent");
    const QStringList args = {"factory", "run", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", r, "--fake-claude", fake, "--auto-usage"};
    int step = 0;
    // One invocation whose first usage read answers `first` (the reading before the send) and every later one `then`.
    auto stepEnv = [&](const QByteArray& first, const QByteArray& then) {
        ++step;
        const QString s = d + "/step" + QString::number(step);
        write(s + "/first.txt", first);
        write(s + "/then.txt", then);
        // no shared reading (MG_TEST_USAGE_SHARE_DIR): a shared reading would serve the after-send read from the one before it
        return QStringList{"FAKE_CLAUDE_USAGE_ONCE=" + s + "/first.txt", "FAKE_CLAUDE_USAGE_FIXTURE=" + s + "/then.txt"};
    };
    auto sent = [&](int cell, int attempt = 1) {
        return QFileInfo::exists(QStringLiteral("%1/cells/%2/attempt-%3").arg(r, QString::number(cell).rightJustified(3, '0'), QString::number(attempt)));
    };
    auto headroomEvents = [&] { return read(r + "/events.log").count("\tusage_headroom\t"); };

    // ---- US2 scenario 2: at the limit before any song and with no planned estimate: today's check, "no estimate yet" ----
    Out z = run(ws, args, stepEnv(report(96, 20), report(96, 20)));
    check(z.code == 4 && z.out.contains("cli.usage.five_hour_pause") && z.out.contains("no estimate yet") && !sent(1) && headroomEvents() == 0,
          "96% with no estimate: paused by the figure, the line says no estimate yet: exit " + std::to_string(z.code) + "\n" + z.out.toStdString());
    // two settled songs of 4 points each (five-hour 10 -> 14 -> 18, weekly 20 -> 24 -> 28)
    Out a = run(ws, QStringList(args) << "--cap-cells" << "1", stepEnv(report(10, 20), report(14, 24)));
    Out b = run(ws, QStringList(args) << "--cap-cells" << "1", stepEnv(report(14, 24), report(18, 28)));
    check(sent(1) && sent(2) && !sent(3) && headroomEvents() == 0, "two songs sent below the limits, no refusal: " + a.out.toStdString() + b.out.toStdString());

    const QString line = "five-hour usage 93% + about 4 points for one song (the largest use of one song so far) would pass the limit 95%; "
                         "cell 3 was not started; nothing was sent";
    // ---- SC-001: 93% five-hour with a 4-point estimate and the limit 95 ----
    Out c = run(ws, args, stepEnv(report(93, 28), report(93, 28)));
    check(c.code == 4 && c.out.contains(line) && c.out.contains("factory.usage_headroom_five_hour"),
          "93%: paused (exit 4), the output names the figure, the limit, the estimate and the cell: exit " + std::to_string(c.code) + "\n" +
              c.out.toStdString());
    check(!sent(3) && headroomEvents() == 1, "93%: no attempt folder for cell 3, one usage_headroom event");
    check(read(r + "/status.tsv").contains("\npending") || read(r + "/status.tsv").contains("pending"), "status.tsv keeps cell 3 pending");
    Out st = run(ws, {"factory", "status", "--run", r});
    check(st.out.contains(line), "SC-003: factory status says the same line: " + st.out.toStdString());
    // ---- KILL / FR-005: the same command again sends nothing for cell 3 ----
    Out again = run(ws, args, stepEnv(report(93, 28), report(93, 28)));
    check(again.code == 4 && again.out.contains(line) && !sent(3), "run again at 93%: still 0 sends for cell 3, the same line");
    // ---- FR-008: no option starts the refused song ----
    for (const char* flag : {"--ignore-headroom", "--force", "--override-usage"}) {
        Out o = run(ws, QStringList(args) << flag, stepEnv(report(93, 28), report(93, 28)));
        check(o.code != 0 && !sent(3), std::string("no override: ") + flag + " starts nothing");
    }
    Out help = run(ws, {"factory", "--help"});
    check(!help.out.contains("headroom"), "the usage lists no headroom override");
    // ---- weekly 97% with a 4-point weekly estimate: stopped ----
    Out w = run(ws, args, stepEnv(report(10, 97), report(10, 97)));
    check(w.code == 5 && w.out.contains("factory.usage_headroom_weekly") &&
              w.out.contains("weekly usage 97% + about 4 points for one song (the largest use of one song so far) would pass the limit 100%") && !sent(3),
          "weekly 97% + 4: stopped (exit 5), nothing sent: " + w.out.toStdString());
    // ---- NOT (SC-002): 85% with the same records sends cell 3, once ----
    Out n = run(ws, QStringList(args) << "--cap-cells" << "1", stepEnv(report(85, 28), report(89, 32)));
    check(sent(3) && !sent(3, 2) && !sent(4), "85%: exactly 1 send for cell 3: " + n.out.toStdString());
    // ---- FR-003: --wait-for-reset waits, then sends cell 4 once after the reset ----
    {
        const QStringList e = stepEnv(report(93, 32), report(93, 32));
        const QString then = e.at(1).section('=', 1);
        QProcess p;
        p.setProcessEnvironment(environment(e));
        p.start(ws, QStringList(args) << "--wait-for-reset" << "--fake-reset-poll-seconds" << "1");
        QElapsedTimer t;
        t.start();
        while (t.elapsed() < 90000 && !read(r + "/status.json").contains("waiting") && p.state() != QProcess::NotRunning) QThread::msleep(50);
        check(read(r + "/status.json").contains("factory.usage_headroom_five_hour") && !sent(4), "wait: the run waits on the headroom code, nothing sent");
        write(then, report(5, 32));
        if (!p.waitForFinished(120000)) p.kill();
        const QString out = QString::fromUtf8(p.readAllStandardOutput());
        check(p.exitCode() == 0 && sent(4) && !sent(4, 2), "wait: after the reset cell 4 is sent once: " + out.toStdString());
    }

    if (failures == 0) std::printf("factory_usage_headroom: OK\n");
    return failures == 0 ? 0 : 1;
}
