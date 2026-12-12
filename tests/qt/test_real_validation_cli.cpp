// MG-1215..1219: the Claude Code CLI backend of the real_validation developer tool (`--backend cli`), driven in process
// with MOCKS ONLY. Every CLI run here starts the fake claude test programs (group A's fake_claude_cli for single-turn
// requests, group B's cli_bridge_fake_claude with the cli_bridge_server bridge for tool loops), never the real Claude
// Code; every record of such a run is mock: true and never evidence. No key file, share or key ring is used.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>

#include "../tools/real_validation.h"
#include "midigenesis/core/json.h"

using namespace mg;

namespace {
Json readJson(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return Json();
    auto j = Json::parse(f.readAll().toStdString());
    return j.ok() ? j.value() : Json();
}
std::vector<Json> readLines(const QString& path) {
    std::vector<Json> out;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return out;
    while (!f.atEnd()) {
        const QByteArray l = f.readLine().trimmed();
        if (l.isEmpty()) continue;
        auto j = Json::parse(l.toStdString());
        if (j.ok()) out.push_back(j.value());
    }
    return out;
}
QByteArray readAll(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
// The single-turn fake (group A) as --cli-program.
QStringList fakeSingle() {
    return {"--cli-program", QStringLiteral(MG_FAKE_CLAUDE), "--cli-program-args", QStringLiteral(MG_FAKE_CLAUDE_PROGRAM), "--cli-version",
            "0.0.0-fake (test)"};
}
// The tool-loop fake (group B) and its bridge.
QStringList fakeLoop() {
    return {"--cli-loop-program", QStringLiteral(MG_QT_TESTS_EXE), "--cli-loop-program-args", "cli_bridge_fake_claude",
            "--cli-bridge-program", QStringLiteral(MG_QT_TESTS_EXE), "--cli-bridge-args", "cli_bridge_server"};
}
}  // namespace

class TestRealValidationCli : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void dryPlansNameTheBackend();
    void optionRefusals();
    void apiKeyVariableRefuses();
    void toolBridgeArguments();
    void planOnlyRunsOnTheSingleTurnFake();
    void toolUseRunsOnTheLoopFake();
    void aisongRunsOnBothFakes();
    void dryRunListsTheCliPlan();

private:
    QTemporaryDir dir_;
    QString path(const QString& n) const { return dir_.filePath(n); }
    int run(const QString& cmd, const QStringList& args) { return mgrv::run(QStringList{"real_validation", cmd} + args); }
};

void TestRealValidationCli::initTestCase() {
    QVERIFY(dir_.isValid());
    // The auth preflight refuses API-key variables; a developer machine may have one set. This test process never sends.
    for (const char* k : {"ANTHROPIC_API_KEY", "ANTHROPIC_AUTH_TOKEN", "ANTHROPIC_BASE_URL", "CLAUDE_CODE_USE_BEDROCK", "CLAUDE_CODE_USE_VERTEX"})
        qunsetenv(k);
}

// MG-1215 acceptance: dry plans with each value name the backend in the record; no value means api.
void TestRealValidationCli::dryPlansNameTheBackend() {
    const QStringList base = {"--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--windows", "first-window-per-track"};
    QCOMPARE(run("fullsong", base + QStringList{"--out", path("dry-none")}), 0);
    QCOMPARE(readJson(QDir(path("dry-none")).filePath("dry-run.json"))["backend"].asString(), std::string("api"));
    QCOMPARE(run("fullsong", base + QStringList{"--backend", "api", "--out", path("dry-api")}), 0);
    QCOMPARE(readJson(QDir(path("dry-api")).filePath("dry-run.json"))["backend"].asString(), std::string("api"));
    QCOMPARE(run("fullsong", base + fakeSingle() + QStringList{"--backend", "cli", "--out", path("dry-cli")}), 0);
    const Json d = readJson(QDir(path("dry-cli")).filePath("dry-run.json"));
    QCOMPARE(d["backend"].asString(), std::string("cli"));
    QCOMPARE(d["sent"].asInt(), std::int64_t(0));
    const auto spy = mgrv::transportSpy();
    QCOMPARE(spy.chainBuilds, std::int64_t(0));
    QCOMPARE(spy.adapterSends, std::int64_t(0));
    QVERIFY(!QFileInfo::exists(QDir(path("dry-cli")).filePath("cli-cells.jsonl")));
    // aisong too
    QCOMPARE(run("aisong", {"--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--backend", "cli", "--out", path("dry-ai")} + fakeSingle()), 0);
    QCOMPARE(readJson(QDir(path("dry-ai")).filePath("dry-run.json"))["backend"].asString(), std::string("cli"));
}

