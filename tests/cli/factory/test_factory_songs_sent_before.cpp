// MG-4810 backlog.mg_4810.pause_names_songs_sent: `midigenesis_ws factory run|interleave --auto-usage` over the fake Claude Code
// program (absolute path; every record a mock; no model, no network). A pause between two songs names the songs sent since the
// start ("no further song was sent; 1 was sent before") and never says "nothing was sent": at the five-hour limit, without room
// for one more song, after a wait for the reset that ran out, and at the second position of an interleave. A start that sent no
// song keeps the words it had.
#include "mg_test_main.h"
#include "midigenesis/ai/factory.h"
#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QMap>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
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

struct Out {
    int code = -1;
    QString out;
};
Out run(const QStringList& args, const QStringList& addEnv = {}) {
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    for (const char* k : {"ANTHROPIC_API_KEY", "ANTHROPIC_AUTH_TOKEN", "ANTHROPIC_BASE_URL", "ANTHROPIC_BEDROCK_BASE_URL",
                          "ANTHROPIC_VERTEX_BASE_URL", "ANTHROPIC_FOUNDRY_BASE_URL", "CLAUDE_CODE_OAUTH_TOKEN", "CLAUDE_CODE_USE_BEDROCK",
                          "CLAUDE_CODE_USE_VERTEX", "CLAUDE_CODE_USE_FOUNDRY", "AWS_BEARER_TOKEN_BEDROCK", "CLAUDE_CONFIG_DIR",
                          "FAKE_CLAUDE_USAGE_FIXTURE", "FAKE_CLAUDE_USAGE_EXIT", "FAKE_CLAUDE_MODE", "FAKE_CLAUDE_USAGE_DELAY_MS",
                          "FAKE_CLAUDE_COUNT", "FAKE_CLAUDE_USAGE_ONCE", "MG_BUILD_TOKEN_DIR"})
        env.remove(QString::fromLatin1(k));
    env.insert("MG_FACTORY_USAGE_RETRY_MS", "50");
    env.insert("MG_TEST_USAGE_LOCK_DIR", gHome);
    env.insert("FAKE_CLAUDE_FIXTURE", QStringLiteral(MG_CLAUDE_CLI_FIXTURES "/success.jsonl"));
    env.insert("HOME", gHome);
    env.insert("USERPROFILE", gHome);
    env.insert("APPDATA", gHome + "/AppData/Roaming");
    env.insert("LOCALAPPDATA", gHome + "/AppData/Local");
    for (const QString& kv : addEnv) env.insert(kv.section('=', 0, 0), kv.section('=', 1));
    QProcess p;
    p.setProcessEnvironment(env);
    p.start(QStringLiteral(MG_WS_EXE), args);
    if (!p.waitForFinished(120000)) {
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

MG_TEST_MAIN_ARGS(factory_songs_sent_before, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir tmp;
    const QString d = tmp.path(), fake = QStringLiteral(MG_FAKE_CLAUDE);
    gHome = d + "/home";
    QDir().mkpath(gHome);
    const QString arm = d + "/arm.json", pool = d + "/pool.json", one = d + "/one.json";
    write(arm, R"({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"high",)"
               R"J("max_tokens":8192,"pause_limit":95,"cli_version":"0.0.0-fake (Claude Code)"})J");
    write(pool, R"({"schema":"mg.factory.cells/1","cells":[)"
                R"({"number":1,"title":"One","brief":"a short funk song","seed":1},)"
                R"({"number":2,"title":"Two","brief":"a second funk song","seed":2},)"
                R"({"number":3,"title":"Three","brief":"a third funk song","seed":3}]})");
    write(one, R"({"schema":"mg.factory.cells/1","cells":[{"number":1,"title":"One","brief":"a short funk song","seed":1}]})");

    int step = 0;
    // One start whose first usage reading (before the first song) answers `first` and every later one `then`.
    const auto readings = [&](const QByteArray& first, const QByteArray& then) {
        const QString s = d + "/step" + QString::number(++step);
        write(s + "/first.txt", first);
        write(s + "/then.txt", then);
        return QStringList{"FAKE_CLAUDE_USAGE_ONCE=" + s + "/first.txt", "FAKE_CLAUDE_USAGE_FIXTURE=" + s + "/then.txt"};
    };
    const auto planned = [&](const QString& name) {
        const QString r = d + "/" + name;
        const Out plan = run({"factory", "plan", "--arm", arm, "--pool", pool, "--run", r, "--auto-usage"});
        check(plan.code == 0 && run({"factory", "consent", "--run", r, "--plan-sha256", planSha(plan.out)}).code == 0, "plan and consent of " + name.toStdString());
        return r;
    };
    const auto start = [&](const QString& r, const QStringList& more, const QStringList& env) {
        return run(QStringList{"factory", "run", "--arm", arm, "--pool", pool, "--run", r, "--fake-claude", fake, "--auto-usage", "--jobs", "1"} + more, env);
    };
    const auto sent = [&](const QString& r, int cell) { return QFileInfo::exists(QStringLiteral("%1/cells/00%2/attempt-1").arg(r).arg(cell)); };
    const QString before = "no further song was sent; 1 was sent before";

    // The words alone: every number of songs, and text that says nothing about sending.
    check(mg::ai::factory::withSongsSent("at the limit; nothing was sent, run again", 0) == "at the limit; nothing was sent, run again", "0 songs: the text stays");
    check(mg::ai::factory::withSongsSent("at the limit; nothing was sent, run again", 2) ==
              "at the limit; no further song was sent; 2 were sent before, run again", "2 songs: were sent");
    check(mg::ai::factory::withSongsSent("the PAUSE file is set", 2) == "the PAUSE file is set", "no word about sending: the text stays");

    {  // at the limit before the first song: the words of before
        const QString r = planned("none");
        const Out o = start(r, {}, readings(report(96, 20), report(96, 20)));
        check(o.code == 4 && !sent(r, 1) && o.out.contains("five-hour usage is at or above the pause limit; nothing was sent") && !o.out.contains("no further song was sent"),
              "no song sent: exit " + std::to_string(o.code) + "\n" + o.out.toStdString());
    }
    {  // at the limit after song 1
        const QString r = planned("limit");
        const Out o = start(r, {}, readings(report(10, 20), report(96, 24)));
        check(o.code == 4 && sent(r, 1) && !sent(r, 2) && o.out.contains("cli.usage.five_hour_pause") && o.out.contains(before) && !o.out.contains("nothing was sent"),
              "limit after song 1: exit " + std::to_string(o.code) + "\n" + o.out.toStdString());
        check(read(r + "/status.json").contains(before.toUtf8()) && !read(r + "/status.json").contains("nothing was sent"), "the stored state says the same");
        {  // MG-5356: a dry run on the folder of a started run changes no byte
            const auto files = [&r] {
                QMap<QString, QByteArray> m;
                for (QDirIterator it(r, QDir::Files | QDir::Hidden, QDirIterator::Subdirectories); it.hasNext();) {
                    const QString f = it.next();
                    m[f] = read(f);
                }
                return m;
            };
            const auto held = files();
            const Out dry = start(r, {"--dry-run"}, readings(report(10, 20), report(10, 20)));
            check(dry.code == 0 && dry.out.contains("plan sha256 ") && files() == held, "a dry run leaves a started run as it is: exit " +
                  std::to_string(dry.code) + "\n" + dry.out.toStdString());
        }
        // the next start sent no song of its own: its words are about that start
        const Out again = start(r, {}, readings(report(96, 24), report(96, 24)));
        check(again.code == 4 && !sent(r, 2) && again.out.contains("nothing was sent") && !again.out.contains("no further song was sent"),
              "a new start counts its own songs: " + again.out.toStdString());
    }
    {  // under the limit, but without room for one more song of 40 points
        const QString r = planned("room");
        // slow:400: the song takes over a second, so its start and end differ (a song of length 0 gives no estimate)
        const Out o = start(r, {}, readings(report(30, 20), report(70, 24)) << "FAKE_CLAUDE_MODE=slow:400");
        check(o.code == 4 && sent(r, 1) && !sent(r, 2) && o.out.contains("factory.usage_headroom_five_hour") &&
                  o.out.contains("cell 2 was not started; this song was not sent (sends 1)") && !o.out.contains("nothing was sent"),  // MG-4573's words
              "no room after song 1: exit " + std::to_string(o.code) + "\n" + o.out.toStdString());
    }
    {  // the wait for the reset runs out after song 1
        const QString r = planned("wait");
        const Out o = start(r, {"--wait-for-reset", "--fake-reset-poll-seconds", "1", "--fake-reset-max-wait-seconds", "3"},
                            readings(report(10, 20), report(96, 24)));
        check(o.code == 4 && sent(r, 1) && !sent(r, 2) && o.out.contains("factory.reset_wait_expired") && o.out.contains(before) &&
                  !o.out.contains("nothing was sent"),
              "the wait ran out: exit " + std::to_string(o.code) + "\n" + o.out.toStdString());
    }
    {  // interleave: the second position pauses, the first one sent its song
        write(d + "/il.json", R"({"schema":"mg.factory.interleave/1","order_seed":7,"runs":[)"
                              R"({"name":"a","arm":"arm.json","pool":"one.json","run":"ilA"},)"
                              R"({"name":"b","arm":"arm.json","pool":"one.json","run":"ilB"}]})");
        const QStringList il = {"factory", "interleave", "--plan", d + "/il.json", "--out", d + "/ilOut", "--fake-claude", fake, "--auto-usage"};
        const Out dry = run(QStringList(il) << "--dry-run", readings(report(10, 20), report(10, 20)));
        check(dry.code == 0, "interleave: both runs planned: " + dry.out.toStdString());
        for (const QString& line : dry.out.split('\n'))
            if (line.startsWith("run ")) (void)run({"factory", "consent", "--run", d + "/il" + line.section(' ', 1, 1).toUpper(), "--plan-sha256", planSha(line)});
        const Out o = run(il, readings(report(10, 20), report(96, 24)));
        check(o.code == 4 && sent(d + "/ilA", 1) != sent(d + "/ilB", 1) && o.out.contains(before) && !o.out.contains("nothing was sent"),
              "interleave: exit " + std::to_string(o.code) + "\n" + o.out.toStdString());
    }

    if (failures == 0) std::printf("factory_songs_sent_before: OK\n");
    return failures == 0 ? 0 : 1;
}
