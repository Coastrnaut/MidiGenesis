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
    check(none.cliCell["effort_control"].toString() == "not_requested", "no effort: effort_control not_requested");
    const QString system = systemOf(none.args);
    // MG-3719: the factory sends the system text on standard input before the request (no --system-prompt), so the
    // stdin hash below covers both the request and the system bytes.
    check(none.args == expectedArgs(system, QString()), "no effort: the exact full argument list");

    QString highArgv, maxArgv;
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
    // The studio path keeps not_controlled_by_cli when the flag is missing: an arm without effort is not refused by any help
    const Cell noneFail = oneCell(base, "planted-fail-none", QString(), "fail");
    check(replied(noneFail) && !noneFail.args.contains("--effort"), "fail/no effort: runs without --effort");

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
