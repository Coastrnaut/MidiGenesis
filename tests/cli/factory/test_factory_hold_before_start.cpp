// MG-4462 cli.factory_hold_before_start: `midigenesis_ws factory run` over the fake Claude Code program (every record a mock;
// no model, no network). The login's stored usage hold (an extra-usage note beside the usage state, or a usage state that
// cannot be read) is asked before each song and again right before the program starts, after the check of the program:
// - a note written after cell 1 refuses cell 2 at the runner's look: exit 5, cli.usage.extra_usage, the hold's end time,
//   cells/002/attempt-1 refused with the code and no stream.jsonl (the program never started); run again: still nothing;
// - a note written during cell 2's check of the program (the fake writes it at its --version answer) is seen at the last look;
// - an unreadable usage state pauses (exit 4) at both looks;
// - typed figures instead of --auto-usage give the same refusal;
// - NOT: no note, 3 songs sent; credential canaries never appear in any output or file of the run.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QLockFile>
#include <QProcess>
#include <QTemporaryDir>
#include <QThread>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/ai/cli_usage_reader.h"
#include "midigenesis/ai/live_call_guard.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

const char* kCanary = "MG4462-CANARY-CREDENTIAL-do-not-read-5c1e";
QString gHome, gAllOutput;

QProcessEnvironment environment(const QStringList& addEnv) {
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    for (const char* k : {"ANTHROPIC_API_KEY", "ANTHROPIC_AUTH_TOKEN", "ANTHROPIC_BASE_URL", "ANTHROPIC_BEDROCK_BASE_URL",
                          "ANTHROPIC_VERTEX_BASE_URL", "ANTHROPIC_FOUNDRY_BASE_URL", "CLAUDE_CODE_OAUTH_TOKEN", "CLAUDE_CODE_USE_BEDROCK",
                          "CLAUDE_CODE_USE_VERTEX", "CLAUDE_CODE_USE_FOUNDRY", "AWS_BEARER_TOKEN_BEDROCK", "CLAUDE_CONFIG_DIR",
                          "FAKE_CLAUDE_USAGE_FIXTURE", "FAKE_CLAUDE_USAGE_EXIT", "FAKE_CLAUDE_MODE", "FAKE_CLAUDE_USAGE_DELAY_MS",
                          "FAKE_CLAUDE_COUNT", "FAKE_CLAUDE_USAGE_ONCE", "FAKE_CLAUDE_VERSION_MARK", "MG_TEST_USAGE_LOCK_DIR"})
        env.remove(QString::fromLatin1(k));
    env.remove(QStringLiteral("MG_BUILD_TOKEN_DIR"));
    env.insert("MG_FACTORY_USAGE_RETRY_MS", "50");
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
    gAllOutput += o.out;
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
// A wrapper that starts the fake: the factory asks a program that starts another file for its version before every song
// (MG-4116), so the fake's --version answer runs between the runner's look at the hold and the route's last look.
QString wrapper(const QString& dir, const QString& fake) {
    const QByteArray marker = QByteArray::fromStdString(mg::ai::plantedStandInMarker());
#ifdef _WIN32
    const QString path = dir + "/claude-wrap.cmd";
    write(path, "@\"" + QDir::toNativeSeparators(fake).toUtf8() + "\" %*\r\n@exit /b %errorlevel%\r\n" + marker + "\r\n");
#else
    const QString path = dir + "/claude-wrap";
    write(path, "#!/bin/sh\nexec \"" + fake.toUtf8() + "\" \"$@\"\n" + marker + "\n");
    QFile(path).setPermissions(QFile(path).permissions() | QFileDevice::ExeOwner | QFileDevice::ExeUser);
#endif
    return path;
}
}  // namespace

