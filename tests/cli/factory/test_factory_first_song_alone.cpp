// MG-5323 cli.factory_first_song_alone: `midigenesis_ws factory run --auto-usage` over the fake Claude Code program (absolute path; every record
// a mock; no model, no network), with the number of songs at once left alone. At 89% with songs that each use 4 points and the pause limit 95 the
// first song is made alone, the output says once why, and at 93% nothing more is started (exit 4); --jobs 8 named changes nothing. The program is
// ended while the first song is made and started again: song 1 isn't sent again by itself, and song 2 goes alone. At 10% the songs after the first
// go side by side. NOT: with a planned use per song they do so from the start, and nothing is said.
// Red on the code before MG-5323: the first three (all seven songs start at once).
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
#include <utility>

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

MG_TEST_MAIN_ARGS(factory_first_song_alone, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir tmp;
    const QString ws = QStringLiteral(MG_WS_EXE), fake = QStringLiteral(MG_FAKE_CLAUDE);
    const QString d = tmp.path();
    gHome = d + "/home";
    QDir().mkpath(gHome);  // the usage lock folder (MG_TEST_USAGE_LOCK_DIR) must exist
    const QByteArray arm = R"({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"high",)"
                           R"J("max_tokens":8192,"pause_limit":95,"cli_version":"0.0.0-fake (Claude Code)"})J";
    write(d + "/arm.json", arm);
    write(d + "/arm-planned.json", QByteArray(arm).replace("\"pause_limit\":95", "\"pause_limit\":95,\"usage_points_per_song\":0.5"));
    QByteArray cells;
    for (int i = 1; i <= 7; ++i)
        cells += (i > 1 ? "," : "") + QStringLiteral(R"({"number":%1,"title":"Song %1","brief":"a short funk song, number %1","seed":%1})").arg(i).toUtf8();
    write(d + "/pool.json", R"({"schema":"mg.factory.cells/1","cells":[)" + cells + "]}");

    struct Folder {
        QString run;
        QStringList args;
        QString plan;  // what `factory plan` printed
    };
    const auto approved = [&](const QString& name, const QString& armFile = QStringLiteral("arm.json")) {
        const QString r = d + "/" + name;
        const Out plan = run(ws, {"factory", "plan", "--arm", d + "/" + armFile, "--pool", d + "/pool.json", "--run", r, "--auto-usage"});
        check(plan.code == 0 && run(ws, {"factory", "consent", "--run", r, "--plan-sha256", planSha(plan.out)}).code == 0, name.toStdString() + ": plan and consent");
        return Folder{r, {"factory", "run", "--arm", d + "/" + armFile, "--pool", d + "/pool.json", "--run", r, "--fake-claude", fake, "--auto-usage"}, plan.out};
    };
    int step = 0;
    // The first usage report says `first`, every later one `then`; each line of a song comes `ms` later.
    const auto figures = [&](int first, int then, int ms) {
        const QString s = d + "/step" + QString::number(++step);
        write(s + "/first.txt", report(first, 20));
        write(s + "/then.txt", report(then, 20));
        return QStringList{"FAKE_CLAUDE_USAGE_ONCE=" + s + "/first.txt", "FAKE_CLAUDE_USAGE_FIXTURE=" + s + "/then.txt",
                           "FAKE_CLAUDE_MODE=slow:" + QString::number(ms)};
    };
    const auto attempt = [](const Folder& f, int cell, int n = 1) { return QStringLiteral("%1/cells/00%2/attempt-%3").arg(f.run).arg(cell).arg(n); };
    const auto sent = [&](const Folder& f, int cell, int n = 1) { return QFileInfo::exists(attempt(f, cell, n)); };
    const auto when = [&](const Folder& f, int cell, const char* what) {
        return QJsonDocument::fromJson(read(attempt(f, cell) + "/record.json")).object().value(QLatin1String(what)).toInteger();
    };
    const auto together = [&](const Folder& f, int a, int b) { 
        return when(f, a, "started_at") < when(f, b, "ended_at") && when(f, b, "started_at") < when(f, a, "ended_at");
    };
    const auto only = [](int cell) {
        return QStringLiteral("Only one song is being made for now: this run can't tell yet how much of your five-hour usage one song takes. Cell %1 waits until that song has ended.")
            .arg(cell);
    };

    // ---- US1 scenario 1, SC-001: the default number of songs at once, then the largest usual one by name ----
    for (const bool named : {false, true}) {
        const Folder f = approved(named ? "jobs-named" : "jobs-default");
        const Out o = run(ws, named ? QStringList(f.args) << "--jobs" << "8" : f.args, figures(89, 93, 400));
        const std::string what = named ? "--jobs 8" : "no --jobs";
        check(sent(f, 1) && !sent(f, 2) && !sent(f, 3) && !sent(f, 7), what + ": 89% and a song of 4 points: one song in all\n" + o.out.toStdString());
        check(o.code == 4 && o.out.contains("factory.usage_headroom_five_hour") && o.out.contains("cell 2 was not started; this song was not sent"),
              what + ": at 93% the batch pauses as before: exit " + std::to_string(o.code) + "\n" + o.out.toStdString());
        check(o.out.count(only(2)) == 1 && o.out.count("Only one song is being made") == 1 && read(f.run + "/events.log").count("\tusage_wait_own\t") == 1,
              what + ": the reason is said once: " + o.out.toStdString());
    }
    // ---- KILL: ended while the first song is made; started again: song 1 is not sent again by itself, song 2 goes alone ----
    {
        const Folder f = approved("killed");
        QProcess p;
        p.setProcessEnvironment(environment(figures(89, 89, 5000)));
        p.start(ws, f.args);
        check(p.waitForStarted(30000), "killed: the program starts");  // off Windows state() says "starting" until the test looks
        QElapsedTimer t;
        t.start();
        const auto waits = [&] { return QFileInfo::exists(attempt(f, 1) + "/record.json") && read(f.run + "/events.log").contains("\tusage_wait_own\t"); };
        while (t.elapsed() < 60000 && !waits() && !sent(f, 2)) QThread::msleep(20);
        check(waits() && !sent(f, 2) && p.state() == QProcess::Running, "killed: the first song is being made, alone, when the program is ended");
        p.kill();
        p.waitForFinished(10000);
        const Out o = run(ws, f.args, figures(89, 93, 400));
        check(!sent(f, 1, 2) && sent(f, 2) && !sent(f, 2, 2) && !sent(f, 3) && o.code == 4,
              "killed: started again: song 1 is not sent again, song 2 goes alone: exit " + std::to_string(o.code) + "\n" + o.out.toStdString());
        check(o.out.count(only(3)) == 1, "killed: the reason names the next song: " + o.out.toStdString());
    }
    // ---- US1 scenario 2: room enough: after the first song the others go side by side ----
    {
        const Folder f = approved("room");
        const Out o = run(ws, f.args, figures(10, 14, 1000));
        bool alone = true, others = false;
        for (int a = 1; a <= 7; ++a)
            for (int b = a + 1; b <= 7; ++b)
                if (together(f, a, b)) {
                    if (a == 1) alone = false;
                    else others = true;
                }
        check(o.code == 0 && sent(f, 7) && alone && others, "room: song 1 alone, then side by side: exit " + std::to_string(o.code) + "\n" + o.out.toStdString());
        check(o.out.count("Only one song is being made") == 1, "room: the reason is said for the first song only: " + o.out.toStdString());
    }
    // ---- NOT: a planned use per song: side by side from the start, and nothing is said ----
    {
        const Folder f = approved("planned", "arm-planned.json");
        const Out o = run(ws, f.args, figures(10, 10, 1000));
        bool withFirst = false;
        for (int b = 2; b <= 7; ++b) withFirst = withFirst || together(f, 1, b);
        check(o.code == 0 && withFirst && !o.out.contains("can't tell yet"), "planned use: side by side from the start: exit " + std::to_string(o.code) + "\n" + o.out.toStdString());
        // M2: the person sees the number that they approve, and what a number below one percent can do
        check(f.plan.contains("planned use of one song: 0.5% of the five-hour window; songs go side by side from the start by this number\n") &&
                  f.plan.contains("note: that is less than 1%. "),
              "planned use: the plan names it: " + f.plan.toStdString());
        write(d + "/arm-four.json", QByteArray(arm).replace("\"pause_limit\":95", "\"pause_limit\":95,\"usage_points_per_song\":4"));
        const QString four = approved("planned-four", "arm-four.json").plan;
        check(four.contains("planned use of one song: 4% of the five-hour window") && !four.contains("less than 1%"), "planned use 4: named, no note: " + four.toStdString());
        check(!approved("not-planned").plan.contains("planned use of one song"), "no planned use: no line");
    }

    if (failures == 0) std::printf("factory_first_song_alone: OK\n");
    return failures == 0 ? 0 : 1;
}
