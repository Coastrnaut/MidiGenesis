// MG-1215..1219: the Claude Code CLI backend of the real_validation developer tool (`--backend cli`), driven in process
// with MOCKS ONLY. Every CLI run here starts the fake claude test programs (group A's fake_claude_cli for single-turn
// requests, group B's cli_bridge_fake_claude with the cli_bridge_server bridge for tool loops), never the real Claude
// Code; every record of such a run is mock: true and never evidence. No key file, share or key ring is used.
#include "mg_test_main.h"
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QScopeGuard>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <set>
#include <system_error>
#include <thread>

#include "../support/console_capture.h"
#include "../support/counting_key_store.h"
#include "../tools/real_validation.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/reply_records.h"  // MG-4907

using namespace mg;

namespace {
// MG-1079: the mock clock of a key-ring run, pinned before the ring's hard stop (ai::kKeyRingHardStopUtc,
// 2026-12-13T04:59:00Z); on the system clock every such run is refused with budget.campaign_ended after that time.
const QString kMockNowUtc = QStringLiteral("2026-12-12T12:00:00.000Z");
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
void writeReading(const QString& path, double pct) {
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
    f.write(QByteArray("{\"schema\":\"mg.cli_usage_reading/1\",\"weekly_used_percent\":") + QByteArray::number(pct) +
            ",\"read_utc\":\"2026-12-11T23:00:00Z\"}");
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
// MG-4116: the stand-in's own --help text, `add` appended and the lines naming `leaveOut` removed, saved as a --cli-help file.
QStringList helpFile(const QString& path, const QByteArray& leaveOut = {}, const QByteArray& add = {}) {
    QProcess p;
    p.start(QStringLiteral(MG_FAKE_CLAUDE), {QStringLiteral(MG_FAKE_CLAUDE_PROGRAM), "--help"});
    if (!p.waitForFinished(20000)) return {};
    QByteArray text;
    for (const QByteArray& line : p.readAllStandardOutput().split('\n'))
        if (leaveOut.isEmpty() || !line.contains(leaveOut + ' ')) text += line + '\n';
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly) || f.write(text + add) < 0) return {};
    return {"--cli-help", path};
}
bool hasFlag(const Json& argv, const std::string& flag, const std::string& value = {}) {
    const auto& a = argv.asArray();
    for (std::size_t i = 0; i < a.size(); ++i)
        if (a[i].asString() == flag && (value.empty() || (i + 1 < a.size() && a[i + 1].asString() == value))) return true;
    return false;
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
    void cleanupTestCase();
    void dryPlansNameTheBackend();
    void optionRefusals();
    void mockRunStartsOnlyTheStandIn();
    void cliRunRefusesAMisspelledSwitch();
    void apiKeyVariableRefuses();
    void toolBridgeArguments();
    void planOnlyRunsOnTheSingleTurnFake();
    void toolUseRunsOnTheLoopFake();
    void aisongRunsOnBothFakes();
    void dryRunListsTheCliPlan();
    void maxTurnsOnlyWhenTheHelpListsIt();
    void updatedProgramStartsNothing();
    void updatedProgramStartsNoToolLoop();
    void missingProgramStartsNothing();
    void usageStopAndLedger();
    void resumeWithoutResending();
    void loopsNeedTheirLinesOnDisk();
    void midiParityAcrossBackends();
    void stableRequestIdsAcrossResume();
    void aRefusedAnswerIsNeverSentAgain();
    void recordsOfOneBackendNeverApproveTheOther();
    void deniedConsentStopsACliRun();
    void theCliDryRunPrintsItsPlan();
    void toolLoopsKeepTheUsageStopAndTheOutputCap();
    void aSavedLoopOfAnotherRequestIsRefused();

private:
    QTemporaryDir dir_;
    std::shared_ptr<mgtest::CountingStore> keys_ = std::make_shared<mgtest::CountingStore>();
    QString path(const QString& n) const { return dir_.filePath(n); }
    int run(const QString& cmd, const QStringList& args) { return mgrv::run(QStringList{"real_validation", cmd} + args); }
};

void TestRealValidationCli::initTestCase() {
    QVERIFY2(mg::ai::noLiveCalls(), "run this test through CTest: MG_NO_LIVE_CALLS=1 is not set");
    QVERIFY(dir_.isValid());
    mgrv::testing::setCredentialStore(keys_);
    mgrv::testing::setRealRunBarrier(true);  // no run of this program without stand-ins gets past the checks
    // The auth preflight refuses API-key variables; a developer machine may have one set. This test process never sends.
    for (const char* k : {"ANTHROPIC_API_KEY", "ANTHROPIC_AUTH_TOKEN", "ANTHROPIC_BASE_URL", "CLAUDE_CODE_USE_BEDROCK", "CLAUDE_CODE_USE_VERTEX"})
        qunsetenv(k);
}

void TestRealValidationCli::cleanupTestCase() {
    QCOMPARE(mgrv::testing::realRunsStopped(), 0);  // none got that far
    QCOMPARE(keys_->reads, 0);                      // and nobody asked for a stored key
    mgrv::testing::setRealRunBarrier(false);
    mgrv::testing::setCredentialStore(nullptr);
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
    QCOMPARE(run("aisong", QStringList{"--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--backend", "cli", "--out", path("dry-ai")} + fakeSingle()), 0);
    // MG-1337: the CLI backend books no cost, so --spend-records would leave an empty file: the same run is refused with it.
    const QString costFile = QDir(path("dry-ai-cost")).filePath("cost.jsonl");
    QCOMPARE(run("aisong", QStringList{"--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--backend", "cli", "--out", path("dry-ai-cost"),
                                       "--spend-records", costFile} + fakeSingle()), 2);
    QVERIFY(!QFileInfo::exists(costFile));
    QCOMPARE(readJson(QDir(path("dry-ai")).filePath("dry-run.json"))["backend"].asString(), std::string("cli"));
}

void TestRealValidationCli::optionRefusals() {
    const QStringList base = {"--provider", "claude", "--mock", "yes", "--dry-run", "yes"};
    QCOMPARE(run("fullsong", base + QStringList{"--backend", "cloud", "--out", path("refuse-1")}), 2);  // real.backend_invalid
    for (const char* cmd : {"bench", "production", "resume", "resolve", "connect"})
        QCOMPARE(run(cmd, QStringList{"--backend", "cli", "--out", path("refuse-2")}), 2);  // real.backend_unsupported
    QCOMPARE(run("fullsong", base + fakeSingle() + QStringList{"--backend", "cli", "--share", "research", "--out", path("refuse-3")}), 2);
    QCOMPARE(run("fullsong", base + fakeSingle() + QStringList{"--backend", "cli", "--key-file", path("nokey"), "--out", path("refuse-3b")}), 2);
    QCOMPARE(run("fullsong", base + QStringList{"--cli-version", "x", "--out", path("refuse-4")}), 2);  // a CLI option with the API backend
    QCOMPARE(run("fullsong", base + QStringList{"--backend", "cli", "--cli-program", QStringLiteral(MG_FAKE_CLAUDE), "--out", path("refuse-5")}), 2);
    QCOMPARE(run("fullsong", base + QStringList{"--backend", "cli", "--cli-version", "x", "--out", path("refuse-6")}), 2);
    QCOMPARE(run("fullsong", base + QStringList{"--backend", "cli", "--cli-version", "x", "--cli-program", path("missing.exe"), "--out", path("refuse-7")}), 2);
    // test seams only with --mock yes
    QCOMPARE(run("fullsong", QStringList{"--provider", "claude", "--dry-run", "yes", "--backend", "cli", "--out", path("refuse-8")} + fakeSingle()), 2);
    // CLI needs --provider claude
    QCOMPARE(run("fullsong", QStringList{"--provider", "local", "--mock", "yes", "--dry-run", "yes", "--backend", "cli", "--out", path("r9")} + fakeSingle()), 2);
    // loop turn budget range
    for (const char* v : {"0", "33", "x"}) QCOMPARE(run("fullsong", base + QStringList{"--loop-turn-budget", v, "--out", path("r10")}), 2);
    QCOMPARE(run("aisong", base + QStringList{"--loop-turn-budget", "9", "--out", path("r11")}), 2);
    const auto spy = mgrv::transportSpy();
    QCOMPARE(spy.chainBuilds, std::int64_t(0));
}