void TestRealValidationCli::optionRefusals() {
    const QStringList base = {"--provider", "claude", "--mock", "yes", "--dry-run", "yes"};
    QCOMPARE(run("fullsong", base + QStringList{"--backend", "cloud", "--out", path("r1")}), 2);  // real.backend_invalid
    for (const char* cmd : {"bench", "production", "resume", "resolve", "connect"})
        QCOMPARE(run(cmd, {"--backend", "cli", "--out", path("r2")}), 2);  // real.backend_unsupported
    QCOMPARE(run("fullsong", base + fakeSingle() + QStringList{"--backend", "cli", "--share", "research", "--out", path("r3")}), 2);
    QCOMPARE(run("fullsong", base + fakeSingle() + QStringList{"--backend", "cli", "--key-file", path("nokey"), "--out", path("r3b")}), 2);
    QCOMPARE(run("fullsong", base + QStringList{"--cli-version", "x", "--out", path("r4")}), 2);  // a CLI option with the API backend
    QCOMPARE(run("fullsong", base + QStringList{"--backend", "cli", "--cli-program", QStringLiteral(MG_FAKE_CLAUDE), "--out", path("r5")}), 2);
    QCOMPARE(run("fullsong", base + QStringList{"--backend", "cli", "--cli-version", "x", "--out", path("r6")}), 2);
    QCOMPARE(run("fullsong", base + QStringList{"--backend", "cli", "--cli-version", "x", "--cli-program", path("missing.exe"), "--out", path("r7")}), 2);
    // test seams only with --mock yes
    QCOMPARE(run("fullsong", {"--provider", "claude", "--dry-run", "yes", "--backend", "cli", "--out", path("r8")} + fakeSingle()), 2);
    // CLI needs --provider claude
    QCOMPARE(run("fullsong", {"--provider", "local", "--mock", "yes", "--dry-run", "yes", "--backend", "cli", "--out", path("r9")} + fakeSingle()), 2);
    // loop turn budget range
    for (const char* v : {"0", "33", "x"}) QCOMPARE(run("fullsong", base + QStringList{"--loop-turn-budget", v, "--out", path("r10")}), 2);
    QCOMPARE(run("aisong", base + QStringList{"--loop-turn-budget", "9", "--out", path("r11")}), 2);
    const auto spy = mgrv::transportSpy();
    QCOMPARE(spy.chainBuilds, std::int64_t(0));
}

void TestRealValidationCli::apiKeyVariableRefuses() {
    qputenv("ANTHROPIC_API_KEY", "planted-fake-not-a-key");
    const int code = run("fullsong", {"--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--backend", "cli", "--out", path("key")} + fakeSingle());
    qunsetenv("ANTHROPIC_API_KEY");
    QCOMPARE(code, 3);
    const QByteArray rec = readAll(QDir(path("key")).filePath("cli-preflight-refused.json"));
    QVERIFY(rec.contains("ANTHROPIC_API_KEY"));
    QVERIFY(!rec.contains("planted-fake-not-a-key"));  // names only (owner Q6)
    QVERIFY(!QFileInfo::exists(QDir(path("key")).filePath("dry-run.json")));
}

void TestRealValidationCli::toolBridgeArguments() {
    QCOMPARE(mgrv::run({"real_validation", "tool-bridge"}), 2);
    QCOMPARE(mgrv::run({"real_validation", "tool-bridge", "--pipe"}), 2);
    QCOMPARE(mgrv::run({"real_validation", "tool-bridge", "--name", "x"}), 2);
}