MG_TEST_MAIN_ARGS(factory_hold_before_start, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir tmp;
    const QString ws = QStringLiteral(MG_WS_EXE), fake = QStringLiteral(MG_FAKE_CLAUDE);
    const QString d = tmp.path();
    gHome = d + "/home";
    QDir().mkpath(gHome);
    // FR-007: credential canaries where Claude Code keeps its login; the hold never reads them.
    for (const QString& c : {gHome + "/.claude/.credentials.json", gHome + "/.claude/settings.json", gHome + "/.claude.json"})
        write(c, QByteArray("{\"claudeAiOauth\":{\"accessToken\":\"") + kCanary + "\"}}\n");
    write(d + "/arm.json", R"({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5",)"
                           R"J("max_tokens":8192,"cli_version":"0.0.0-fake (Claude Code)"})J");
    write(d + "/pool.json", R"({"schema":"mg.factory.cells/1","cells":[)"
                            R"({"number":1,"title":"One","brief":"a short funk song","seed":1},)"
                            R"({"number":2,"title":"Two","brief":"a second funk song","seed":2},)"
                            R"({"number":3,"title":"Three","brief":"a third funk song","seed":3}]})");
    const QString wrap = wrapper(d, fake);
    const std::string key = mg::ai::usageLoginKey(std::string());
    int n = 0;
    struct Case {
        QString run, share, state, note;
        QStringList args;
        QStringList env;
    };
    // A fresh run folder and share folder, planned and approved; `typed`: typed figures instead of --auto-usage.
    auto fresh = [&](bool typed, const QStringList& more = {}) {
        Case c;
        ++n;
        c.run = d + "/run" + QString::number(n);
        c.share = d + "/share" + QString::number(n);
        QDir().mkpath(c.share);
        c.state = c.share + "/" + QString::fromStdString(mg::ai::usageStateFileName(key));
        c.note = c.state + ".extra-usage";
        QStringList plan = {"factory", "plan", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", c.run};
        if (!typed) plan << "--auto-usage";
        Out p = run(ws, plan, more);
        check(p.code == 0 && run(ws, {"factory", "consent", "--run", c.run, "--plan-sha256", planSha(p.out)}, more).code == 0,
              "plan and consent: " + p.out.toStdString());
        c.args = {"factory", "run", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", c.run, "--jobs", "1"};
        if (!typed) c.args << "--auto-usage";
        write(c.share + "/report.txt", report(10, 20));
        c.env = {"MG_TEST_USAGE_SHARE_DIR=" + c.share, "FAKE_CLAUDE_USAGE_FIXTURE=" + c.share + "/report.txt"};
        return c;
    };
    auto typedFigures = [&](const Case& c) {  // a fresh typed reading (MG-3770), so the runner's own checks pass
        // Figures of the second in which the last song started count as older than it, so a run that has sent something waits for the next one.
        if (QFileInfo::exists(c.run + "/events.log")) QThread::msleep(static_cast<unsigned long>(1010 - QDateTime::currentMSecsSinceEpoch() % 1000));
        const qint64 now = QDateTime::currentSecsSinceEpoch();
        write(c.run + "/usage.json", QStringLiteral(R"({"five_hour_percent":10,"weekly_percent":20,"read_at":%1,"source":"entered"})").arg(now).toUtf8());
    };
    auto cell = [](const Case& c, int number, int attempt = 1) {
        return QStringLiteral("%1/cells/%2/attempt-%3").arg(c.run, QString::number(number).rightJustified(3, '0'), QString::number(attempt));
    };
    auto started = [&](const Case& c, int number, int attempt = 1) { return QFileInfo::exists(cell(c, number, attempt) + "/stream.jsonl"); };
    auto refusedWith = [&](const Case& c, int number, const QString& code) {
        const QByteArray rec = read(cell(c, number) + "/record.json");
        return rec.contains("\"state\": \"refused\"") && rec.contains(code.toUtf8()) && !started(c, number);
    };
    auto withFake = [&](QStringList a, const QString& program) { return a << "--fake-claude" << program; };

    // ---- SC-001, FR-001, FR-002: a note written after cell 1 refuses cell 2; extra usage stops the run (exit 5) ----
    {
        Case c = fresh(false);
        Out one = run(ws, withFake(c.args, fake) << "--cap-cells" << "1", c.env);
        check(started(c, 1), "cell 1 is sent: " + one.out.toStdString());
        write(c.note, QByteArray::number(QDateTime::currentSecsSinceEpoch()) + " 0");
        // FR-007: through the wrapper, whose every check of the program asks --version (counted in versions.versions)
        const QString versions = c.share + "/versions";
        Out two = run(ws, withFake(c.args, wrap), QStringList(c.env) << "FAKE_CLAUDE_VERSION_MARK=" + versions + "|99|x");
        check(two.code == 5 && two.out.contains("cli.usage.extra_usage") && two.out.contains("held until") && two.out.contains("nothing was started"),
              "a note after cell 1: stopped (exit 5) with the code and the hold's end: exit " + std::to_string(two.code) + "\n" + two.out.toStdString());
        check(!QFileInfo::exists(versions + ".versions"), "FR-007: the runner's look refused cell 2 before any check of the program");
        check(refusedWith(c, 2, "cli.usage.extra_usage") && !QFileInfo::exists(cell(c, 3)),
              "cell 2 has a refused attempt with the code and no stream.jsonl; cell 3 untouched");
        // KILL: the same command again starts nothing
        Out again = run(ws, withFake(c.args, fake), c.env);
        check(again.code == 5 && !started(c, 2) && !started(c, 2, 2) && !started(c, 3), "run again: still refused, only cell 1 ever started");
    }
    // ---- NOT (FR-006): no note, 3 songs sent ----
    {
        Case c = fresh(false);
        Out all = run(ws, withFake(c.args, fake), c.env);
        check(all.code == 0 && started(c, 1) && started(c, 2) && started(c, 3), "no note: 3 sends: " + all.out.toStdString());
    }
    // ---- SC-002, FR-001: the note appears during cell 2's check of the program; the last look sees it ----
    {
        Case c = fresh(false);
        Out one = run(ws, withFake(c.args, fake) << "--cap-cells" << "1", c.env);
        check(started(c, 1), "cell 1 is sent: " + one.out.toStdString());
        Out two = run(ws, withFake(c.args, wrap), QStringList(c.env) << "FAKE_CLAUDE_VERSION_MARK=" + c.note + "|1|now");
        check(QFileInfo::exists(c.note), "the fake wrote the note at cell 2's check of the program");
        check(two.code == 5 && two.out.contains("cli.usage.extra_usage") && refusedWith(c, 2, "cli.usage.extra_usage") && !started(c, 3),
              "a note during the check of the program: the last look refuses cell 2 (exit 5): exit " + std::to_string(two.code) + "\n" +
                  two.out.toStdString());
    }
    // ---- MG-4562: STOP set during cell 2's check of the program; the runner's last look sees it before Claude Code starts ----
    {
        Case c = fresh(false);
        Out one = run(ws, withFake(c.args, fake) << "--cap-cells" << "1", c.env);
        check(started(c, 1), "cell 1 is sent: " + one.out.toStdString());
        Out two = run(ws, withFake(c.args, wrap), QStringList(c.env) << "FAKE_CLAUDE_VERSION_MARK=" + c.run + "/STOP|1|stop");
        check(QFileInfo::exists(c.run + "/STOP"), "the fake wrote STOP at cell 2's check of the program");
        check(two.code == 5 && two.out.contains("factory.stop_file") && refusedWith(c, 2, "factory.run_stopping") && !QFileInfo::exists(cell(c, 3)),
              "MG-4562: STOP during the check of the program: cell 2 never starts (exit 5): exit " + std::to_string(two.code) + "\n" + two.out.toStdString());
    }
    // ---- MG-4562: PAUSE set, or the consent replaced, during cell 2's check of the program ----
    for (const bool pause : {true, false}) {
        Case c = fresh(false);
        Out one = run(ws, withFake(c.args, fake) << "--cap-cells" << "1", c.env);
        check(started(c, 1), "cell 1 is sent: " + one.out.toStdString());
        Out two = run(ws, withFake(c.args, wrap), QStringList(c.env) << "FAKE_CLAUDE_VERSION_MARK=" + c.run + (pause ? "/PAUSE|1|pause" : "/consent.json|1|withdrawn"));
        check(two.code == 4 && two.out.contains(pause ? "factory.pause_file" : "consent.stale") && refusedWith(c, 2, "factory.run_stopping") &&
                  !QFileInfo::exists(cell(c, 3)),
              std::string("MG-4562: ") + (pause ? "PAUSE" : "the consent replaced") + " during the check of the program: cell 2 never starts (exit 4): exit " +
                  std::to_string(two.code) + "\n" + two.out.toStdString());
    }
    // ---- FR-002: an unreadable usage state pauses (exit 4) at the runner's look ----
    {
        Case c = fresh(false);
        Out one = run(ws, withFake(c.args, fake) << "--cap-cells" << "1", c.env);
        check(started(c, 1), "cell 1 is sent: " + one.out.toStdString());
        write(c.state, "{ this is not a usage state");
        Out two = run(ws, withFake(c.args, fake), c.env);
        check(two.code == 4 && two.out.contains(QString::fromLatin1(mg::ai::kUsageStateUnreadableCode)) &&
                  refusedWith(c, 2, QString::fromLatin1(mg::ai::kUsageStateUnreadableCode)) && !started(c, 3),
              "an unreadable state at the runner's look: paused (exit 4), cell 2 refused: exit " + std::to_string(two.code) + "\n" + two.out.toStdString());
    }
    // ---- FR-002: the same at the last look (the state turns unreadable during the check of the program) ----
    {
        Case c = fresh(false);
        Out one = run(ws, withFake(c.args, fake) << "--cap-cells" << "1", c.env);
        check(started(c, 1), "cell 1 is sent: " + one.out.toStdString());
        Out two = run(ws, withFake(c.args, wrap), QStringList(c.env) << "FAKE_CLAUDE_VERSION_MARK=" + c.state + "|1|{ not a usage state");
        check(two.code == 4 && refusedWith(c, 2, QString::fromLatin1(mg::ai::kUsageStateUnreadableCode)) && !started(c, 3),
              "an unreadable state at the last look: paused (exit 4) as at the runner's look: exit " + std::to_string(two.code) + "\n" +
                  two.out.toStdString());
    }
    // ---- FR-003: typed figures instead of --auto-usage give the same refusal ----
    {
        Case c = fresh(true);
        typedFigures(c);
        Out one = run(ws, withFake(c.args, fake) << "--cap-cells" << "1", c.env);
        check(started(c, 1), "typed figures: cell 1 is sent: " + one.out.toStdString());
        write(c.note, QByteArray::number(QDateTime::currentSecsSinceEpoch()) + " 0");
        typedFigures(c);
        Out two = run(ws, withFake(c.args, fake), c.env);
        check(two.code == 5 && refusedWith(c, 2, "cli.usage.extra_usage") && !started(c, 3),
              "typed figures: the note refuses cell 2 (exit 5): exit " + std::to_string(two.code) + "\n" + two.out.toStdString());
    }
    // ---- MG-5006 (ruling 360): the first reply shows an API key, or a session with a plugin: no second start, with figures that would allow it ----
    for (const auto& [fixture, code] : std::vector<std::pair<QString, QString>>{{"api_key_source.jsonl", "factory.api_key_source"}, {"void_plugins.jsonl", "factory.isolation_void"},
            {"model_swap.jsonl", "factory.model_swap"}}) {
        Case c = fresh(false);
        Out one = run(ws, withFake(c.args, fake), QStringList(c.env) << "FAKE_CLAUDE_FIXTURE=" MG_CLAUDE_CLI_FIXTURES "/" + fixture);
        check(one.code == 5 && one.out.contains(code) && started(c, 1) && !QFileInfo::exists(cell(c, 2)) && !QFileInfo::exists(cell(c, 3)),
              "MG-5006: " + code.toStdString() + " stops the batch after song 1: exit " + std::to_string(one.code) + "\n" + one.out.toStdString());
        check(!read(cell(c, 1) + "/reply-1.txt").isEmpty() && one.out.contains("reply-1.txt") && one.out.contains("factory rerun --cell 1"),
              "MG-5006: the answer is kept and the message names it: " + one.out.toStdString());
        Out two = run(ws, withFake(c.args, fake), c.env);
        check(started(c, 2) && started(c, 3) && !QFileInfo::exists(cell(c, 1, 2)), "MG-5006: started again, songs 2 and 3 are sent and song 1 is not: " + two.out.toStdString());
    }
    // ---- MG-5006 FR-009: Claude Code's own error text ("<synthetic>") and helper models of the result are not another model ----
    const QByteArray init = R"({"type":"system","subtype":"init","session_id":"s","model":"claude-opus-5-5","tools":[],"mcp_servers":[],"plugins":[],"apiKeySource":"none","claude_code_version":"0.0.0-fake"})" "\n";
    const QByteArray said = R"({"type":"assistant","message":{"id":"a","model":"claude-opus-5-5","content":[{"type":"text","text":"half a song"}]}})" "\n";
    auto cut = [&](const QByteArray& error) {  // an invented answer that breaks off with Claude Code's own error text
        return init + said + R"({"type":"assistant","error":"invalid_request","message":{"id":"b","model":"<synthetic>","content":[{"type":"text","text":")" + error + R"("}]}})" "\n" +
               R"({"type":"result","subtype":"success","is_error":true,"num_turns":1,"result":")" + error +
               R"(","session_id":"s","modelUsage":{"claude-opus-5-5":{"inputTokens":2,"outputTokens":3},"claude-haiku-5-5":{"inputTokens":1,"outputTokens":1}}})" "\n";
    };
    {
        Case c = fresh(false);
        write(c.share + "/cut.jsonl", cut("Planted trouble."));
        Out one = run(ws, withFake(c.args, fake), QStringList(c.env) << "FAKE_CLAUDE_FIXTURE=" + c.share + "/cut.jsonl");
        check(started(c, 1) && started(c, 2) && read(cell(c, 1) + "/record.json").contains("\"cli.error_result\"") && !one.out.contains("model_swap"),
              "MG-5006: an answer cut by Claude Code's own error text is that song's failure, the batch goes on: " + one.out.toStdString());
        check(read(cell(c, 1) + "/record.json").contains("claude-haiku-5-5"), "MG-5006: a helper model of the result stays a note in the record");
    }
    {
        Case c = fresh(false);
        write(c.share + "/helper.jsonl", init + said + R"({"type":"result","subtype":"success","is_error":false,"num_turns":1,"result":"half a song","stop_reason":"end_turn","session_id":"s",)"
                                         R"("modelUsage":{"claude-opus-5-5":{"inputTokens":2,"outputTokens":3},"claude-haiku-5-5":{"inputTokens":1,"outputTokens":1}}})" "\n");
        Out one = run(ws, withFake(c.args, fake), QStringList(c.env) << "FAKE_CLAUDE_FIXTURE=" + c.share + "/helper.jsonl");
        check(one.code == 0 && started(c, 3) && read(cell(c, 1) + "/record.json").contains("claude-haiku-5-5"),
              "MG-5006: a helper model beside a whole answer stops nothing and is noted: " + one.out.toStdString());
    }
    {
        Case c = fresh(false);
        write(c.share + "/limit.jsonl", cut("You've hit your weekly limit"));
        Out one = run(ws, withFake(c.args, fake), QStringList(c.env) << "FAKE_CLAUDE_FIXTURE=" + c.share + "/limit.jsonl");
        check(one.code == 5 && one.out.contains("factory.weekly_limit") && !one.out.contains("model_swap") && started(c, 1) && !started(c, 2),
              "MG-5006: a usage limit in that text is a usage limit: exit " + std::to_string(one.code) + "\n" + one.out.toStdString());
    }
    // ---- MG-5006 FR-010: a line that is no JSON object hides no API key, open session or unreadable login; alone it stops at the second in a row ----
    {
        const QByteArray stray = "a plugin prints {this\n";
        const auto fixtureText = [&](const char* name) { return read(QString(MG_CLAUDE_CLI_FIXTURES "/") + name); };
        const std::vector<std::pair<QByteArray, QString>> streams = {{stray + fixtureText("api_key_source.jsonl"), "factory.api_key_source"},
                                                                     {stray + fixtureText("void_hook.jsonl"), "factory.isolation_void"},
                                                                     {fixtureText("success.jsonl").mid(5), "factory.isolation_void"}};
        for (const auto& [stream, code] : streams) {
            Case c = fresh(false);
            write(c.share + "/stray.jsonl", stream);
            Out one = run(ws, withFake(c.args, fake), QStringList(c.env) << "FAKE_CLAUDE_FIXTURE=" + c.share + "/stray.jsonl");
            check(one.code == 5 && one.out.contains(code) && started(c, 1) && !started(c, 2),
                  "MG-5006: a stray line does not hide " + code.toStdString() + ": exit " + std::to_string(one.code) + "\n" + one.out.toStdString());
        }
        Case c = fresh(false);
        write(c.share + "/stray.jsonl", stray + fixtureText("success.jsonl"));
        Out one = run(ws, withFake(c.args, fake), QStringList(c.env) << "FAKE_CLAUDE_FIXTURE=" + c.share + "/stray.jsonl");
        check(one.code == 5 && one.out.contains("factory.repeated_error") && started(c, 1) && started(c, 2) && !started(c, 3),
              "MG-5006: a stray line alone is that song's failure, and the second in a row stops the batch: " + one.out.toStdString());
    }
    // ---- MG-5006 FR-003, FR-004: an error class that no rule knows stops at once; an error during the run, or no output, at the second in a row ----
    {
        Case c = fresh(false);
        Out one = run(ws, withFake(c.args, fake), QStringList(c.env) << "FAKE_CLAUDE_FIXTURE=" MG_CLAUDE_CLI_FIXTURES "/net_fault_other_class.jsonl");
        check(one.code == 5 && one.out.contains("factory.unknown_failure") && one.out.contains("of a kind not known here") && started(c, 1) && !started(c, 2),
              "MG-5006: an unknown error class stops the batch: exit " + std::to_string(one.code) + "\n" + one.out.toStdString());
        Case b = fresh(false);
        Out dollars = run(ws, withFake(b.args, fake), QStringList(b.env) << "FAKE_CLAUDE_FIXTURE=" MG_CLAUDE_CLI_FIXTURES "/max_budget.jsonl");
        check(dollars.code == 5 && dollars.out.contains("factory.max_budget") && started(b, 1) && !started(b, 2),
              "MG-5006: a dollar budget of Claude Code stops the batch: exit " + std::to_string(dollars.code) + "\n" + dollars.out.toStdString());
        for (const QByteArray& stream : {read(QString(MG_CLAUDE_CLI_FIXTURES "/exec_error.jsonl")), QByteArray("\n")}) {
            Case t = fresh(false);
            write(t.share + "/same.jsonl", stream);
            Out two = run(ws, withFake(t.args, fake), QStringList(t.env) << "FAKE_CLAUDE_FIXTURE=" + t.share + "/same.jsonl");
            check(two.code == 5 && two.out.contains("factory.repeated_error") && started(t, 1) && started(t, 2) && !started(t, 3),
                  "MG-5006: the same error twice in a row stops the batch: exit " + std::to_string(two.code) + "\n" + two.out.toStdString());
        }
    }
    // ---- MG-5006 FR-009: a mixed batch: each song is compared with the model of its own plan; every answer here comes from Opus ----
    {
        write(d + "/sonnet.json", R"J({"schema":"mg.factory.arm/1","route":"cli","model":"claude-sonnet-5","max_tokens":8192,"cli_version":"0.0.0-fake (Claude Code)"})J");
        write(d + "/one.json", R"({"schema":"mg.factory.cells/1","cells":[{"number":1,"title":"One","brief":"a short funk song","seed":1}]})");
        write(d + "/mix.json", R"({"schema":"mg.factory.interleave/1","order_seed":7,"runs":[)"
                               R"({"name":"a","arm":"arm.json","pool":"one.json","run":"mixA"},{"name":"b","arm":"sonnet.json","pool":"one.json","run":"mixB"}]})");
        const QString share = d + "/shareMix";
        write(share + "/report.txt", report(10, 20));
        const QStringList env = {"MG_TEST_USAGE_SHARE_DIR=" + share, "FAKE_CLAUDE_USAGE_FIXTURE=" + share + "/report.txt"};
        const QStringList mix = {"factory", "interleave", "--plan", d + "/mix.json", "--out", d + "/mixOut", "--fake-claude", fake, "--auto-usage"};
        const Out dry = run(ws, QStringList(mix) << "--dry-run", env);
        for (const QString& line : dry.out.split('\n'))
            if (line.startsWith("run "))
                (void)run(ws, {"factory", "consent", "--run", d + "/mix" + line.section(' ', 1, 1).toUpper(), "--plan-sha256", planSha(line)});
        QString said2 = run(ws, mix, env).out;  // either song can be first; the second start sends the one that is left
        said2 += run(ws, mix, env).out;
        const QByteArray a = read(d + "/mixA/cells/001/attempt-1/record.json"), b = read(d + "/mixB/cells/001/attempt-1/record.json");
        check(a.contains("\"replied\"") && !a.contains("cli.model_swap"), "MG-5006: the song planned for Opus counts: " + said2.toStdString());
        check(b.contains("\"cli.model_swap\"") && said2.contains("factory.model_swap"), "MG-5006: the song planned for Sonnet is refused: " + said2.toStdString());
    }
    // ---- MG-4858: a hold that an earlier version left in the temporary folder, typed figures; that folder is emptied after the look ----
    {
        Case c = fresh(true);
        typedFigures(c);
        const QString old = c.share + "-old";
        write(old + "/" + QFileInfo(c.note).fileName(), QByteArray::number(QDateTime::currentSecsSinceEpoch()) + " 0");
        c.env << "MG_TEST_USAGE_OLD_DIR=" + old;
        Out one = run(ws, withFake(c.args, fake), c.env);
        check(one.code == 5 && one.out.contains("cli.usage.extra_usage") && one.out.contains("held until") && refusedWith(c, 1, "cli.usage.extra_usage"),
              "MG-4858: the old hold refuses cell 1 (exit 5): exit " + std::to_string(one.code) + "\n" + one.out.toStdString());
        check(QDir(old).removeRecursively() && QDir().mkpath(old), "MG-4858: the old folder is emptied");
        typedFigures(c);
        Out two = run(ws, withFake(c.args, fake), c.env);
        check(two.code == 5 && two.out.contains("cli.usage.extra_usage") && !started(c, 1) && !started(c, 2) && !started(c, 3),
              "MG-4858: still held after the old folder was emptied: exit " + std::to_string(two.code) + "\n" + two.out.toStdString());
    }
    // ---- MG-4858 (ruling 294): the login's record is lost after cell 1; typed figures send nothing until the usage was read ----
    {
        Case c = fresh(false);
        Out one = run(ws, withFake(c.args, fake) << "--cap-cells" << "1", c.env);
        check(started(c, 1) && QFile::remove(c.state), "MG-4858: cell 1 is sent and its record is there: " + one.out.toStdString());
        Case t = fresh(true);  // another batch of the same login, with typed figures
        typedFigures(t);
        const QStringList env = {"MG_TEST_USAGE_SHARE_DIR=" + c.share, "FAKE_CLAUDE_USAGE_FIXTURE=" + c.share + "/report.txt"};
        Out two = run(ws, withFake(t.args, fake), env);
        const QString code = QString::fromLatin1(mg::ai::kUsageStateMissingCode);
        check(two.code == 4 && two.out.contains(code) && refusedWith(t, 1, code) && !started(t, 2),
              "MG-4858: a lost record pauses (exit 4): exit " + std::to_string(two.code) + "\n" + two.out.toStdString());
        Out three = run(ws, withFake(c.args, fake), c.env);  // --auto-usage reads the usage anew and goes on
        check(three.code == 0 && started(c, 2) && started(c, 3), "MG-4858: after a reading the songs are sent: " + three.out.toStdString());
    }
    // ---- MG-4858: a batch with typed figures whose reply names no limit makes the record itself; once it is lost, nothing is sent ----
    {
        Case c = fresh(true);
        typedFigures(c);
        Out one = run(ws, withFake(c.args, fake) << "--cap-cells" << "1", c.env);
        check(started(c, 1), "MG-4858: typed figures, cell 1 is sent: " + one.out.toStdString());
        check(QFileInfo::exists(c.state), "MG-4858: the batch's own start left a record");
        check(QFile::remove(c.state), "MG-4858: the record is removed");
        typedFigures(c);
        Out two = run(ws, withFake(c.args, fake), c.env);
        const QString code = QString::fromLatin1(mg::ai::kUsageStateMissingCode);
        check(two.code == 4 && two.out.contains(code) && refusedWith(c, 2, code) && !started(c, 3),
              "MG-4858: the lost record of a batch pauses (exit 4): exit " + std::to_string(two.code) + "\n" + two.out.toStdString());
    }
    // ---- MG-4858: an earlier version writes a hold into the temporary folder during cell 2's check of the program ----
    {
        Case c = fresh(true);
        typedFigures(c);
        const QString old = c.share + "-old";
        QDir().mkpath(old);
        c.env << "MG_TEST_USAGE_OLD_DIR=" + old;
        Out one = run(ws, withFake(c.args, fake) << "--cap-cells" << "1", c.env);
        check(started(c, 1), "MG-4858: cell 1 is sent: " + one.out.toStdString());
        typedFigures(c);
        Out two = run(ws, withFake(c.args, wrap), QStringList(c.env) << "FAKE_CLAUDE_VERSION_MARK=" + old + "/" + QFileInfo(c.note).fileName() + "|1|now");
        check(two.code == 5 && refusedWith(c, 2, "cli.usage.extra_usage") && !started(c, 3),
              "MG-4858: an old hold during the check of the program is seen (exit 5): exit " + std::to_string(two.code) + "\n" + two.out.toStdString());
    }
    // ---- MG-4858 (ruling 332): a refused limit in the old folder, typed figures: weekly exit 5, five-hour exit 4; no song is marked ----
    for (const bool weekly : {true, false}) {
        Case c = fresh(true);
        typedFigures(c);
        const QString old = c.share + "-old";
        c.env << "MG_TEST_USAGE_OLD_DIR=" + old;
        mg::ai::SharedUsage s;
        const std::int64_t now = QDateTime::currentSecsSinceEpoch();
        mg::ai::noteRefusedLimit(s, weekly, now - 60, now + 3600);
        write(old + "/" + QFileInfo(c.state).fileName(), QByteArray::fromStdString(mg::ai::sharedUsageText(s, key)));
        Out one = run(ws, withFake(c.args, fake), c.env);
        check(one.code == (weekly ? 5 : 4) && one.out.contains(weekly ? "cli.usage.weekly_stop" : "cli.usage.five_hour_pause") && one.out.contains("reset at"),
              "MG-4858: a refused limit holds typed figures: exit " + std::to_string(one.code) + "\n" + one.out.toStdString());
        check(!QFileInfo::exists(cell(c, 1)), "MG-4858: a refused limit marks no song");
    }
    // The record of the login with a refused limit, as another program would write it, in one line.
    auto limitRecord = [&](bool weekly, qint64 until) {
        mg::ai::SharedUsage s;
        mg::ai::noteRefusedLimit(s, weekly, QDateTime::currentSecsSinceEpoch() - 60, until);
        return QString::fromStdString(mg::ai::sharedUsageText(s, key)).simplified();
    };
    // ---- MG-4858 (ruling 332): a typed batch whose song Claude Code refuses for the weekly limit stores it; the next batch is held ----
    {
        Case c = fresh(true);
        typedFigures(c);
        Out one = run(ws, withFake(c.args, fake), QStringList(c.env) << "FAKE_CLAUDE_FIXTURE=" MG_CLAUDE_CLI_FIXTURES "/limit_weekly.jsonl");
        check(one.code == 5 && started(c, 1) && !started(c, 2), "MG-4858: Claude Code refuses song 1, the batch stops: exit " + std::to_string(one.code) + "\n" + one.out.toStdString());
        Case t = fresh(true);  // another batch of the same login
        typedFigures(t);
        Out two = run(ws, withFake(t.args, fake), c.env);
        check(two.code == 5 && two.out.contains("cli.usage.weekly_stop") && !QFileInfo::exists(cell(t, 1)),
              "MG-4858: the refusal of a typed batch holds the next one: exit " + std::to_string(two.code) + "\n" + two.out.toStdString());
    }
    // ---- MG-4858: the refused limit appears during the last song's check of the program: that song isn't marked and is sent later ----
    for (const bool weekly : {true, false}) {
        Case c = fresh(true);
        QString sent;
        for (int song = 1; song <= 2; ++song) {  // typed figures are asked for anew after every song
            typedFigures(c);
            sent += run(ws, withFake(c.args, fake) << "--cap-cells" << "1", c.env).out;
        }
        check(started(c, 1) && started(c, 2) && !started(c, 3), "MG-4858: songs 1 and 2 are sent: " + sent.toStdString());
        typedFigures(c);
        const QString record = limitRecord(weekly, QDateTime::currentSecsSinceEpoch() + 3600);
        Out two = run(ws, withFake(c.args, wrap), QStringList(c.env) << "FAKE_CLAUDE_VERSION_MARK=" + c.state + "|1|" + record);
        check(QFileInfo::exists(c.state + ".versions"), "MG-4858: the limit was written during song 3's check of the program");
        check(two.code == (weekly ? 5 : 4) && two.out.contains(weekly ? "cli.usage.weekly_stop" : "cli.usage.five_hour_pause") && !QFileInfo::exists(cell(c, 3)),
              "MG-4858: a refused limit at the last look marks no song: exit " + std::to_string(two.code) + "\n" + two.out.toStdString());
        check(read(c.run + "/events.log").contains("\tend\t3\t1\tpending\t"), "MG-4858: the log says that song 3's start was taken back");
        write(c.state, limitRecord(weekly, QDateTime::currentSecsSinceEpoch() - 1).toUtf8());  // its reset has come
        typedFigures(c);
        Out three = run(ws, withFake(c.args, fake), c.env);
        // exit 4: figures typed in never settle a song that was sent (MG-3675), the last one included
        check(three.code == 4 && three.out.contains("factory.usage_unsettled") && started(c, 3) && !QFileInfo::exists(cell(c, 3, 2)), "MG-4858: factory run sends song 3 once: " + three.out.toStdString());
        check(!read(c.run + "/events.log").contains("song_taken"), "MG-4833: the start that was taken back does not count as another runner's");
    }
    // ---- the same with --wait-for-reset, for the last song and for an interleave: it waits, reads the usage and sends ----
    {
        const QStringList wait = {"--wait-for-reset", "--fake-reset-poll-seconds", "1"};
        Case c = fresh(false);
        Out one = run(ws, withFake(c.args, fake) << "--cap-cells" << "2", c.env);
        check(started(c, 2) && !started(c, 3), "MG-4858: songs 1 and 2 are sent: " + one.out.toStdString());
        const auto mark = [&] { return "FAKE_CLAUDE_VERSION_MARK=" + c.state + "|1|" + limitRecord(false, QDateTime::currentSecsSinceEpoch() + 3600); };
        Out two = run(ws, withFake(c.args, wrap) + wait, QStringList(c.env) << mark());
        check(two.code == 0 && started(c, 3) && !QFileInfo::exists(cell(c, 3, 2)) && read(c.run + "/events.log").contains("reset_resume"),
              "MG-4858: the last song waits for the limit and is sent once: exit " + std::to_string(two.code) + "\n" + two.out.toStdString());

        QFile::remove(c.state + ".versions");
        const QString il = c.run + "-il";
        write(il + "/arm.json", read(d + "/arm.json"));
        write(il + "/pool.json", R"({"schema":"mg.factory.cells/1","cells":[{"number":1,"title":"One","brief":"a short funk song","seed":1}]})");
        write(il + "/il.json", R"({"schema":"mg.factory.interleave/1","order_seed":7,"runs":[)"
                               R"({"name":"a","arm":"arm.json","pool":"pool.json","run":"ilA"},{"name":"b","arm":"arm.json","pool":"pool.json","run":"ilB"}]})");
        const QStringList args = {"factory", "interleave", "--plan", il + "/il.json", "--out", il + "/ilOut", "--auto-usage", "--fake-claude", wrap};
        for (const QString& line : run(ws, QStringList(args) << "--dry-run").out.split('\n'))
            if (line.startsWith("run "))
                check(run(ws, {"factory", "consent", "--run", il + "/il" + line.section(' ', 1, 1).toUpper(), "--plan-sha256", planSha(line)}).code == 0, "interleave consent");
        Out both = run(ws, QStringList(args) + wait, QStringList(c.env) << mark());
        const QByteArray a = read(il + "/ilA/events.log"), b = read(il + "/ilB/events.log");
        check(both.code == 0 && both.out.contains("interleave done") && a.count("reset_resume") + b.count("reset_resume") == 1 &&
                  QFileInfo::exists(il + "/ilA/cells/001/attempt-1/stream.jsonl") && QFileInfo::exists(il + "/ilB/cells/001/attempt-1/stream.jsonl"),
              "MG-4858: an interleave waits at the last look and sends both: exit " + std::to_string(both.code) + "\n" + both.out.toStdString());
    }
    // ---- MG-4944: an earlier version's hold under one spelling of CLAUDE_CONFIG_DIR holds a run started with another ----
    {
        const QString login = d + "/second login";
        QDir().mkpath(login);
        const std::string earlier = mg::ai::usageLoginKey(QDir::toNativeSeparators(login).toStdString());
        Case c = fresh(true, {"CLAUDE_CONFIG_DIR=" + QDir::toNativeSeparators(login)});
        typedFigures(c);
        c.env << "MG_TEST_USAGE_OLD_DIR=" + c.share + "-old" << "CLAUDE_CONFIG_DIR=" + login + "/";
        mg::ai::SharedUsage s;
        s.extraUsageAt = QDateTime::currentSecsSinceEpoch() - 60;
        write(c.share + "-old/" + QString::fromStdString(mg::ai::usageStateFileName(earlier)), QByteArray::fromStdString(mg::ai::sharedUsageText(s, earlier)));
        for (int look = 1; look <= 2; ++look) {
            Out one = run(ws, withFake(c.args, fake), c.env);
            check(one.code == 5 && one.out.contains("cli.usage.extra_usage") && !started(c, 1) && !started(c, 2) && !started(c, 3),
                  "MG-4944: held under the other spelling, look " + std::to_string(look) + ": exit " + std::to_string(one.code) + "\n" + one.out.toStdString());
            QDir(c.share + "-old").removeRecursively();
        }
    }
    // ---- MG-4858: another program holds the record's lock: the start cannot be recorded, so there is none ----
    {
        Case c = fresh(true);
        typedFigures(c);
        QLockFile other(c.share + "/midigenesis-claude-usage-shared.lock");
        check(other.tryLock(1000), "MG-4858: another program holds the record's lock");
        Out one = run(ws, withFake(c.args, fake), c.env);
        check(one.code == 4 && one.out.contains(QString::fromLatin1(mg::ai::kUsageStartUnwritableCode)) && !started(c, 1) && !started(c, 2),
              "MG-4858: without the lock the batch pauses and starts nothing: exit " + std::to_string(one.code) + "\n" + one.out.toStdString());
    }
    // ---- FR-007: no credential canary in any output or any file of the runs ----
    bool canaryFound = gAllOutput.contains(QString::fromLatin1(kCanary));
    for (QDirIterator it(d, QDir::Files, QDirIterator::Subdirectories); it.hasNext();) {
        const QString f = it.next();
        if (f.startsWith(gHome)) continue;
        if (read(f).contains(kCanary)) canaryFound = true;
    }
    check(!canaryFound, "no credential canary in any output or run file");

    if (failures == 0) std::printf("factory_hold_before_start: OK\n");
    return failures == 0 ? 0 : 1;
}
