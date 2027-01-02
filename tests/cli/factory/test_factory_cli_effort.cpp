// MG-3915 cli.factory_cli_effort: the factory passes the arm's effort to Claude Code as `--effort <level>` once the
// program's own `--help` lists the flag and the level (the fake's help reads as Claude Code 2.1.355), and refuses before
// any send (factory.cli_effort_unavailable) when the help lacks the flag, lacks the level, is empty or fails. Through the
// real `midigenesis_ws factory run` path with the fake claude only: no model, no connection, nothing billable.
//   AC-1 the full argument list for high, xhigh and max (printed), exactly one --effort, and the only difference from an
//        arm without effort; AC-2 planted help: zero sends; AC-3 no effort, no flag; AC-4 the request and system bytes are
//        unchanged; AC-5 each record holds effort_control "passed" and the level; high and max give different argv
//        hashes; AC-6 CLAUDE_CODE_EFFORT_LEVEL never reaches the child (parent or extra variables).
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QTemporaryDir>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/ai/claude_cli.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

struct Out {
    int code = -1;
    QString out, err;
};

Out run(const QString& exe, const QStringList& args, const QStringList& addEnv = {}) {
    QProcess p;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    for (const char* k : {"ANTHROPIC_API_KEY", "ANTHROPIC_AUTH_TOKEN", "ANTHROPIC_BASE_URL", "ANTHROPIC_BEDROCK_BASE_URL",
                          "ANTHROPIC_VERTEX_BASE_URL", "ANTHROPIC_FOUNDRY_BASE_URL", "CLAUDE_CODE_OAUTH_TOKEN", "CLAUDE_CODE_USE_BEDROCK",
                          "CLAUDE_CODE_USE_VERTEX", "CLAUDE_CODE_USE_FOUNDRY", "AWS_BEARER_TOKEN_BEDROCK", "FAKE_CLAUDE_HELP",
                          "FAKE_CLAUDE_RECORD", "FAKE_CLAUDE_MODE", "FAKE_CLAUDE_FIXTURE"})
        env.remove(QString::fromLatin1(k));
    env.remove(QStringLiteral("MG_BUILD_TOKEN_DIR"));
    for (const QString& kv : addEnv) env.insert(kv.section('=', 0, 0), kv.section('=', 1));
    p.setProcessEnvironment(env);
    p.start(exe, args);
    if (!p.waitForFinished(120000)) {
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
    QFile f(path);
    if (f.open(QIODevice::WriteOnly)) (void)f.write(bytes);
}
QByteArray read(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

struct Cell {
    int code = -1;
    QString err;
    QStringList args;      // what the fake received
    QJsonObject fakeRec;   // the fake's record (args, env, stdin hash)
    QJsonObject record;    // cells/001/attempt-1/record.json
    QJsonObject cliCell;   // record.send_identity.cell
    QString requestSha;    // run.json cell 1 request_sha256
    QString planSha;       // the plan's sha256 as `factory plan` printed it
    bool sent = false;
};

// One run of one cell with `effort` ("" = the arm names none) and the planted help mode ("" = as Claude Code 2.1.355).
Cell oneCell(const QString& base, const QString& name, const QString& effort, const QString& helpMode) {
    const QString ws = QStringLiteral(MG_WS_EXE), fake = QStringLiteral(MG_FAKE_CLAUDE);
    const QString d = base + "/" + name;
    QDir().mkpath(d);
    const QString effortField = effort.isEmpty() ? QString() : QStringLiteral(R"("effort":"%1",)").arg(effort);
    write(d + "/arm.json", (QStringLiteral(R"({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5",)") + effortField +
                            QStringLiteral(R"J("max_tokens":8192,"cli_version":"0.0.0-fake (Claude Code)"})J"))
                               .toUtf8());
    write(d + "/pool.json", R"({"schema":"mg.factory.cells/1","cells":[{"number":1,"title":"One","brief":"a short funk song","seed":1}]})");
    const QString runDir = d + "/run";
    Out plan = run(ws, {"factory", "plan", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", runDir});
    const qsizetype at = plan.out.indexOf("plan sha256 ");
    const QString sha = at < 0 ? QString() : plan.out.mid(at + 12, 64);
    check(plan.code == 0 && sha.size() == 64, (name + ": plan").toStdString());
    check(run(ws, {"factory", "consent", "--run", runDir, "--plan-sha256", sha}).code == 0, (name + ": consent").toStdString());
    check(run(ws, {"factory", "usage", "--run", runDir, "--five-hour", "10", "--weekly", "20"}).code == 0, (name + ": reading").toStdString());
    const QString rec = d + "/fake-record.json";
    QStringList env = {"FAKE_CLAUDE_FIXTURE=" + QStringLiteral(MG_CLAUDE_CLI_FIXTURES "/success.jsonl"), "FAKE_CLAUDE_RECORD=" + rec,
                       "CLAUDE_CODE_EFFORT_LEVEL=low"};  // AC-6: a planted parent variable
    if (!helpMode.isEmpty()) env << "FAKE_CLAUDE_HELP=" + helpMode;
    Out r = run(ws, {"factory", "run", "--arm", d + "/arm.json", "--pool", d + "/pool.json", "--run", runDir, "--fake-claude", fake}, env);
    Cell c;
    c.planSha = sha;
    c.code = r.code;
    c.err = r.err + r.out;
    c.sent = QFile::exists(rec) || QDir(runDir + "/cells/001/attempt-1").exists();
    c.fakeRec = QJsonDocument::fromJson(read(rec)).object();
    for (const auto& a : c.fakeRec["args"].toArray()) c.args << a.toString();
    c.record = QJsonDocument::fromJson(read(runDir + "/cells/001/attempt-1/record.json")).object();
    c.cliCell = c.record["send_identity"].toObject()["cell"].toObject();
    const QJsonObject planned = QJsonDocument::fromJson(read(runDir + "/run.json")).object();
    const QJsonArray cells = planned["cells"].toArray();
    if (!cells.isEmpty()) c.requestSha = cells.first().toObject()["request_sha256"].toString();
    return c;
}

// One cell was sent and answered. The run then pauses (exit 4, factory.usage_unsettled) until an after-send reading is
// entered, which this test does not need.
bool replied(const Cell& c) { return (c.code == 0 || c.code == 4) && c.sent && c.record["state"].toString() == "replied"; }

QStringList expectedArgs(const QString& system, const QString& effort) {
    QStringList v = {"-p", "--output-format", "stream-json", "--verbose", "--include-hook-events", "--model", "claude-opus-5-5",
                     "--tools", "", "--setting-sources", "project,local", "--settings", QString::fromStdString(mg::ai::cliSettingsJson()),
                     "--disable-slash-commands", "--disallowedTools", "Skill,Agent", "--permission-mode", "dontAsk",
                     "--no-session-persistence", "--strict-mcp-config"};
    if (!effort.isEmpty()) v << "--effort" << effort;
    if (!system.isEmpty()) v << "--system-prompt" << system;
    return v;
}

QString systemOf(const QStringList& args) {
    const qsizetype i = args.indexOf("--system-prompt");
    return i >= 0 && i + 1 < args.size() ? args[i + 1] : QString();
}

}  // namespace

MG_TEST_MAIN_ARGS(factory_cli_effort, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir tmp;
    const QString base = tmp.path();

    // AC-3: an arm without effort passes none (the baseline the effort runs are compared with)
    const Cell none = oneCell(base, "none", QString(), QString());
    if (!replied(none)) std::printf("factory_cli_effort: no-effort run exit %d: %s\n", none.code, none.err.left(600).toUtf8().constData());
    check(replied(none), "no effort: the cell is sent");
    check(!none.args.contains("--effort"), "no effort: no --effort");
    // MG-4816: a factory cell starts in a private folder too
    const QString folder = QDir::fromNativeSeparators(none.fakeRec["cwd"].toString());
    check(QFileInfo(folder).fileName().startsWith("mg-claude-cli-") && !QFileInfo::exists(folder) &&
              !folder.startsWith(QDir::homePath() + "/", Qt::CaseInsensitive), "the cell's folder is private and gone");
    check(none.cliCell["effort_control"].toString() == "not_requested", "no effort: effort_control not_requested");
    check(none.cliCell.contains("effort") && none.cliCell["effort"].toString().isEmpty(), "no effort: the record's effort is empty");
    const QString system = systemOf(none.args);
    // This arm's sheet has no system text, so there is no --system-prompt; a sheet with one passes it there.
    check(none.args == expectedArgs(system, QString()), "no effort: the exact full argument list");

    QString highArgv, maxArgv, highPlan;
    for (const QString& level : {QStringLiteral("high"), QStringLiteral("xhigh"), QStringLiteral("max")}) {
        const Cell c = oneCell(base, level, level, QString());
        const std::string L = level.toStdString();
        check(replied(c), L + ": the cell is sent");
        // AC-1: the full list, printed so it can be read in the test log
        std::printf("factory_cli_effort: %s argv:", L.c_str());
        for (const QString& a : c.args) std::printf(" [%s]", a.left(60).toUtf8().constData());
        std::printf("\n");
        check(c.args == expectedArgs(system, level), L + ": the exact full argument list");
        check(c.args.count("--effort") == 1, L + ": exactly one --effort");
        QStringList without = c.args;
        const qsizetype i = without.indexOf("--effort");
        if (i >= 0) without.remove(i, 2);
        check(without == none.args, L + ": --effort <level> is the only difference from the arm without effort");
        // AC-4: request and system bytes unchanged
        check(c.fakeRec["stdin_sha256"].toString() == none.fakeRec["stdin_sha256"].toString() && !c.fakeRec["stdin_sha256"].toString().isEmpty(),
              L + ": the request bytes are unchanged");
        check(systemOf(c.args) == system, L + ": the system bytes are unchanged");
        check(c.requestSha == none.requestSha && !c.requestSha.isEmpty(), L + ": the planned request hash is unchanged");
        if (level == "high") highPlan = c.planSha;
        // AC-5: the record
        check(c.cliCell["effort_control"].toString() == "passed", L + ": effort_control passed");
        check(c.cliCell["effort"].toString() == level, L + ": the record names the level passed");
        // AC-6: the planted parent variable never reaches the child
        check(!c.fakeRec["env"].toObject().contains("CLAUDE_CODE_EFFORT_LEVEL"), L + ": CLAUDE_CODE_EFFORT_LEVEL is not in the child");
        if (level == "high") highArgv = c.cliCell["argv_sha256"].toString();
        if (level == "max") maxArgv = c.cliCell["argv_sha256"].toString();
    }
    check(!highArgv.isEmpty() && !maxArgv.isEmpty() && highArgv != maxArgv, "high and max give different argv hashes");

    // AC-2: planted help listings refuse before any send
    const struct {
        const char* mode;
        const char* level;
        const char* reason;
    } planted[] = {{"no_effort", "high", "does not list --effort"},
                   {"no_level", "xhigh", "does not list that level"},
                   {"no_level", "max", "does not list that level"},
                   {"empty", "high", "could not be read"},
                   {"fail", "high", "could not be read"}};
    for (const auto& p : planted) {
        const std::string what = std::string(p.mode) + "/" + p.level;
        const Cell c = oneCell(base, QStringLiteral("planted-%1-%2").arg(p.mode, p.level), p.level, p.mode);
        check(c.code != 0 && c.err.contains("factory.cli_effort_unavailable") && c.err.contains(p.reason),
              what + ": refused with factory.cli_effort_unavailable (" + p.reason + ")");
        check(!c.sent, what + ": zero sends");
    }
    // A listed level still runs under a shorter list (no_level lists low, medium, high)
    const Cell shortList = oneCell(base, "planted-no_level-high", "high", "no_level");
    check(replied(shortList) && shortList.args.count("--effort") == 1, "no_level/high: a listed level is sent");
    // FR-008: the listing never changes the plan: the same high arm plans to the same hash under either listing
    check(shortList.planSha == highPlan && highPlan.size() == 64, "no_level/high: the plan hash equals the high arm's under the full listing");
    // The studio path keeps not_controlled_by_cli when the flag is missing: an arm without effort is not refused by any help
    // MG-4116 (lead ruling 2026-12-23): an arm without effort whose help cannot be read twice, with no stored help of
    // the program (the stand-in uses none), is refused naming the needed flags (before: it ran unchecked); a help that
    // fails once and answers the second time runs; a help without a required flag is refused naming it.
    const Cell noneFail = oneCell(base, "planted-fail-none", QString(), "fail");
    check(noneFail.code != 0 && noneFail.err.contains("cli.flags_missing") && noneFail.err.contains("could not be confirmed") &&
              noneFail.err.contains("--no-session-persistence") && !noneFail.sent,
          "fail/no effort: refused with cli.flags_missing, zero sends");
    const Cell noneOnce = oneCell(base, "planted-fail-once-none", QString(), "fail_once:" + base + "/help-failed-once");
    check(replied(noneOnce) && !noneOnce.args.contains("--effort"), "fail_once/no effort: read again, runs without --effort");
    const Cell lacking = oneCell(base, "planted-no-flag-none", QString(), "no_flag:--no-session-persistence");
    check(lacking.code != 0 && lacking.err.contains("cli.flags_missing") && lacking.err.contains("does not list --no-session-persistence") &&
              !lacking.sent,
          "no_flag/no effort: refused naming --no-session-persistence, zero sends");

    // FR-003, US2/1 (MG-3915 re-check G3): rerun and interleave refuse too, and the refusal comes before consent.
    const QString ws = QStringLiteral(MG_WS_EXE), fake = QStringLiteral(MG_FAKE_CLAUDE);
    const QStringList noLevel = {"FAKE_CLAUDE_HELP=no_level", "FAKE_CLAUDE_FIXTURE=" + QStringLiteral(MG_CLAUDE_CLI_FIXTURES "/success.jsonl"),
                                 "FAKE_CLAUDE_RECORD=" + base + "/g3-fake-record.json"};
    auto armFile = [&](const QString& path, const QString& level) {
        write(path, (QStringLiteral(R"({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"%1",)").arg(level) +
                     QStringLiteral(R"J("max_tokens":8192,"cli_version":"0.0.0-fake (Claude Code)"})J"))
                        .toUtf8());
    };
    auto planShaOf = [](const QString& out) {
        const qsizetype at = out.indexOf("plan sha256 ");
        return at < 0 ? QString() : out.mid(at + 12, 64);
    };
    const QString g = base + "/g3";
    QDir().mkpath(g);
    armFile(g + "/max.json", "max");
    armFile(g + "/high.json", "high");
    write(g + "/pool.json", R"({"schema":"mg.factory.cells/1","cells":[{"number":1,"title":"One","brief":"a short funk song","seed":1},)"
                            R"({"number":2,"title":"Two","brief":"a second funk song","seed":2}]})");
    {  // MG-4116 FR-007: a run that does not use Claude Code is not stopped by a program whose help cannot be read, and sends it nothing
        write(g + "/mock.json", R"({"schema":"mg.factory.mock/1","default":{"text":"SONG \"m\"\nEND OF SONG\n"}})");
        write(g + "/mockarm.json", R"({"schema":"mg.factory.arm/1","route":"mock","model":"m","mock":"mock.json"})");
        const QString sent = g + "/mock-fake-record.json";
        const Out r = run(ws, {"factory", "run", "--arm", g + "/mockarm.json", "--pool", g + "/pool.json", "--run", g + "/mockRun", "--fake-claude", fake},
                          {"FAKE_CLAUDE_HELP=fail", "FAKE_CLAUDE_RECORD=" + sent});
        check(r.code == 0 && !(r.err + r.out).contains("cli.flags_missing"), "a run without Claude Code goes on: " + (r.err + r.out).left(600).toStdString());
        check(QDir(g + "/mockRun/cells/002/attempt-1").exists() && !QFile::exists(sent), "both songs are answered and none goes to Claude Code");
    }
    {  // before consent: a planned run without consent is refused for its effort, not asked for consent
        const QString runDir = g + "/noConsent";
        check(run(ws, {"factory", "plan", "--arm", g + "/max.json", "--pool", g + "/pool.json", "--run", runDir}).code == 0, "before consent: plan");
        const Out r = run(ws, {"factory", "run", "--arm", g + "/max.json", "--pool", g + "/pool.json", "--run", runDir, "--fake-claude", fake}, noLevel);
        check(r.code != 0 && (r.err + r.out).contains("factory.cli_effort_unavailable") && !(r.err + r.out).contains("consent.required"),
              "before consent: refused with factory.cli_effort_unavailable, not asked for consent");
        check(!QDir(runDir + "/cells/001/attempt-1").exists() && !QFile::exists(base + "/g3-fake-record.json"), "before consent: zero sends");
    }
    {  // rerun: a consented run refuses the rerun of a cell with an unlisted level
        const QString runDir = g + "/rerun";
        const Out plan = run(ws, {"factory", "plan", "--arm", g + "/max.json", "--pool", g + "/pool.json", "--run", runDir});
        check(plan.code == 0 && run(ws, {"factory", "consent", "--run", runDir, "--plan-sha256", planShaOf(plan.out)}).code == 0, "rerun: plan and consent");
        check(run(ws, {"factory", "usage", "--run", runDir, "--five-hour", "10", "--weekly", "20"}).code == 0, "rerun: reading");
        const Out r = run(ws, {"factory", "rerun", "--arm", g + "/max.json", "--pool", g + "/pool.json", "--run", runDir, "--cell", "1",
                               "--fake-claude", fake},
                          noLevel);
        check(r.code != 0 && (r.err + r.out).contains("factory.cli_effort_unavailable") && (r.err + r.out).contains("does not list that level"),
              "rerun: refused with factory.cli_effort_unavailable");
        check(!QDir(runDir + "/cells/001/attempt-1").exists() && !QFile::exists(base + "/g3-fake-record.json"), "rerun: zero sends");
    }
    {  // interleave of a listed arm (high) and an unlisted one (max): refused before the first position, zero sends in all
        write(g + "/il.json", R"({"schema":"mg.factory.interleave/1","order_seed":7,"runs":[)"
                              R"({"name":"a","arm":"high.json","pool":"pool.json","run":"ilA"},)"
                              R"({"name":"b","arm":"max.json","pool":"pool.json","run":"ilB"}]})");
        const QStringList il = {"factory", "interleave", "--plan", g + "/il.json", "--out", g + "/ilOut", "--fake-claude", fake};
        const Out dry = run(ws, QStringList(il) << "--dry-run", noLevel);
        check(dry.code == 0, "interleave: the dry run plans both runs (it starts no program)");
        int consented = 0;
        for (const QString& line : dry.out.split('\n'))
            if (line.startsWith("run ")) {
                const QString dir = g + "/il" + line.section(' ', 1, 1).toUpper();
                consented += run(ws, {"factory", "consent", "--run", dir, "--plan-sha256", planShaOf(line)}).code == 0 &&
                             run(ws, {"factory", "usage", "--run", dir, "--five-hour", "10", "--weekly", "20"}).code == 0;
            }
        check(consented == 2, "interleave: both runs consented and read");
        const Out r = run(ws, il, noLevel);
        const QString said = r.err + r.out;
        check(r.code != 0 && said.contains("factory.cli_effort_unavailable") && said.contains("run b"),
              "interleave: refused with factory.cli_effort_unavailable for run b");
        bool anyAttempt = false;
        for (const char* dir : {"/ilA", "/ilB"})
            for (const char* cell : {"/cells/001/attempt-1", "/cells/002/attempt-1"}) anyAttempt = anyAttempt || QDir(g + dir + cell).exists();
        check(!anyAttempt && !QFile::exists(base + "/g3-fake-record.json"), "interleave: zero sends in either run (none of run a's cells went out)");
        if (anyAttempt || r.code == 0) std::printf("factory_cli_effort: interleave exit %d: %s\n", r.code, said.left(600).toUtf8().constData());
    }

    // AC-6: neither the parent nor the extra variables can bring CLAUDE_CODE_EFFORT_LEVEL into the child
    const mg::ai::EnvMap env = mg::ai::buildCliEnvironment({{"CLAUDE_CODE_EFFORT_LEVEL", "low"}, {"PATH", "x"}},
                                                           {{"CLAUDE_CODE_EFFORT_LEVEL", "low"}, {"FAKE_CLAUDE_MODE", "m"}}, 0);
    check(env.count("CLAUDE_CODE_EFFORT_LEVEL") == 0 && env.count("FAKE_CLAUDE_MODE") == 1 && env.count("PATH") == 1,
          "buildCliEnvironment drops CLAUDE_CODE_EFFORT_LEVEL from parent and extra");

    // The level parser reads the real two-line listing and nothing else
    const auto lv = mg::ai::cliEffortLevels("  --effort <level>   Effort level for the current session\n"
                                            "                     (low, medium, high, xhigh, max)\n  --verbose  x\n");
    check(lv == std::vector<std::string>{"low", "medium", "high", "xhigh", "max"}, "cliEffortLevels reads the 2.1.355 listing");
    check(mg::ai::cliEffortLevels("  --verbose (a, b)\n").empty(), "cliEffortLevels: no --effort, no levels");
    check(mg::ai::cliEffortLevels("  --effort <level>   Effort level\r\n   (low, ultra)\r\n") == std::vector<std::string>{"low"},
          "cliEffortLevels keeps known levels only (CRLF)");

    if (failures == 0) std::printf("factory_cli_effort: OK\n");
    return failures == 0 ? 0 : 1;
}