void TestRealValidationCli::planOnlyRunsOnTheSingleTurnFake() {
    const QString out = path("po");
    const int code = run("fullsong", QStringList{"--provider", "claude", "--mock", "yes", "--backend", "cli", "--variant", "plan_only", "--windows",
                                                 "first-window-per-track", "--repairs", "0", "--critique", "0", "--out", out, "--work", path("po-work")} +
                                         fakeSingle());
    QVERIFY2(code == 0 || code == 3, std::to_string(code).c_str());
    const Json r = readJson(QDir(out).filePath("result.json"));
    QCOMPARE(r["backend"].asString(), std::string("cli"));
    QCOMPARE(r["cli"]["arm"].asString(), std::string("cli"));
    QVERIFY(r["cli"]["mock"].asBool());
    QCOMPARE(r["cli"]["program"].asString(), QFileInfo(QStringLiteral(MG_FAKE_CLAUDE)).fileName().toStdString());
    QCOMPARE(r["cli"]["binary_sha256"].asString().size(), std::size_t(64));
    const auto cells = readLines(QDir(out).filePath("cli-cells.jsonl"));
    QVERIFY(!cells.empty());
    QCOMPARE(static_cast<std::int64_t>(cells.size()), r["cli"]["cells"].asInt());
    for (const auto& c : cells) {
        QCOMPARE(c["schema"].asString(), std::string("mg.rv.cli_cell/1"));
        QCOMPARE(c["backend"].asString(), std::string("cli"));
        QVERIFY(c["mock"].asBool());
        QCOMPARE(c["kind"].asString(), std::string("request"));
        QCOMPARE(c["cli_version"].asString(), std::string("0.0.0-fake (test)"));
        QVERIFY(!c["auth_mode"].asString().empty());
        QVERIFY(c["isolation"]["flags"].asArray().size() >= 8);
        QVERIFY(c["cli_divergences"].isObject());
        QVERIFY(c["cell"].isObject());
        QVERIFY(c["cell"]["mock"].asBool());
    }
    const QByteArray cellsText = readAll(QDir(out).filePath("cli-cells.jsonl"));
    QVERIFY(!cellsText.contains("Checked the song"));  // the scripted answer text never reaches the records (Q7)
    // the wire log names the backend and books nothing
    const auto wire = readLines(QDir(out).filePath("wire.jsonl"));
    QVERIFY(!wire.empty());
    QCOMPARE(wire.front()["event"].asString(), std::string("backend"));
    QCOMPARE(wire.front()["backend"].asString(), std::string("cli"));
    for (const auto& w : wire)
        if (w["event"].asString() == "dispatch") QCOMPARE(w["provider"].asString(), std::string("claude-cli"));
        else if (w["event"].asString() == "result") QCOMPARE(w["charged_usd"].asDouble(), 0.0);
}

void TestRealValidationCli::toolUseRunsOnTheLoopFake() {
    const QString out = path("tu");
    const int code = run("fullsong", QStringList{"--provider", "claude", "--mock", "yes", "--backend", "cli", "--variant", "tool_use", "--windows",
                                                 "first-window-per-track", "--repairs", "0", "--critique", "0", "--loop-turn-budget", "5", "--out", out,
                                                 "--work", path("tu-work")} +
                                         fakeSingle() + fakeLoop());
    QVERIFY2(code == 0 || code == 3, std::to_string(code).c_str());
    const Json r = readJson(QDir(out).filePath("result.json"));
    QCOMPARE(r["backend"].asString(), std::string("cli"));
    QCOMPARE(r["loop_turn_budget"].asInt(), std::int64_t(5));
    QCOMPARE(r["turns_counted_by"].asString(), std::string("cli"));
    int loops = 0;
    for (const auto& c : readLines(QDir(out).filePath("cli-cells.jsonl"))) {
        if (c["kind"].asString() != "loop") continue;
        ++loops;
        QCOMPARE(c["loop"]["loop_turn_budget"].asInt(), std::int64_t(5));
        QCOMPARE(c["loop"]["turns_counted_by"].asString(), std::string("cli"));
        QVERIFY(c["loop"]["census"].isObject());
        QVERIFY(c["loop_budget_pair"]["comparable"].asBool());
        bool maxTurns = false;
        const auto& argv = c["loop"]["argv"].asArray();
        for (std::size_t i = 0; i + 1 < argv.size(); ++i) maxTurns = maxTurns || (argv[i].asString() == "--max-turns" && argv[i + 1].asString() == "5");
        QVERIFY(maxTurns);
        bool noSessionPersistence = false;
        for (const auto& x : argv) noSessionPersistence = noSessionPersistence || x.asString() == "--no-session-persistence";
        QVERIFY(noSessionPersistence);  // the isolation flags reach the loop's command line (Q8)
        QCOMPARE(c["loop"]["mock"].asBool(), true);
    }
    QVERIFY(loops > 0);
    QCOMPARE(static_cast<std::int64_t>(loops), r["cli"]["loops"].asInt());
}

void TestRealValidationCli::aisongRunsOnBothFakes() {
    const QString out = path("ai");
    const int code = run("aisong", QStringList{"--provider", "claude", "--mock", "yes", "--backend", "cli", "--loop-turn-budget", "3", "--out", out, "--work",
                                               path("ai-work")} +
                                       fakeSingle() + fakeLoop());
    QVERIFY2(code == 0 || code == 3, std::to_string(code).c_str());
    const Json r = readJson(QDir(out).filePath("result.json"));
    QCOMPARE(r["backend"].asString(), std::string("cli"));
    QCOMPARE(r["plan"]["real_path"].asString(), std::string("ok"));  // the plan came from the single-turn fake
    QCOMPARE(r["loop_turn_budget"].asInt(), std::int64_t(3));
    QCOMPARE(r["turns_counted_by"].asString(), std::string("cli"));
    QVERIFY(r["cli"]["cells"].asInt() >= 1);
}