// MG-4538: a mock run needs no approval, so it never starts a program that is not the project's stand-in. The file here has
// the real program's name and no stand-in mark; it is not a program, so nothing could start even without the check.
void TestRealValidationCli::mockRunStartsOnlyTheStandIn() {
    const QString other = path("claude.exe");
    QFile f(other);
    QVERIFY(f.open(QIODevice::WriteOnly) && f.write("not the stand-in") > 0);
    f.close();
    const QStringList base = {"--provider", "claude", "--mock", "yes", "--backend", "cli", "--cli-version", "0.0.0-fake (test)"};
    for (const char* cmd : {"fullsong", "aisong"}) {
        const QString single = path(QString("real-single-%1").arg(cmd)), loop = path(QString("real-loop-%1").arg(cmd));
        QCOMPARE(run(cmd, base + QStringList{"--cli-program", other, "--out", single, "--work", single + "-work"}), 2);
        QVERIFY(!QFileInfo::exists(single));
        QCOMPARE(run(cmd, base + QStringList{"--cli-program", QStringLiteral(MG_FAKE_CLAUDE), "--cli-program-args", QStringLiteral(MG_FAKE_CLAUDE_PROGRAM),
                                             "--cli-loop-program", other, "--out", loop, "--work", loop + "-work"}), 2);
        QVERIFY(!QFileInfo::exists(loop));
        const QString bridge = path(QString("real-bridge-%1").arg(cmd));
        QCOMPARE(run(cmd, base + QStringList{"--cli-program", QStringLiteral(MG_FAKE_CLAUDE), "--cli-program-args", QStringLiteral(MG_FAKE_CLAUDE_PROGRAM),
                                             "--cli-bridge-program", other, "--out", bridge, "--work", bridge + "-work"}), 2);
        QVERIFY(!QFileInfo::exists(bridge));
    }
    // A dry run starts nothing, so it may name the real program.
    QCOMPARE(run("aisong", base + QStringList{"--dry-run", "yes", "--cli-program", other, "--out", path("real-dry")}), 0);
}

void TestRealValidationCli::cliRunRefusesAMisspelledSwitch() {
    // With --cli-program too, only the exact word counts. Stand-in program; no row has an approval, so none could start it.
    int n = 0;
    for (const char* cmd : {"fullsong", "aisong"})
        for (const char* option : {"dry-run", "mock", "preflight", "variant"})
            for (const char* word : {"yes", "Yes", "YES", "true", "1", "", "maybe", "Offline"}) {
                const bool isVariant = QString(option) == "variant";
                const QString out = path(QString("cli-switch-%1").arg(++n)), name = QString("%1 --%2 '%3'").arg(cmd, option, word);
                QStringList args = QStringList{"--provider", "claude", "--backend", "cli", "--require-authorization", "yes", "--out", out, "--work",
                                               out + "-work", QString("--") + option, word} + fakeSingle();
                if (QString(option) != "mock") args << "--mock" << "yes";
                QVERIFY2(run(cmd, args) == (QString(word) == "yes" && !isVariant ? 3 : 2), qPrintable(name));  // 3: the approval is missing
                const auto spy = mgrv::transportSpy();
                QVERIFY2(spy.chainBuilds == 0 && spy.adapterSends == 0 && spy.transportAttempts == 0, qPrintable(name));
                QVERIFY2(!QFileInfo::exists(out + "-work"), qPrintable(name));
            }
}

void TestRealValidationCli::apiKeyVariableRefuses() {
    qputenv("ANTHROPIC_API_KEY", "planted-fake-not-a-key");
    const int code = run("fullsong", QStringList{"--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--backend", "cli", "--out", path("key")} + fakeSingle());
    // MG-5356: a dry run that names the folder of a run is refused before this check could write its file there.
    const QByteArray real = R"({"schema":"a.run/1","committed_usd":1.5})";
    int held[2] = {-1, -1}, n = 0;
    for (const char* cmd : {"fullsong", "aisong"}) {
        const QString out = path(QString("key-held-") + cmd);
        QFile f(out + "/result.json");
        if (QDir().mkpath(out) && f.open(QIODevice::WriteOnly) && f.write(real) == real.size()) {
            f.close();
            held[n] = run(cmd, QStringList{"--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--backend", "cli", "--out", out} + fakeSingle());
        }
        ++n;
    }
    qunsetenv("ANTHROPIC_API_KEY");
    for (const int refused : held) QCOMPARE(refused, 2);
    for (const char* cmd : {"fullsong", "aisong"}) {
        const QString out = path(QString("key-held-") + cmd);
        QCOMPARE(QDir(out).entryList(QDir::Files | QDir::Hidden), QStringList{"result.json"});
        QCOMPARE(readAll(out + "/result.json"), real);
    }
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
    // MG-4369 FR-006: the result names the number asked for beside isolation, not confirmed; isolation keeps its 4 names
    QCOMPARE(r["cli"]["repeats"]["limit_requested"].asInt(-1), std::int64_t(0));
    QVERIFY(r["cli"]["repeats"]["limit_confirmed"].isBool() && !r["cli"]["repeats"]["limit_confirmed"].asBool());
    QCOMPARE(r["cli"]["isolation"]["variables"].asArray().size(), std::size_t(4));
    QVERIFY(!r["cli"].contains("resumed_on_new_build"));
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
        QCOMPARE(c["repeats"]["count"].asInt(-1), std::int64_t(0));  // MG-4369: measured, none in this stream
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
        const auto& argv = c["loop"]["argv"].asArray();
        QVERIFY(!hasFlag(c["loop"]["argv"], "--max-turns"));  // MG-4116: no help was read, so nothing confirms the flag
        QCOMPARE(c["loop"]["max_turns_control"].asString(), std::string("enforced_by_parent"));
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
    const int code = run("aisong", QStringList{"--provider", "claude", "--mock", "yes", "--backend", "cli", "--loop-turn-budget", "3", "--attempt", "4", "--out",
                                               out, "--work", path("ai-work")} +
                                       fakeSingle() + fakeLoop());
    QVERIFY2(code == 0 || code == 3, std::to_string(code).c_str());
    const Json r = readJson(QDir(out).filePath("result.json"));
    QCOMPARE(r["backend"].asString(), std::string("cli"));
    QCOMPARE(r["plan"]["real_path"].asString(), std::string("ok"));  // the plan came from the single-turn fake
    QCOMPARE(r["loop_turn_budget"].asInt(), std::int64_t(3));
    QCOMPARE(r["turns_counted_by"].asString(), std::string("cli"));
    QVERIFY(r["cli"]["cells"].asInt() >= 1);
    QCOMPARE(r["attempt"].asInt(), std::int64_t(4));  // MG-1218 FR-006: aisong records its attempt too
    for (const auto& c : readLines(QDir(out).filePath("cli-cells.jsonl"))) QCOMPARE(c["attempt"].asInt(), std::int64_t(4));
}

// MG-4116 (FR-005): --max-turns is passed, to a single request and to a tool loop, only when the recorded help lists it.
void TestRealValidationCli::maxTurnsOnlyWhenTheHelpListsIt() {
    struct Row {
        const char* name;
        QStringList help;
        const char* source;
        bool passed;
    };
    const std::vector<Row> rows = {{"none", {}, "no help read", false},
                                   {"full", helpFile(path("help-full.txt")), "help_file", true},
                                   {"lacking", helpFile(path("help-lacking.txt"), "--max-turns"), "help_file", false}};
    QCOMPARE(rows[1].help.size(), qsizetype(2));
    for (const Row& row : rows) {
        const QStringList common = QStringList{"--provider", "claude", "--mock", "yes", "--backend", "cli", "--variant", "tool_use", "--windows",
                                               "first-window-per-track", "--loop-turn-budget", "5"} + fakeSingle() + fakeLoop() + row.help;
        const QString dry = path(QStringLiteral("mt-dry-") + row.name);
        QCOMPARE(run("fullsong", common + QStringList{"--dry-run", "yes", "--out", dry}), 0);
        const Json plan = readJson(QDir(dry).filePath("dry-run.json"))["cli_plan"];
        QCOMPARE(plan["flag_support"]["source"].asString(), std::string(row.source));
        QVERIFY(plan["single_turn"]["argv"].asArray().size() > 4);
        QCOMPARE(hasFlag(plan["single_turn"]["argv"], "--max-turns", "1"), row.passed);
        QCOMPARE(hasFlag(plan["single_turn"]["argv"], "--max-turns"), row.passed);
        QCOMPARE(hasFlag(plan["loop"]["argv_template"], "--max-turns"), row.passed);
        if (row.help.isEmpty()) QVERIFY(!hasFlag(plan["single_turn"]["argv"], "--effort"));
        const QString out = path(QStringLiteral("mt-") + row.name);
        const int code = run("fullsong", common + QStringList{"--repairs", "0", "--critique", "0", "--out", out, "--work", out + "-work"});
        QVERIFY2(code == 0 || code == 3, std::to_string(code).c_str());
        int loops = 0;
        for (const auto& c : readLines(QDir(out).filePath("cli-cells.jsonl"))) {
            if (c["kind"].asString() != "loop") continue;
            ++loops;
            QCOMPARE(hasFlag(c["loop"]["argv"], "--max-turns", "5"), row.passed);
            QCOMPARE(c["loop"]["max_turns_control"].asString(), std::string(row.passed ? "passed" : "enforced_by_parent"));
        }
        QVERIFY(loops > 0);
    }
}

