// MG-4573 cli.factory_usage_headroom: `midigenesis_ws factory run --auto-usage` over the fake Claude Code program (absolute
// path; every record a mock; no model, no network). Two songs each use 4 five-hour and 4 weekly points (the fake's planted
// usage reports before and after each), then the report says 93% five-hour with the arm's pause limit 95: cell 3 is not
// started, the run pauses (exit 4) and the output, `factory status` and one usage_headroom event name the figure, the
// limit, the estimate and the cell. Run again: still nothing sent. No option starts the song. 2026-12-25 (ruling 327): weekly
// 97% sends the song (no weekly headroom; the week stops only at 100%). Before any song and with no planned estimate, a figure
// at the limit says "no estimate yet". NOT: at 85% the next cell is sent once. --jobs 2 at 88%: the second song fits alone but
// not beside the first, so it waits for it (one usage_wait_own event), then is sent; nothing halts. --wait-for-reset: the run
// waits and sends the next cell once after the reset. A planned estimate of 96 with the limit 95 pauses at once, also with
// --wait-for-reset ("one song may need the whole limit"), also at a figure of 96 with no reset_wait event. Ruling 356, with the
// login's shared reading on and a reply stream carrying only a weekly rate-limit event: the runner takes a full usage report
// after the song and before the next, so at 93% with a 4-point song nothing is sent; with no full report the batch pauses.
// Runs that leave cells open with --cap-cells end paused with factory.cap (exit 4).
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QDateTime>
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
                            R"({"number":4,"title":"Four","brief":"a fourth funk song","seed":4},)"
                            R"({"number":5,"title":"Five","brief":"a fifth funk song","seed":5},)"
                            R"({"number":6,"title":"Six","brief":"a sixth funk song","seed":6},)"
                            R"({"number":7,"title":"Seven","brief":"a seventh funk song","seed":7}]})");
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
    // slow:400: each song takes over a second, so its whole-second start and end differ (a song of length 0 gives no estimate)
    Out a = run(ws, QStringList(args) << "--cap-cells" << "1", stepEnv(report(10, 20), report(14, 24)) << "FAKE_CLAUDE_MODE=slow:400");
    Out b = run(ws, QStringList(args) << "--cap-cells" << "1", stepEnv(report(14, 24), report(18, 28)) << "FAKE_CLAUDE_MODE=slow:400");
    check(sent(1) && sent(2) && !sent(3) && headroomEvents() == 0, "two songs sent below the limits, no refusal: " + a.out.toStdString() + b.out.toStdString());

    const QString line = "five-hour usage 93% + about 4 points for one song (the largest share of one song so far; other programs on this login may "
                         "be in it) would reach or pass the limit 95%; cell 3 was not started; this song was not sent";
    // ---- SC-001: 93% five-hour with a 4-point estimate and the limit 95 ----
    Out c = run(ws, args, stepEnv(report(93, 28), report(93, 28)));
    check(c.code == 4 && c.out.contains(line) && c.out.contains("factory.usage_headroom_five_hour"),
          "93%: paused (exit 4), the output names the figure, the limit, the estimate and the cell: exit " + std::to_string(c.code) + "\n" +
              c.out.toStdString());
    check(!sent(3) && headroomEvents() == 1, "93%: no attempt folder for cell 3, one usage_headroom event");
    {  // lead 2026-12-25: a normal run gets an estimate from its own songs (each read before at its start and after at its end)
        const QByteArray ev = read(r + "/events.log");
        bool fromRecords = false;
        for (const QByteArray& l : ev.split('\n'))
            if (l.contains("\tusage_headroom\t") && l.contains("estimate_five_hour=4.0 ") && l.contains("from=records")) fromRecords = true;
        for (int cn = 1; cn <= 2; ++cn) {
            const QJsonObject rec = QJsonDocument::fromJson(read(QStringLiteral("%1/cells/00%2/attempt-1/record.json").arg(r).arg(cn))).object();
            const QJsonObject bud = rec.value("budget").toObject();
            const qint64 st = rec.value("started_at").toInteger(), en = rec.value("ended_at").toInteger();
            const qint64 bAt = bud.value("usage_before").toObject().value("read_at").toInteger(), aAt = bud.value("usage_after").toObject().value("read_at").toInteger();
            check(bud.value("settled").toBool(false) && bAt <= st && st - bAt <= 300 && aAt >= en && en > st,
                  "normal song " + std::to_string(cn) + ": readings bound it (before " + std::to_string(bAt) + ", start " + std::to_string(st) +
                      ", end " + std::to_string(en) + ", after " + std::to_string(aAt) + ")");
        }
        check(fromRecords, "the 93% refusal used the estimate 4 from the run's own songs: " + ev.toStdString());
    }
    Out st = run(ws, {"factory", "status", "--run", r});
    check(st.out.contains("3 pending attempt 0"), "factory status keeps cell 3 pending");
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
    // ---- ruling 327: weekly 97% with a 4-point rise: sent (the week stops only at 100%; no weekly headroom code) ----
    Out w = run(ws, QStringList(args) << "--cap-cells" << "1", stepEnv(report(10, 97), report(14, 98)));
    check(w.code == 4 && w.out.contains("factory.cap") && !w.out.contains("factory.usage_headroom") && sent(3) && !sent(3, 2),
          "weekly 97% + 4: cell 3 is sent once: exit " + std::to_string(w.code) + "\n" + w.out.toStdString());
    // ---- NOT (SC-002): 85% with the same records sends cell 4, once ----
    Out n = run(ws, QStringList(args) << "--cap-cells" << "1", stepEnv(report(85, 98), report(89, 98)));
    check(sent(4) && !sent(4, 2) && !sent(5), "85%: exactly 1 send for cell 4: " + n.out.toStdString());
    // ---- FR-003 (own song): --jobs 2 at 88% with the estimate 4 and the limit 95: 88 + 4 x 2 reaches it, 88 + 4 does not ----
    {
        const int before = headroomEvents();
        QStringList e = stepEnv(report(88, 98), report(88, 98));
        e << "FAKE_CLAUDE_MODE=slow:400";  // each reply line 400 ms later, so the first song is still going at the second gate
        Out j = run(ws, QStringList(args) << "--jobs" << "2" << "--cap-cells" << "2", e);
        const int waits = read(r + "/events.log").count("\tusage_wait_own\t");
        const auto rec = [&](int c) {
            return QJsonDocument::fromJson(read(QStringLiteral("%1/cells/00%2/attempt-1/record.json").arg(r).arg(c))).object();
        };
        const qint64 s5 = rec(5).value("started_at").toInteger(), e5 = rec(5).value("ended_at").toInteger();
        const qint64 s6 = rec(6).value("started_at").toInteger(), e6 = rec(6).value("ended_at").toInteger();
        const bool oneAfterOther = s5 <= s6 ? s6 >= e5 : s5 >= e6;  // the waiting song started once the other had ended
        check(oneAfterOther, "--jobs 2 at 88%: the later song starts at or after the earlier one's end (" + std::to_string(s5) + "-" +
                                 std::to_string(e5) + ", " + std::to_string(s6) + "-" + std::to_string(e6) + ")");
        check(j.out.contains("fits alone but not beside 1 song still going; cell ") && j.out.contains(" waits for one of them to end"),
              "--jobs 2: the wait is said in the output: " + j.out.toStdString());
        check(j.code == 4 && j.out.contains("factory.cap") && sent(5) && sent(6) && !sent(5, 2) && !sent(6, 2) && waits >= 1 &&
                  headroomEvents() == before && !j.out.contains("factory.usage_headroom"),
              "--jobs 2 at 88%: the second song waits for the first (" + std::to_string(waits) + " usage_wait_own), then both are sent once; "
              "no pause: exit " + std::to_string(j.code) + "\n" + j.out.toStdString());
    }
    // ---- FR-003: --wait-for-reset waits, then sends cell 7 once after the reset ----
    {
        const QStringList e = stepEnv(report(93, 98), report(93, 98));
        const QString then = e.at(1).section('=', 1);
        QProcess p;
        p.setProcessEnvironment(environment(e));
        p.start(ws, QStringList(args) << "--wait-for-reset" << "--fake-reset-poll-seconds" << "1");
        QElapsedTimer t;
        t.start();
        while (t.elapsed() < 90000 && !read(r + "/status.json").contains("waiting") && p.state() != QProcess::NotRunning) QThread::msleep(50);
        check(read(r + "/status.json").contains("factory.usage_headroom_five_hour") && !sent(7), "wait: the run waits on the headroom code, nothing sent");
        write(then, report(5, 98));
        if (!p.waitForFinished(120000)) p.kill();
        const QString out = QString::fromUtf8(p.readAllStandardOutput());
        check(p.exitCode() == 0 && sent(7) && !sent(7, 2), "wait: after the reset cell 7 is sent once: " + out.toStdString());
    }
    // ---- FR-003 (whole limit): a planned 96 points with the limit 95 pauses at once, also with --wait-for-reset ----
    {
        write(d + "/arm96.json", R"({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"high",)"
                                 R"J("max_tokens":8192,"pause_limit":95,"usage_points_per_song":96,"cli_version":"0.0.0-fake (Claude Code)"})J");
        const QString r96 = d + "/run96";
        Out p96 = run(ws, {"factory", "plan", "--arm", d + "/arm96.json", "--pool", d + "/pool.json", "--run", r96, "--auto-usage"});
        check(p96.code == 0 && run(ws, {"factory", "consent", "--run", r96, "--plan-sha256", planSha(p96.out)}).code == 0, "whole limit: plan and consent");
        QElapsedTimer t;
        t.start();
        Out wl = run(ws, {"factory", "run", "--arm", d + "/arm96.json", "--pool", d + "/pool.json", "--run", r96, "--fake-claude", fake, "--auto-usage",
                          "--wait-for-reset", "--fake-reset-poll-seconds", "1"},
                     stepEnv(report(10, 20), report(10, 20)));
        check(wl.code == 4 && wl.out.contains("factory.usage_headroom_five_hour") &&
                  wl.out.contains("one song may need the whole limit 95% (about 96 points were used while one song ran, perhaps partly by other "
                                  "programs); a reset does not help; make a new plan in a new folder to go on") &&
                  !QFileInfo::exists(r96 + "/cells/001/attempt-1") && t.elapsed() < 60000,
              "whole limit: paused at once with --wait-for-reset, nothing sent: exit " + std::to_string(wl.code) + "\n" + wl.out.toStdString());
        // research recheck fault 5: at a figure of 96 (above the pause limit) the whole limit is still seen before the wait for a reset
        t.restart();
        Out w96 = run(ws, {"factory", "run", "--arm", d + "/arm96.json", "--pool", d + "/pool.json", "--run", r96, "--fake-claude", fake, "--auto-usage",
                           "--wait-for-reset", "--fake-reset-poll-seconds", "1"},
                      stepEnv(report(96, 20), report(96, 20)));
        check(w96.code == 4 && w96.out.contains("one song may need the whole limit 95%") && !read(r96 + "/events.log").contains("\treset_wait") &&
                  !QFileInfo::exists(r96 + "/cells/001/attempt-1") && t.elapsed() < 60000,
              "whole limit at 96%: paused at once, no wait for a reset: exit " + std::to_string(w96.code) + "\n" + w96.out.toStdString());
    }
    // ---- ruling 356: the login's shared reading on, each reply carries only its weekly event ----
    {
        const QByteArray base = read(QStringLiteral(MG_CLAUDE_CLI_FIXTURES "/success.jsonl"));
        const QString at = QDateTime::currentDateTimeUtc().addSecs(40).toString("yyyy-MM-dd'T'HH:mm:ss.zzz'Z'");
        write(d + "/stream-weekly.jsonl",
              QByteArray(R"({"type":"rate_limit_event","rate_limit_info":{"status":"allowed","resetsAt":1798146000,"unifiedWindows":{"seven_day":)"
                         R"({"utilization":0.2,"resetsAt":1798146000,"status":"allowed"}}},"written_at":")") + at.toUtf8() + "\"}\n" + base);
        const auto weeklyRun = [&](const QString& name, const QByteArray& then) {
            const QString rs = d + "/" + name;
            Out pl = run(ws, {"factory", "plan", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", rs, "--auto-usage"});
            check(pl.code == 0 && run(ws, {"factory", "consent", "--run", rs, "--plan-sha256", planSha(pl.out)}).code == 0, name.toStdString() + ": plan and consent");
            QDir().mkpath(d + "/share-" + name);
            QStringList e = stepEnv(report(89, 20), then);
            e << "FAKE_CLAUDE_FIXTURE=" + d + "/stream-weekly.jsonl" << "MG_TEST_USAGE_SHARE_DIR=" + d + "/share-" + name << "FAKE_CLAUDE_MODE=slow:400";
            Out o = run(ws, {"factory", "run", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", rs, "--fake-claude", fake, "--auto-usage",
                             "--jobs", "1", "--cap-cells", "3"},  // one at a time: eight at once start before any reading after a song
                        e);
            return std::make_pair(rs, o);
        };
        // 89% before song 1 (no estimate yet: sent); its reply has only the weekly figure, so a full report follows it: 93%. That
        // gives song 1 a use of 4, and 93 + 4 reaches 95: song 2 is not sent.
        auto [rs, o] = weeklyRun("runWeekly", report(93, 20));
        const auto exists = [](const QString& run, int c) { return QFileInfo::exists(QStringLiteral("%1/cells/00%2/attempt-1").arg(run).arg(c)); };
        const QJsonObject b1 = QJsonDocument::fromJson(read(rs + "/cells/001/attempt-1/record.json")).object().value("budget").toObject();
        check(exists(rs, 1) && !exists(rs, 2) && o.code == 4 && o.out.contains("factory.usage_headroom_five_hour") &&
                  b1.value("usage_after").toObject().value("five_hour_percent").toDouble() == 93,
              "ruling 356: a weekly-only reply does not answer the check; at 93% with a 4-point song cell 2 is not sent: exit " + std::to_string(o.code) +
                  "\n" + o.out.toStdString() + "\nbudget " + QJsonDocument(b1).toJson(QJsonDocument::Compact).toStdString());
        // no full report can be had after song 1 (an unreadable report): the batch pauses before song 2
        auto [rn, on] = weeklyRun("runNoFull", QByteArray("not a usage report\n"));
        check(exists(rn, 1) && !exists(rn, 2) && on.code == 4 && on.out.contains("factory.usage_unknown"),
              "ruling 356: with no full reading the batch pauses, cell 2 not sent: exit " + std::to_string(on.code) + "\n" + on.out.toStdString());
    }

    if (failures == 0) std::printf("factory_usage_headroom: OK\n");
    return failures == 0 ? 0 : 1;
}