// MG-1216 acceptance: the dry plan lists the command lines, the bridge, the tools and the bounds; nothing is started.
void TestRealValidationCli::dryRunListsTheCliPlan() {
    const QString record = path("fake-record.jsonl");
    qputenv("FAKE_CLAUDE_RECORD", record.toUtf8());
    const QString out = path("dry-plan");
    const int code = run("fullsong", QStringList{"--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--backend", "cli", "--variant", "tool_use",
                                                 "--windows", "first-window-per-track", "--loop-turn-budget", "4", "--max-tokens", "2000", "--timeout", "120",
                                                 "--out", out} +
                                         fakeSingle() + fakeLoop());
    QCOMPARE(code, 0);
    const Json d = readJson(QDir(out).filePath("dry-run.json"));
    const Json& p = d["cli_plan"];
    QVERIFY(p.isObject());
    QVERIFY(p["single_turn"]["argv"].asArray().size() > 4);
    QCOMPARE(p["single_turn"]["argv"].asArray()[0].asString(), QFileInfo(QStringLiteral(MG_FAKE_CLAUDE)).fileName().toStdString());
    QVERIFY(p["loop"]["argv_template"].asArray().size() > 10);
    QCOMPARE(p["loop"]["mcp_server"].asString(), std::string("mgcell"));
    QCOMPARE(p["loop"]["bridge"]["args"].asArray()[0].asString(), std::string("cli_bridge_server"));
    QCOMPARE(p["estimate_basis"].asString(), std::string("api_prices_worst_case"));
    QCOMPARE(p["cli_version"].asString(), std::string("0.0.0-fake (test)"));
    QVERIFY(p["isolation"]["flags"].asArray().size() >= 8);
    const QByteArray text = readAll(QDir(out).filePath("dry-run.json"));
    QVERIFY(text.contains("<system prompt: per request"));  // a placeholder, never prompt text
    QVERIFY(!d["cells"].asArray().empty());
    for (const auto& c : d["cells"].asArray()) {
        QCOMPARE(c["max_turns"].asInt(), std::int64_t(4));
        QCOMPARE(c["output_cap_tokens"].asInt(), std::int64_t(2000));
        QCOMPARE(c["timeout_seconds"].asInt(), std::int64_t(120));
        QVERIFY(c["processes"].asInt() >= 1);
        QVERIFY(c["worst_usd"].asDouble() > 0);
        QVERIFY(!c["tools"].asArray().empty());
        QVERIFY(c["tools"].asArray()[0].asString().rfind("mcp__mgcell__", 0) == 0);
    }
    QVERIFY(d["caps"]["note"].asString().find("nothing is booked") != std::string::npos);
    QCOMPARE(d["verdict"].asString(), std::string("accepted"));
    // nothing was started or written
    QVERIFY(!QFileInfo::exists(record));
    for (const char* f : {"wire.jsonl", "cli-cells.jsonl", "checkpoint.jsonl", "result.json"}) QVERIFY2(!QFileInfo::exists(QDir(out).filePath(f)), f);
    QVERIFY(!QFileInfo::exists(QDir(out).filePath("cli-fake")));
    const auto spy = mgrv::transportSpy();
    QCOMPARE(spy.chainBuilds, std::int64_t(0));
    QCOMPARE(spy.adapterSends, std::int64_t(0));
    // aisong lists each role's tools
    const QString ai = path("dry-plan-ai");
    QCOMPARE(run("aisong", QStringList{"--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--backend", "cli", "--loop-turn-budget", "3", "--out", ai} +
                               fakeSingle() + fakeLoop()),
             0);
    const Json da = readJson(QDir(ai).filePath("dry-run.json"));
    QVERIFY(da["cli_plan"]["loop"].isObject());
    QCOMPARE(da["cells"].asArray()[1]["max_turns"].asInt(), std::int64_t(3));
    QVERIFY(!da["cells"].asArray()[1]["role_tools"].asArray().empty());
    QVERIFY(!QFileInfo::exists(record));
    qunsetenv("FAKE_CLAUDE_RECORD");
    // the API dry plan has no CLI plan
    QCOMPARE(run("fullsong", {"--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--out", path("dry-plan-api")}), 0);
    QVERIFY(!readJson(QDir(path("dry-plan-api")).filePath("dry-run.json")).contains("cli_plan"));
    // a refused CLI dry run writes no plan
    QCOMPARE(run("fullsong", {"--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--backend", "cli", "--share", "research", "--out", path("dry-plan-bad")} +
                                 fakeSingle()),
             2);
    QVERIFY(!QFileInfo::exists(QDir(path("dry-plan-bad")).filePath("dry-run.json")));
}

MG_QTEST_GUILESS_MAIN(test_real_validation_cli, TestRealValidationCli)
#include "test_real_validation_cli.moc"