// The update of the two tests below: the new program file takes the old one's name in one rename, so there is never a moment
// without a file at that path (two renames left one, and a loop that started then was refused by the live-call guard as
// provider.live_refused instead of cli.flags_missing: gate 7, 9afc6dc16a). While the old file still runs, Windows refuses to
// replace it; the caller tries again 2 ms later, and a cell that starts meanwhile starts from the old file, as before.
static bool replaceInOneStep(const QString& from, const QString& to) {
    std::error_code ec;
    std::filesystem::rename(std::filesystem::path(from.toStdWString()), std::filesystem::path(to.toStdWString()), ec);
    return !ec;
}

// MG-4116: the recorded help counts for one program file. Claude Code updates itself after the run's first request (another
// file takes its name, replaceInOneStep): nothing starts from the new file, and the run stops with the refusal.
void TestRealValidationCli::updatedProgramStartsNothing() {
    const QString copy = path("claude-copy.exe"), newer = path("claude-newer.exe"), out = path("updated");
    for (const QString& p : {copy, newer}) {
        QVERIFY(QFile::copy(QStringLiteral(MG_FAKE_CLAUDE), p));
        (void)QFile(p).setPermissions(QFile(p).permissions() | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
    }
    QFile f(newer);
    QVERIFY(f.open(QIODevice::Append) && f.write("updated") == 7);
    f.close();
    const QStringList help = helpFile(path("help-updated.txt"));
    QCOMPARE(help.size(), qsizetype(2));
    std::atomic<bool> done{false}, updated{false};
    std::thread updater([&] {
        while (!done && !updated) {
            if (readAll(QDir(out).filePath("cli-cells.jsonl")).contains('\n'))
                updated = replaceInOneStep(newer, copy);
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
    });
    const int code = run("fullsong", QStringList{"--provider", "claude", "--mock", "yes", "--backend", "cli", "--variant", "plan_only", "--windows",
                                                 "first-window-per-track", "--repairs", "0", "--critique", "0", "--out", out, "--work", path("updated-work"),
                                                 "--cli-program", copy, "--cli-program-args", QStringLiteral(MG_FAKE_CLAUDE_PROGRAM), "--cli-version",
                                                 "0.0.0-fake (test)"} + help);
    done = true;
    updater.join();
    QVERIFY(updated);
    QVERIFY(code != 0);
    const auto cells = readLines(QDir(out).filePath("cli-cells.jsonl"));
    QVERIFY(cells.size() >= 2);
    // The first request after the update is refused with the reason and stops the run. The windows after it are recorded as
    // not started, with "real.halted".
    std::size_t refusedAt = 0;
    while (refusedAt < cells.size() && cells[refusedAt]["failure_code"].asString() != "cli.flags_missing") ++refusedAt;
    QVERIFY2(refusedAt >= 1 && refusedAt < cells.size(), cells.back().dump().c_str());
    for (std::size_t i = 0; i < refusedAt; ++i) QVERIFY2(cells[i]["started"].asBool(), cells[i].dump().c_str());
    for (std::size_t i = refusedAt; i < cells.size(); ++i) {
        QVERIFY2(!cells[i]["started"].asBool(true), cells[i].dump().c_str());
        if (i > refusedAt) QCOMPARE(cells[i]["failure_code"].asString(), std::string("real.halted"));
    }
    QCOMPARE(readJson(QDir(out).filePath("result.json"))["stop_reason"].asString(), std::string("cli.flags_missing"));
}

// The gap itself (lead 12-26): the program file is gone after the run's first request (an update that renames it away and
// has not yet put the new one in place). Nothing starts after that, and the reason the person reads says the program was not
// found. Known red (lead, an id for the product follows): under MG_NO_LIVE_CALLS=1 (every test) the live-call guard answers
// first ("provider.live_refused ... MG_NO_LIVE_CALLS=1 is set"), and without it the text is "could not be read".
void TestRealValidationCli::missingProgramStartsNothing() {
    const QString copy = path("gone-copy.exe"), out = path("gone");
    QVERIFY(QFile::copy(QStringLiteral(MG_FAKE_CLAUDE), copy));
    (void)QFile(copy).setPermissions(QFile(copy).permissions() | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
    const QStringList help = helpFile(path("help-gone.txt"));
    QCOMPARE(help.size(), qsizetype(2));
    std::atomic<bool> done{false}, gone{false};
    std::thread updater([&] {
        while (!done && !gone) {
            if (readAll(QDir(out).filePath("cli-cells.jsonl")).contains('\n')) gone = QFile::rename(copy, copy + ".old");
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
    });
    const int code = run("fullsong", QStringList{"--provider", "claude", "--mock", "yes", "--backend", "cli", "--variant", "plan_only", "--windows",
                                                 "first-window-per-track", "--repairs", "0", "--critique", "0", "--out", out, "--work", path("gone-work"),
                                                 "--cli-program", copy, "--cli-program-args", QStringLiteral(MG_FAKE_CLAUDE_PROGRAM), "--cli-version",
                                                 "0.0.0-fake (test)"} + help);
    done = true;
    updater.join();
    QVERIFY(gone);
    QVERIFY(code != 0);
    const auto cells = readLines(QDir(out).filePath("cli-cells.jsonl"));
    QVERIFY(cells.size() >= 2);
    std::size_t refusedAt = 0;
    while (refusedAt < cells.size() && cells[refusedAt]["started"].asBool(true)) ++refusedAt;
    QVERIFY2(refusedAt >= 1 && refusedAt < cells.size(), cells.back().dump().c_str());
    // MG-5149: the first refused request has the program's own reason; the run stops there, and later ones name that stop.
    QVERIFY2(cells[refusedAt]["failure_code"].asString() == "cli.binary_unreadable", cells[refusedAt].dump().c_str());
    for (std::size_t i = refusedAt; i < cells.size(); ++i) {
        QVERIFY2(!cells[i]["started"].asBool(true), cells[i].dump().c_str());
        const std::string why = cells[i]["failure_code"].asString();
        QVERIFY2(why == "cli.binary_unreadable" || why == "real.halted", cells[i].dump().c_str());
    }
    QString said;
    for (QDirIterator it(out, QDir::Files, QDirIterator::Subdirectories); it.hasNext();) said += QString::fromUtf8(readAll(it.next()));
    QVERIFY2(!said.contains("MG_NO_LIVE_CALLS=1 is set"), "a missing program was reported as a live-call refusal");
    QVERIFY2(said.contains("the Claude Code program wasn't found; it may be updating"), "the reason does not say that the program was not found");
}

// MG-4116 (T035): the same for tool loops. The tool-loop stand-in is the run's own --cli-program here, as Claude Code is in a
// real run, and it is updated once the first loop's record is on disk: that loop ran, every loop after the update is refused.
void TestRealValidationCli::updatedProgramStartsNoToolLoop() {
    const QString copy = path("loop-copy.exe"), newer = path("loop-newer.exe"), out = path("updated-loop");
    for (const QString& p : {copy, newer}) {
        QVERIFY(QFile::copy(QStringLiteral(MG_QT_TESTS_EXE), p));
        (void)QFile(p).setPermissions(QFile(p).permissions() | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
    }
    QFile f(newer);
    QVERIFY(f.open(QIODevice::Append) && f.write("updated") == 7);
    f.close();
    const QStringList help = helpFile(path("help-updated-loop.txt"));
    QCOMPARE(help.size(), qsizetype(2));
    std::atomic<bool> done{false}, updated{false};
    std::thread updater([&] {
        while (!done && !updated) {
            if (readAll(QDir(out).filePath("cli-cells.jsonl")).contains('\n'))
                updated = replaceInOneStep(newer, copy);
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
    });
    const int code = run("fullsong", QStringList{"--provider", "claude", "--mock", "yes", "--backend", "cli", "--variant", "tool_use", "--windows",
                                                 "first-window-per-track", "--repairs", "0", "--critique", "0", "--loop-turn-budget", "3", "--out", out,
                                                 "--work", path("updated-loop-work"), "--cli-program", copy, "--cli-program-args",
                                                 "cli_bridge_fake_claude", "--cli-version", "0.0.0-fake (test)", "--cli-bridge-program",
                                                 QStringLiteral(MG_QT_TESTS_EXE), "--cli-bridge-args", "cli_bridge_server"} + help);
    done = true;
    updater.join();
    QVERIFY(updated);
    QCOMPARE(code, 3);
    int started = 0, refused = 0;
    for (const auto& c : readLines(QDir(out).filePath("cli-cells.jsonl"))) {
        QCOMPARE(c["kind"].asString(), std::string("loop"));
        if (c["failure_code"].asString() == "cli.flags_missing") {
            ++refused;
            QVERIFY(!c["started"].asBool(true) && !c["loop"].isObject());
        } else {
            ++started;
            QVERIFY2(refused == 0 && c["loop"]["argv"].isArray(), c.dump().c_str());  // nothing starts once one loop was refused
        }
    }
    QVERIFY(started >= 1);
    QVERIFY(refused >= 1);
    const Json r = readJson(QDir(out).filePath("result.json"));
    QCOMPARE(r["cli"]["loops"].asInt(), static_cast<std::int64_t>(started));
    QCOMPARE(r["stop_reason"].asString(), std::string("cli.flags_missing"));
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
    // MG-4369: the lane plan names the number asked for beside isolation, never inside it
    QCOMPARE(p["repeats"]["limit_requested"].asInt(-1), std::int64_t(0));
    QVERIFY(p["repeats"]["limit_confirmed"].isBool() && !p["repeats"]["limit_confirmed"].asBool());
    QCOMPARE(p["isolation"]["variables"].asArray().size(), std::size_t(4));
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
    for (const auto& role : da["cells"].asArray()[1]["role_tools"].asArray()) {  // MG-1216 SC-002: every role loop lists its tools
        QVERIFY(!role["role"].asString().empty());
        QVERIFY2(!role["tools"].asArray().empty(), role["role"].asString().c_str());
        for (const auto& t : role["tools"].asArray()) QVERIFY2(t.asString().rfind("mcp__mgcell__", 0) == 0, t.asString().c_str());
    }
    QVERIFY(!QFileInfo::exists(record));
    qunsetenv("FAKE_CLAUDE_RECORD");
    // the API dry plan has no CLI plan
    QCOMPARE(run("fullsong", QStringList{"--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--windows", "first-window-per-track", "--out", path("dry-plan-api")}), 0);
    QVERIFY(!readJson(QDir(path("dry-plan-api")).filePath("dry-run.json")).contains("cli_plan"));
    // a refused CLI dry run writes no plan
    QCOMPARE(run("fullsong", QStringList{"--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--backend", "cli", "--share", "research", "--out", path("dry-plan-bad")} +
                                 fakeSingle()),
             2);
    QVERIFY(!QFileInfo::exists(QDir(path("dry-plan-bad")).filePath("dry-run.json")));
}

// MG-1217 acceptance: the weekly usage stop (start + 5 points or 85%, fail closed), the CLI usage ledger apart from the
// API spend files, and the per-cell caps.
void TestRealValidationCli::usageStopAndLedger() {
    const QString reading = path("usage-reading.json"), spend = path("cli-spend.jsonl");
    {
        QFile f(spend);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("{\"usd\":1.25,\"note\":\"planted\"}\n");
    }
    const QByteArray spendBefore = readAll(spend);
    const QStringList common = QStringList{"--provider", "claude", "--mock", "yes", "--backend", "cli", "--variant", "plan_only", "--windows",
                                           "first-window-per-track", "--repairs", "0", "--critique", "0", "--usage-file", reading, "--usage-start", "10",
                                           "--spend-file", spend} +
                               fakeSingle();
    // 1. a reading under the stop: cells run, one usage row per started cell, caps recorded, spend file unchanged
    writeReading(reading, 12);
    const QString ok = path("usage-ok");
    int code = run("fullsong", common + QStringList{"--cell-time-cap", "45", "--out", ok, "--work", path("usage-ok-work")});
    QVERIFY2(code == 0 || code == 3, std::to_string(code).c_str());
    const auto cells = readLines(QDir(ok).filePath("cli-cells.jsonl"));
    const auto rows = readLines(QDir(ok).filePath("cli-usage.jsonl"));
    QVERIFY(!cells.empty());
    QCOMPARE(rows.size(), cells.size());
    for (const auto& c : cells) {
        QCOMPARE(c["caps"]["time_cap_seconds"].asInt(), std::int64_t(45));
        QCOMPARE(c["caps"]["turn_cap"].asInt(), std::int64_t(1));
        QVERIFY(c["caps"]["output_cap_tokens"].asInt() > 0);
    }
    for (const auto& r : rows) {
        QCOMPARE(r["schema"].asString(), std::string("mg.rv.cli_usage/1"));
        QCOMPARE(r["label"].asString(), std::string("estimate: subscription"));
        QCOMPARE(r["cost_basis"].asString(), std::string("estimate_subscription"));
        QCOMPARE(r["charged_usd"].asDouble(), 0.0);
        QCOMPARE(r["weekly_used_percent"].asDouble(), 12.0);
        QCOMPARE(r["usage_start"].asDouble(), 10.0);
        QVERIFY(r["mock"].asBool());
        QVERIFY(r["usage_source"].asString() == "cli_reported" || r["usage_source"].asString() == "not_reported");
    }
    QCOMPARE(readAll(spend), spendBefore);  // SC-002: the spend file is untouched
    const Json res = readJson(QDir(ok).filePath("result.json"));
    QCOMPARE(res["cli"]["cost_basis"].asString(), std::string("estimate_subscription"));
    QCOMPARE(res["cli"]["time_cap_seconds"].asInt(), std::int64_t(45));
    // 2. start + 5 reached: no cell starts, the run halts with cli.usage_stop
    writeReading(reading, 15);
    const QString record = path("usage-record.jsonl");
    qputenv("FAKE_CLAUDE_RECORD", record.toUtf8());
    const QString stop = path("usage-stop");
    code = run("fullsong", common + QStringList{"--out", stop, "--work", path("usage-stop-work")});
    QVERIFY(code != 0);
    QVERIFY(!QFileInfo::exists(record));  // nothing started
    QVERIFY(!QFileInfo::exists(QDir(stop).filePath("cli-usage.jsonl")));
    bool stopEvent = false;
    for (const auto& w : readLines(QDir(stop).filePath("wire.jsonl")))
        if (w["event"].asString() == "usage_stop") {
            stopEvent = true;
            QCOMPARE(w["code"].asString(), std::string("cli.usage_stop"));
            QCOMPARE(w["reason"].asString(), std::string("delta"));
        }
    QVERIFY(stopEvent);
    // 3. a malformed reading fails closed
    {
        QFile f(reading);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write("{\"weekly_used_percent\":\"lots\"}");
    }
    const QString unknown = path("usage-unknown");
    code = run("fullsong", common + QStringList{"--out", unknown, "--work", path("usage-unknown-work")});
    QVERIFY(code != 0);
    QVERIFY(!QFileInfo::exists(record));
    bool unknownEvent = false;
    for (const auto& w : readLines(QDir(unknown).filePath("wire.jsonl"))) unknownEvent = unknownEvent || w["code"].asString() == "cli.usage_unknown";
    QVERIFY(unknownEvent);
    // 4. the ceiling refuses before anything starts
    writeReading(reading, 90);
    QCOMPARE(run("fullsong", common + QStringList{"--out", path("usage-ceiling"), "--work", path("usage-ceiling-work")}), 3);
    writeReading(reading, 12);
    QCOMPARE(run("fullsong", QStringList{"--provider", "claude", "--mock", "yes", "--backend", "cli", "--usage-file", reading, "--usage-start", "85", "--out",
                              path("usage-ceiling2")} + fakeSingle()),
             3);
    QVERIFY(!QFileInfo::exists(record));
    qunsetenv("FAKE_CLAUDE_RECORD");
    // 5. option rules: both or neither; ranges; CLI only
    QCOMPARE(run("fullsong", QStringList{"--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--backend", "cli", "--usage-start", "10", "--out",
                              path("usage-r1")} + fakeSingle()),
             2);
    QCOMPARE(run("fullsong", QStringList{"--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--backend", "cli", "--usage-file", reading, "--usage-start",
                              "101", "--out", path("usage-r2")} + fakeSingle()),
             2);
    for (const char* t : {"10", "4000"})
        QCOMPARE(run("fullsong", QStringList{"--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--backend", "cli", "--cell-time-cap", t, "--out",
                                  path("usage-r3")} + fakeSingle()),
                 2);
    QCOMPARE(run("fullsong", QStringList{"--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--cell-time-cap", "60", "--out", path("usage-r4")}), 2);
    // a real (non-mock) CLI run without the usage options is a usage error before anything starts
    QCOMPARE(run("fullsong", QStringList{"--provider", "claude", "--dry-run", "yes", "--backend", "cli", "--cli-program", QStringLiteral(MG_FAKE_CLAUDE),
                              "--cli-version", "0.0.0-fake (test)", "--out", path("usage-refuse-5")}),
             2);
    // 6. the dry plan shows the stop and the time cap
    const QString dry = path("usage-dry");
    QCOMPARE(run("fullsong", QStringList{"--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--backend", "cli", "--usage-file", reading, "--usage-start",
                              "10", "--cell-time-cap", "90", "--windows", "first-window-per-track", "--out", dry} + fakeSingle()),
             0);
    const Json d = readJson(QDir(dry).filePath("dry-run.json"));
    QCOMPARE(d["cli_plan"]["usage_stop"]["stop_at"].asDouble(), 15.0);
    QCOMPARE(d["cli_plan"]["usage_stop"]["reading"].asDouble(), 12.0);
    QCOMPARE(d["cells"].asArray()[0]["time_cap_seconds"].asInt(), std::int64_t(90));
}

// MG-1218 acceptance: a CLI run resumed from its checkpoint serves answered loops and never restarts an uncertain one.
void TestRealValidationCli::resumeWithoutResending() {
    const QString cp = path("resume-cp.jsonl");
    auto args = [&](const QString& out) {
        return QStringList{"--provider", "claude", "--mock", "yes", "--backend", "cli", "--variant", "tool_use", "--windows", "first-window-per-track",
                           "--repairs", "0", "--critique", "0", "--loop-turn-budget", "3", "--checkpoint", cp, "--out", out, "--work", out + "-work"} +
               fakeSingle() + fakeLoop();
    };
    // 1. the first run checkpoints every loop
    const QString r1 = path("resume-1");
    int code = run("fullsong", args(r1) + QStringList{"--attempt", "2"});
    QVERIFY2(code == 0 || code == 3, std::to_string(code).c_str());
    const Json res1 = readJson(QDir(r1).filePath("result.json"));
    const std::int64_t loops = res1["cli"]["loops"].asInt();
    QVERIFY(loops > 0);
    QCOMPARE(res1["attempt"].asInt(), std::int64_t(2));
    for (const auto& c : readLines(QDir(r1).filePath("cli-cells.jsonl"))) QCOMPARE(c["attempt"].asInt(), std::int64_t(2));
    for (const auto& u : readLines(QDir(r1).filePath("cli-usage.jsonl"))) QCOMPARE(u["attempt"].asInt(), std::int64_t(2));
    int answers = 0;
    bool backendLine = false;
    for (const auto& l : readLines(cp)) {
        answers += l["event"].asString() == "loop_answer";
        backendLine = backendLine || (l["event"].asString() == "checkpoint_backend" && l["backend"].asString() == "cli");
    }
    QCOMPARE(static_cast<std::int64_t>(answers), loops);
    QVERIFY(backendLine);
    // 2. a rerun serves every loop from the checkpoint: no CLI process
    const QString r2 = path("resume-2");
    code = run("fullsong", args(r2));
    QVERIFY2(code == 0 || code == 3, std::to_string(code).c_str());
    const Json res2 = readJson(QDir(r2).filePath("result.json"));
    QCOMPARE(res2["cli"]["loops"].asInt(), std::int64_t(0));
    QCOMPARE(res2["cli"]["loops_replayed"].asInt(), loops);
    QCOMPARE(res2["cli"]["loops_uncertain"].asInt(), std::int64_t(0));
    QVERIFY(!QFileInfo::exists(QDir(r2).filePath("cli-fake/loop-1.json")));
    QVERIFY(!res2["cli"].contains("resumed_on_new_build"));  // MG-4369: the same build resumed, nothing to say
    // 3. the first loop's answer lost (as after a crash): that loop is uncertain and not restarted
    {
        QFile f(cp);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QList<QByteArray> lines = f.readAll().split('\n');
        f.close();
        QByteArray kept;
        bool dropped = false;
        for (const auto& l : lines) {
            if (l.trimmed().isEmpty()) continue;
            if (!dropped && l.contains("\"loop_answer\"")) {
                dropped = true;
                continue;
            }
            kept += l.trimmed() + "\n";
        }
        QVERIFY(dropped);
        // MG-4369 FR-006: as if the lane had last run on another build (a planted, made-up build sum)
        kept += "{\"event\":\"checkpoint_build\",\"build_sha256\":\"" + QByteArray(64, 'a') + "\",\"utc\":\"2026-12-23T00:00:00Z\"}\n";
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write(kept);
    }
    const QString r3 = path("resume-3");
    run("fullsong", args(r3));
    const Json res3 = readJson(QDir(r3).filePath("result.json"));
    QCOMPARE(res3["cli"]["loops"].asInt(), std::int64_t(0));
    QCOMPARE(res3["cli"]["loops_uncertain"].asInt(), std::int64_t(1));
    QCOMPARE(res3["cli"]["loops_replayed"].asInt(), loops - 1);
    QVERIFY(res3["cli"]["resumed_on_new_build"].asBool());  // MG-4369: a lane resumed on a new build says so
    bool uncertainEvent = false;
    for (const auto& w : readLines(QDir(r3).filePath("wire.jsonl"))) uncertainEvent = uncertainEvent || w["event"].asString() == "uncertain_not_resent";
    QVERIFY(uncertainEvent);
    // 4. the other backend never resumes this checkpoint (owner Q4: a switch is a new attempt)
    QCOMPARE(run("fullsong", QStringList{"--provider", "claude", "--mock", "yes", "--variant", "tool_use", "--windows", "first-window-per-track", "--checkpoint",
                                         cp, "--out", path("resume-api"), "--work", path("resume-api-work")}),
             2);
    // 5. attempt range
    for (const char* n : {"0", "100", "x"})
        QCOMPARE(run("fullsong", QStringList{"--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--attempt", n, "--out", path("resume-r")}), 2);
}

// MG-1134 FR-019, FR-020: no loop starts without its dispatch lines on disk; after a lost answer line no further loop
// starts.
void TestRealValidationCli::loopsNeedTheirLinesOnDisk() {
    using Fault = mg::platform::AppendFault;
    int n = 0;
    auto loopsAfter = [&](const QString& file, const char* event, Fault fault) {
        const QString out = path(QString("loop-disk-%1").arg(++n));
        mgrv::testing::plantRecordFault(file, event, fault);
        const int code = run("fullsong", QStringList{"--provider", "claude", "--mock", "yes", "--backend", "cli", "--variant", "tool_use", "--windows",
                                                     "first-window-per-track", "--repairs", "0", "--critique", "0", "--loop-turn-budget", "3", "--checkpoint",
                                                     out + "-loops.jsonl", "--out", out, "--work", out + "-work"} +
                                             fakeSingle() + fakeLoop());
        mgrv::testing::plantRecordFault({}, {}, Fault::None);
        if (code != 3) return std::int64_t(-1);
        const Json r = readJson(QDir(out).filePath("result.json"));
        return r["stop_reason"].asString() == "real.record_write" ? r["cli"]["loops"].asInt() : std::int64_t(-2);
    };
    QCOMPARE(loopsAfter("loops.jsonl", "loop_dispatch", Fault::DiskFull), std::int64_t(0));
    QCOMPARE(loopsAfter("wire.jsonl", "dispatch", Fault::Flush), std::int64_t(0));
    QCOMPARE(loopsAfter("wire.jsonl", "result", Fault::DiskFull), std::int64_t(1));
    QCOMPARE(loopsAfter("loops.jsonl", "loop_answer", Fault::DiskFull), std::int64_t(1));
}

// MG-1219: the songs index of one run (<out>/experiments/<experiment>/<utc>/songs/index.csv under a mock run).
static QString findSongsIndex(const QString& out) {
    QDirIterator it(QDir(out).filePath("experiments"), QStringList{"index.csv"}, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString f = it.next();
        if (QFileInfo(f).dir().dirName() == "songs") return f;
    }
    return {};
}

// MG-1219 acceptance: the same scripted answers give the same song files and window outcomes on both backends; CLI songs
// are kept in their own arm; keep-copy verifies CLI songs.
void TestRealValidationCli::midiParityAcrossBackends() {
    // The API mock needs a key file (fixture values only, in the temporary folder) and its own spend file.
    const QString keys = path("par-keys.txt");
    {
        QFile f(keys);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write((QStringLiteral("acct-mg1219") + QChar('@') + QStringLiteral("fixture.invalid\n") + QStringLiteral("sk-ant-fake-mg1219-") + QString(32, QChar('0')) +
                 "\n")
                    .toUtf8());
    }
    const QStringList apiKey = {"--key-file", keys, "--spend-file", path("par-spend.jsonl")};
    // 1. aisong: API mock against the CLI fakes
    const QString apiOut = path("par-api"), cliOut = path("par-cli");
    int code = run("aisong", QStringList{"--provider", "claude", "--mock", "yes", "--loop-turn-budget", "3", "--out", apiOut, "--work", path("par-api-work")} + apiKey);
    QVERIFY2(code == 0 || code == 3, std::to_string(code).c_str());
    code = run("aisong", QStringList{"--provider", "claude", "--mock", "yes", "--backend", "cli", "--loop-turn-budget", "3", "--keep-copy", path("par-copy"),
                                     "--out", cliOut, "--work", path("par-cli-work")} +
                             fakeSingle() + fakeLoop());
    QVERIFY2(code == 0 || code == 3, std::to_string(code).c_str());
    const Json ra = readJson(QDir(apiOut).filePath("result.json")), rc = readJson(QDir(cliOut).filePath("result.json"));
    QVERIFY(ra["final"]["song_kept"].asBool());
    QVERIFY(rc["final"]["song_kept"].asBool());
    QCOMPARE(ra["final"]["song_sha256"].asString().size(), std::size_t(64));
    QCOMPARE(rc["final"]["song_sha256"].asString(), ra["final"]["song_sha256"].asString());
    QCOMPARE(rc["final"]["plan_sha256"].asString(), ra["final"]["plan_sha256"].asString());
    // the index rows: same file bytes (sha256 per extension), arm and command per backend, nine columns each
    auto rows = [](const QString& index) {
        std::map<QString, QStringList> byExt;
        QFile f(index);
        if (!f.open(QIODevice::ReadOnly)) return byExt;
        const QList<QByteArray> lines = f.readAll().split('\n');
        for (int i = 1; i < lines.size(); ++i) {
            const QString l = QString::fromUtf8(lines[i]).trimmed();
            if (l.isEmpty()) continue;
            const QStringList c = l.split(',');
            byExt[QFileInfo(c[0]).suffix()] = c;
        }
        return byExt;
    };
    const QString ia = findSongsIndex(apiOut), ic = findSongsIndex(cliOut);
    QVERIFY(!ia.isEmpty() && !ic.isEmpty());
    const auto a = rows(ia), c = rows(ic);
    for (const char* ext : {"mid", "mgl", "mgproj"}) {
        QVERIFY2(a.count(ext) && c.count(ext), ext);
        QCOMPARE(a.at(ext).size(), 9);
        QCOMPARE(c.at(ext).size(), 9);
        QCOMPARE(c.at(ext)[7], a.at(ext)[7]);  // sha256
        QCOMPARE(a.at(ext)[3], QString("claude"));
        QCOMPARE(c.at(ext)[3], QString("claude-cli"));
        QVERIFY(c.at(ext)[0].startsWith("claude-cli/"));
        QVERIFY(c.at(ext)[8].endsWith(" --backend cli"));
        QVERIFY(!a.at(ext)[8].contains("--backend"));
    }
    // keep-copy of the CLI song verifies
    const Json kc = readJson(QDir(cliOut).filePath("keep-copy.json"));
    QVERIFY(kc["verify"]["verified"].asBool());
    QCOMPARE(kc["verify"]["checked"].asInt(), std::int64_t(1));
    // 2. fullsong tool_use: the same window outcome on both backends
    const QStringList fs = {"--provider", "claude", "--mock", "yes", "--variant", "tool_use", "--windows", "first-window-per-track", "--repairs", "0", "--critique", "0",
                            "--loop-turn-budget", "3"};
    // MG-1127 FR-002 (merged with the CLI backend): fullsong reads no key file; the API mock arm runs on a planted mock key ring
    // (labels and caps only, in the temporary folder) with a song cap, as tests/qt/fs/fsa_route.cpp does.
    QString ringLedger;
    {
        QDir().mkpath(path("par-ring"));
        ai::KeyRingLedger l;
        QVERIFY(ai::addKey(l, "k1", 200'000'000, false).ok());
        for (auto& k : l.keys) k.terms = ai::KeyTerms{"2026-11-01", "test fixture terms", "2026-12-01T00:00:00.000Z"};  // MG-3528
        ringLedger = QDir(path("par-ring")).filePath("keyring-ledger.json");
        QVERIFY(ai::saveKeyRingLedger(ringLedger.toStdString(), l).ok());
    }
    const QStringList apiRing = {"--share", "research", "--key-ring-ledger", ringLedger, "--song-cap-usd", "5", "--now-utc", kMockNowUtc};
    code = run("fullsong", fs + apiRing + QStringList{"--out", path("pfs-api"), "--work", path("pfs-api-work")});
    QVERIFY2(code == 0 || code == 3, std::to_string(code).c_str());
    code = run("fullsong", fs + fakeSingle() + fakeLoop() + QStringList{"--backend", "cli", "--out", path("pfs-cli"), "--work", path("pfs-cli-work")});
    QVERIFY2(code == 0 || code == 3, std::to_string(code).c_str());
    const Json fa = readJson(QDir(path("pfs-api")).filePath("result.json"))["report"], fc = readJson(QDir(path("pfs-cli")).filePath("result.json"))["report"];
    QVERIFY(fa.isObject() && fc.isObject());
    // MG-4907: the result file of each run, on both backends, holds what `midigenesis replies` reads from its folder.
    for (const char* n : {"par-api", "par-cli", "pfs-api", "pfs-cli"}) {
        const auto folder = orch::readRunReplies(pathFromUtf8(path(n).toStdString()));
        QVERIFY2(folder.ok() && !folder.value().rows.empty(), n);
        QCOMPARE(readJson(QDir(path(n)).filePath("result.json"))["reply_diagnosis"].dump(), orch::repliesJson({folder.value()}).dump());
    }
    QVERIFY(!fa["final"]["hash"].asString().empty());
    QCOMPARE(fc["final"]["hash"].asString(), fa["final"]["hash"].asString());
    QCOMPARE(fc["notes"].dump(), fa["notes"].dump());
    QCOMPARE(fc["tracks"].dump(), fa["tracks"].dump());
    const auto& sa = fa["stages"].asArray();
    const auto& sc = fc["stages"].asArray();
    QCOMPARE(sc.size(), sa.size());
    for (std::size_t i = 0; i < sa.size(); ++i)
        for (const char* k : {"name", "draft_hash", "merged", "failed", "quarantined"}) QCOMPARE(sc[i][k].dump(), sa[i][k].dump());
}

// MG-2775 (backlog.r8_502.ac01): every wire-log line about a request names it by its checkpoint key (request_key) and
// the run's attempt, so a resumed run's served and refused requests join the first run's lines. Fakes only.
// MG-3020: Claude Code ran and answered with another model, so the answer is refused. The request left all the same: it is
// in the records and the usage file, its part doesn't read as never attempted, and a restart doesn't send it again. The same
// holds for a checkpoint of an older program, which wrote "before_sending" for it.
void TestRealValidationCli::aRefusedAnswerIsNeverSentAgain() {
    const auto back = qScopeGuard([] { mgrv::testing::setMockAnswerModel({}); });
    for (const char* variant : {"plan_only", "tool_use"}) {
        const QString v = QString::fromLatin1(variant), cp = path(v + "-swap-cp.jsonl"), older = path(v + "-swap-older.jsonl");
        const bool loop = v == "tool_use";
        auto args = [&](const QString& out, const QString& checkpoint) {
            return QStringList{"--provider", "claude", "--mock", "yes", "--backend", "cli", "--variant", v, "--windows", "first-window-per-track",
                               "--repairs", "0", "--critique", "0", "--loop-turn-budget", "3", "--out", out, "--work", out + "-work",
                               "--checkpoint", checkpoint} + fakeSingle() + fakeLoop();
        };
        // 1. every answer comes from another model
        mgrv::testing::setMockAnswerModel("claude-other-model");
        const QString first = path(v + "-swap-1");
        QVERIFY(run("fullsong", args(first, cp)) != 0);
        std::set<std::string> sent;
        for (const auto& w : readLines(QDir(first).filePath("wire.jsonl")))
            if (w["event"].asString() == "dispatch") sent.insert(w["request_key"].asString());
        QVERIFY(!sent.empty());
        std::size_t swapped = 0, usageLines = 0;
        for (const auto& c : readLines(QDir(first).filePath("cli-cells.jsonl"))) {
            if (c["failure_code"].asString() != "cli.model_swap") continue;
            ++swapped;
            QVERIFY2(loop || c["started"].asBool(), c.dump().c_str());
        }
        QCOMPARE(swapped, sent.size());
        for (const auto& u : readLines(QDir(first).filePath("cli-usage.jsonl"))) {
            ++usageLines;
            QVERIFY2(!u["usage_source"].asString().empty(), u.dump().c_str());  // reported, or named as not reported
        }
        QCOMPARE(usageLines, sent.size());
        const Json result = readJson(QDir(first).filePath("result.json"));
        QCOMPARE(result["generation"]["provider_calls"].asInt(), std::int64_t(sent.size()));
        std::size_t attempted = 0;
        for (const auto& w : result["window_outcomes"].asArray())
            if (w["attempt_state"].asString() == "attempted" && !w["nothing_planned"].asBool()) ++attempted;  // MG-3020 R6: a resting track is counted apart
        QVERIFY2(attempted == sent.size(), result["window_outcomes"].dump().c_str());
        // 2. the restart, now with the right model, and once more over the lines of an older program
        QByteArray text = readAll(cp);
        // A request that the run's halt held back (real.halted) never left; only the lines of the requests that left are read.
        for (const auto& l : readLines(cp))
            if (l["event"].asString() == "failed" && sent.count(l["key"].asString()))
                QVERIFY2(!l["before_sending"].asBool(true) && l["request_left"].asBool(), l.dump().c_str());
        if (!loop) QVERIFY(text.contains("\"before_sending\":false"));
        if (!loop) QVERIFY(text.contains("\"request_left\":true"));
        text.replace("\"before_sending\":false", "\"before_sending\":true").replace("\"request_left\":true,", "").replace(",\"request_left\":true", "")
            .replace("\"request_left\":false,", "").replace(",\"request_left\":false", "");  // an older program wrote neither
        QVERIFY(!text.contains("request_left"));
        QFile f(older);
        QVERIFY(f.open(QIODevice::WriteOnly) && f.write(text) == text.size());
        f.close();
        mgrv::testing::setMockAnswerModel({});
        for (const QString& from : {cp, older}) {
            const QString again = path(v + (from == cp ? "-swap-2" : "-swap-3"));
            run("fullsong", args(again, from));
            std::set<std::string> held;
            for (const auto& w : readLines(QDir(again).filePath("wire.jsonl"))) {
                const std::string key = w["request_key"].asString();
                if (w["event"].asString() == "dispatch") QVERIFY2(!sent.count(key), ("sent again: " + key).c_str());
                if (w["event"].asString() == "uncertain_not_resent") held.insert(key);
            }
            QVERIFY2(held == sent, qPrintable(from));
        }
        if (loop) continue;
        // 3. a line of an older program with each code that comes after the start, one that nobody knows and one from before the start
        for (const char* code : {"cli.max_turns", "cli.max_budget", "cli.isolation_void", "cli.api_key_source", "cli.continued", "cli.output_too_large",
                                 "cli.a_code_of_tomorrow", "cli.request_too_large"}) {
            const bool free = std::string(code) == "cli.request_too_large";
            const QString one = path(QStringLiteral("old-line-") + code + ".jsonl"), out = path(QStringLiteral("old-line-") + code);
            QByteArray lines = text;
            QVERIFY(lines.contains("\"cli.model_swap\""));
            lines.replace("\"cli.model_swap\"", QByteArray("\"") + code + "\"");
            QFile o(one);
            QVERIFY(o.open(QIODevice::WriteOnly) && o.write(lines) == lines.size());
            o.close();
            run("fullsong", args(out, one));
            std::set<std::string> again, held;
            for (const auto& w : readLines(QDir(out).filePath("wire.jsonl"))) {
                const std::string key = w["request_key"].asString();
                if (w["event"].asString() == "dispatch" && sent.count(key)) again.insert(key);
                if (w["event"].asString() == "uncertain_not_resent") held.insert(key);
            }
            QVERIFY2(again == (free ? sent : std::set<std::string>{}), code);
            QVERIFY2(held == (free ? std::set<std::string>{} : sent), code);
        }
    }
}

void TestRealValidationCli::stableRequestIdsAcrossResume() {
    const QString cp = path("ids-cp.jsonl");
    auto args = [&](const QString& out, bool withCheckpoint) {
        QStringList a{"--provider", "claude", "--mock", "yes", "--backend", "cli", "--variant", "tool_use", "--windows", "first-window-per-track",
                      "--repairs", "0", "--critique", "0", "--loop-turn-budget", "3", "--attempt", "3", "--out", out, "--work", out + "-work"};
        if (withCheckpoint) a << "--checkpoint" << cp;
        return a + fakeSingle() + fakeLoop();
    };
    const QStringList startOrEnd{"dispatch", "result"};
    // 1. the first run: each request started once, every start and result line named
    const QString r1 = path("ids-1");
    int code = run("fullsong", args(r1, true));
    QVERIFY2(code == 0 || code == 3, std::to_string(code).c_str());
    std::map<std::string, std::int64_t> started;
    for (const auto& w : readLines(QDir(r1).filePath("wire.jsonl"))) {
        const QString ev = QString::fromStdString(w["event"].asString());
        if (!startOrEnd.contains(ev)) continue;
        const std::string key = w["request_key"].asString();
        QVERIFY2(!key.empty(), (ev + " line without request_key").toUtf8().constData());
        QCOMPARE(w["attempt"].asInt(), std::int64_t(3));
        if (ev == "dispatch") {
            QVERIFY2(!started.count(key), ("request_key started twice: " + key).c_str());
            started[key] = w["attempt"].asInt();
        }
    }
    QVERIFY(!started.empty());
    // 2. the last loop's answer lost (as after a crash)
    {
        QFile f(cp);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QList<QByteArray> lines = f.readAll().split('\n');
        f.close();
        int last = -1;
        for (int i = 0; i < lines.size(); ++i)
            if (lines[i].contains("\"loop_answer\"")) last = i;
        QVERIFY(last >= 0);
        QByteArray kept;
        for (int i = 0; i < lines.size(); ++i)
            if (i != last && !lines[i].trimmed().isEmpty()) kept += lines[i].trimmed() + "\n";
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write(kept);
    }
    // 3. the resume names every first-run request with the same key and attempt, served or refused, never started
    const QString r2 = path("ids-2");
    run("fullsong", args(r2, true));
    std::map<std::string, std::int64_t> named;
    int loopReplayed = 0, uncertain = 0;
    for (const auto& w : readLines(QDir(r2).filePath("wire.jsonl"))) {
        const std::string ev = w["event"].asString();
        const std::string key = w["request_key"].asString();
        if (ev == "dispatch") QVERIFY2(!started.count(key), ("resume started a request again: " + key).c_str());
        if (ev != "loop_replayed" && ev != "replayed" && ev != "uncertain_not_resent") continue;
        QVERIFY2(!key.empty(), (ev + " line without request_key").c_str());
        QCOMPARE(w["request_key"].asString(), w["key"].asString());
        named[key] = w["attempt"].asInt();
        loopReplayed += ev == "loop_replayed";
        uncertain += ev == "uncertain_not_resent";
    }
    QVERIFY(loopReplayed >= 1);
    QCOMPARE(uncertain, 1);
    for (const auto& [key, attempt] : started) {
        QVERIFY2(named.count(key), ("first-run request not named in the resume: " + key).c_str());
        QCOMPARE(named[key], attempt);
    }
    // 4. without a checkpoint there is no stable key to name
    const QString r3 = path("ids-3");
    code = run("fullsong", args(r3, false));
    QVERIFY2(code == 0 || code == 3, std::to_string(code).c_str());
    int lines = 0;
    for (const auto& w : readLines(QDir(r3).filePath("wire.jsonl"))) {
        ++lines;
        QVERIFY(!w.contains("request_key"));
    }
    QVERIFY(lines > 0);
}

// MG-1215 FR-013: a paid record never approves a CLI run, a subscription record never approves an API run.
void TestRealValidationCli::recordsOfOneBackendNeverApproveTheOther() {
    auto record = [&](const QString& name, bool subscription) {
        Json j = Json::object();
        j["schema"] = "mg.auth/1";
        j["authorization_id"] = subscription ? "auth-fake-subscription" : "auth-fake-paid";
        j["mode"] = subscription ? "subscription" : "paid";
        j["provider"] = subscription ? "claude-cli" : "claude";
        j["model"] = "claude-opus-5-5";
        j["share"] = subscription ? "none" : "engineering";
        j["cap_usd"] = subscription ? "0" : "2.00";
        Json commands = Json::array();
        for (const char* c : {"fullsong", "aisong"}) commands.push(Json(c));
        j["commands"] = commands;
        j["not_before_utc"] = "2026-12-01T00:00:00Z";
        j["not_after_utc"] = "2026-12-12T00:00:00Z";
        j["approved_by"] = "owner";
        j["approval_quote"] = "FAKE quote for a test";
        j["approved_utc"] = "2026-12-01T00:00:00Z";
        QFile f(path(name));
        if (f.open(QIODevice::WriteOnly)) f.write(QByteArray::fromStdString(j.dump()));
        return path(name);
    };
    const QString paid = record("auth-paid.json", false), subscription = record("auth-subscription.json", true);
    mgrv::testing::setAuthorizationClock(std::optional<std::int64_t>(1796428800000LL));  // 2026-12-05, inside both records
    const auto clockBack = qScopeGuard([] { mgrv::testing::setAuthorizationClock(std::nullopt); });
    const QStringList dry = {"--provider", "claude", "--mock", "yes", "--dry-run", "yes"};
    for (const char* cmd : {"fullsong", "aisong"}) {
        const QString a = path(QString("auth-a-%1").arg(cmd)), b = path(QString("auth-b-%1").arg(cmd)), ok = path(QString("auth-ok-%1").arg(cmd));
        QCOMPARE(run(cmd, dry + QStringList{"--backend", "cli", "--authorization", paid, "--out", a} + fakeSingle()), 3);
        QCOMPARE(run(cmd, dry + QStringList{"--authorization", subscription, "--out", b}), 3);
        for (const QString& out : {a, b}) {
            const Json r = readJson(QDir(out).filePath("authorization-refused.json"));
            QCOMPARE(r["code"].asString(), std::string("auth.mismatch"));
            QCOMPARE(r["field"].asString(), std::string("mode"));
            QVERIFY(!QFileInfo::exists(QDir(out).filePath("dry-run.json")));
        }
        // the subscription record is the right one for the CLI run
        QCOMPARE(run(cmd, dry + QStringList{"--backend", "cli", "--authorization", subscription, "--out", ok} + fakeSingle()), 0);
        const Json d = readJson(QDir(ok).filePath("dry-run.json"));
        QCOMPARE(d["authorization"]["verdict"].asString(), std::string("accepted"));
        QCOMPARE(d["authorization"]["authorization_id"].asString(), std::string("auth-fake-subscription"));
    }
}

// MG-1215 FR-013: --consent denied stops a CLI run before a program is started, as it stops an API run.
void TestRealValidationCli::deniedConsentStopsACliRun() {
    const QString record = path("denied-record.jsonl");
    qputenv("FAKE_CLAUDE_RECORD", record.toUtf8());
    const auto unset = qScopeGuard([] { qunsetenv("FAKE_CLAUDE_RECORD"); });
    for (const char* cmd : {"fullsong", "aisong"}) {
        const QString out = path(QString("denied-%1").arg(cmd));
        QCOMPARE(run(cmd, QStringList{"--provider", "claude", "--mock", "yes", "--backend", "cli", "--consent", "denied", "--out", out, "--work", out + "-work"} +
                              fakeSingle() + fakeLoop()),
                 3);
        QCOMPARE(readJson(QDir(out).filePath("authorization-refused.json"))["code"].asString(), std::string("consent.denied"));
        for (const char* f : {"wire.jsonl", "cli-cells.jsonl", "result.json", "cli-fake"}) QVERIFY2(!QFileInfo::exists(QDir(out).filePath(f)), f);
        QVERIFY(!QFileInfo::exists(record));
    }
}

// MG-1216 FR-005: what a CLI dry run prints: the backend, one line per cell and the run's worst estimate.
void TestRealValidationCli::theCliDryRunPrintsItsPlan() {
    for (const char* cmd : {"fullsong", "aisong"}) {
        const QString out = path(QString("print-%1").arg(cmd)), shown = out + ".txt";
        int code = -1;
        {
            const mgtest::PrintedText capture(shown.toStdString());
            code = run(cmd, QStringList{"--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--backend", "cli", "--out", out} + fakeSingle() + fakeLoop());
        }
        QCOMPARE(code, 0);
        const QByteArray text = readAll(shown);
        const Json d = readJson(QDir(out).filePath("dry-run.json"));
        QCOMPARE(text.count("backend: cli"), 1);
        QVERIFY(!d["cells"].asArray().empty());
        QCOMPARE(text.count("  cell "), static_cast<qsizetype>(d["cells"].asArray().size()));
        for (const auto& c : d["cells"].asArray()) QVERIFY2(text.contains(QByteArray::fromStdString(c["cell"].asString())), c["cell"].asString().c_str());
        QVERIFY(d["run_worst_usd"].asDouble() > 0);
        QVERIFY2(text.contains("run worst_estimate_usd " + QByteArray::number(d["run_worst_usd"].asDouble(), 'f', 6)), text.constData());
    }
}

// MG-1217 FR-003, FR-005, SC-001: a tool loop has its own check of the weekly usage stop, and the program that runs it is
// started with the output cap of --max-tokens.
void TestRealValidationCli::toolLoopsKeepTheUsageStopAndTheOutputCap() {
    const QString reading = path("loop-reading.json"), capLog = path("loop-caps.txt");
    qputenv("MG_FAKE_CLAUDE_CAP_LOG", capLog.toUtf8());
    const auto unset = qScopeGuard([] { qunsetenv("MG_FAKE_CLAUDE_CAP_LOG"); });
    const QStringList common = QStringList{"--provider", "claude", "--mock", "yes", "--backend", "cli", "--variant", "tool_use", "--windows",
                                           "first-window-per-track", "--repairs", "0", "--critique", "0", "--loop-turn-budget", "3", "--max-tokens", "2345",
                                           "--usage-file", reading, "--usage-start", "10"} +
                               fakeSingle() + fakeLoop();
    // the stop is reached before the first loop: none starts, and the stop is in the wire log
    writeReading(reading, 15);
    const QString stopped = path("loop-stopped");
    QVERIFY(run("fullsong", common + QStringList{"--out", stopped, "--work", stopped + "-work"}) != 0);
    QCOMPARE(readJson(QDir(stopped).filePath("result.json"))["cli"]["loops"].asInt(-1), std::int64_t(0));
    QVERIFY(!QFileInfo::exists(capLog));
    QVERIFY(!QFileInfo::exists(QDir(stopped).filePath("cli-usage.jsonl")));
    int stops = 0;
    for (const auto& w : readLines(QDir(stopped).filePath("wire.jsonl"))) {
        QVERIFY(w["event"].asString() != "dispatch");
        stops += w["event"].asString() == "usage_stop" && w["code"].asString() == "cli.usage_stop" && w["reason"].asString() == "delta";
    }
    QCOMPARE(stops, 1);
    // under the stop the same run starts its loops, each with the cap
    writeReading(reading, 12);
    const QString ran = path("loop-ran");
    const int code = run("fullsong", common + QStringList{"--out", ran, "--work", ran + "-work"});
    QVERIFY2(code == 0 || code == 3, std::to_string(code).c_str());
    const std::int64_t loops = readJson(QDir(ran).filePath("result.json"))["cli"]["loops"].asInt();
    QVERIFY(loops > 0);
    const QList<QByteArray> caps = readAll(capLog).trimmed().split('\n');
    QVERIFY(caps.size() >= loops);  // a loop at its turn limit may start the program once more for the last answer
    for (const QByteArray& c : caps) QCOMPARE(c.trimmed(), QByteArray("2345"));
    int loopRows = 0;
    for (const auto& c : readLines(QDir(ran).filePath("cli-cells.jsonl"))) {
        if (c["kind"].asString() != "loop") continue;
        ++loopRows;
        QCOMPARE(c["caps"]["output_cap_tokens"].asInt(), std::int64_t(2345));
    }
    QCOMPARE(static_cast<std::int64_t>(loopRows), loops);
}

// MG-1218 FR-004, FR-007: a saved loop answer that belongs to another request is not served and nothing is started for it;
// the checkpoint names its backend before its first loop.
void TestRealValidationCli::aSavedLoopOfAnotherRequestIsRefused() {
    const QString cp = path("diverged-cp.jsonl"), capLog = path("diverged-starts.txt");
    auto args = [&](const QString& out) {
        return QStringList{"--provider", "claude", "--mock", "yes", "--backend", "cli", "--variant", "tool_use", "--windows", "first-window-per-track",
                           "--repairs", "0", "--critique", "0", "--loop-turn-budget", "3", "--checkpoint", cp, "--out", out, "--work", out + "-work"} +
               fakeSingle() + fakeLoop();
    };
    const QString r1 = path("diverged-1");
    const int code = run("fullsong", args(r1));
    QVERIFY2(code == 0 || code == 3, std::to_string(code).c_str());
    const std::int64_t loops = readJson(QDir(r1).filePath("result.json"))["cli"]["loops"].asInt();
    QVERIFY(loops > 0);
    bool backendNamed = false;
    for (const auto& l : readLines(cp)) {
        if (l["event"].asString() == "checkpoint_backend") backendNamed = l["backend"].asString() == "cli";
        if (l["event"].asString() == "loop_dispatch") QVERIFY(backendNamed);
    }
    QVERIFY(backendNamed);
    // the first saved answer now belongs to another request
    QByteArray changed;
    bool planted = false;
    for (Json l : readLines(cp)) {
        if (!planted && l["event"].asString() == "loop_answer") {
            QVERIFY(!l["request_hash"].asString().empty());
            l["request_hash"] = "FAKE-other-request";
            planted = true;
        }
        changed += QByteArray::fromStdString(l.dump()) + "\n";
    }
    QVERIFY(planted);
    QFile f(cp);
    QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(changed) == changed.size());
    f.close();
    qputenv("MG_FAKE_CLAUDE_CAP_LOG", capLog.toUtf8());
    const auto unset = qScopeGuard([] { qunsetenv("MG_FAKE_CLAUDE_CAP_LOG"); });
    const QString r2 = path("diverged-2");
    run("fullsong", args(r2));
    const Json res = readJson(QDir(r2).filePath("result.json"));
    QCOMPARE(res["cli"]["loops"].asInt(-1), std::int64_t(0));
    QCOMPARE(res["cli"]["loops_refused"].asInt(), std::int64_t(1));
    QCOMPARE(res["cli"]["loops_uncertain"].asInt(-1), std::int64_t(0));
    QCOMPARE(res["cli"]["loops_replayed"].asInt(-1), loops - 1);
    QVERIFY(!QFileInfo::exists(capLog));  // no program was started
    bool refusedEvent = false;
    for (const auto& w : readLines(QDir(r2).filePath("wire.jsonl"))) refusedEvent = refusedEvent || w["event"].asString() == "replay_refused";
    QVERIFY(refusedEvent);
    bool named = false;  // the run's records give the reason
    for (QDirIterator it(r2, {"*.json", "*.jsonl"}, QDir::Files, QDirIterator::Subdirectories); it.hasNext() && !named;)
        named = readAll(it.next()).contains("real.replay_diverged");
    QVERIFY(named);
}

MG_QTEST_GUILESS_MAIN(test_real_validation_cli, TestRealValidationCli)
#include "test_real_validation_cli.moc"
