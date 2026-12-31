// MG-1212: one tool loop as one CLI process through the bridge. A fake CLI (cli_bridge_fake_claude, mock) replays
// synthetic sessions (tests/fixtures/mg1212) against the real bridge and host; the same sessions run through the API loop
// with a scripted provider and the loop fields are compared. Never the real `claude`, never a provider request.
// Contract: specs/1212-mg-1212-cli-tool-loop-runner/contracts/cli-loop-record.md.
#include "mg_test_main.h"
#include <QDir>
#include <QFileInfo>
#include <QScopeGuard>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <algorithm>
#include <chrono>
#include <thread>
#include <QFile>
#include <QtTest>

#include "cli_tool_loop.h"
#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/ai/toolloop.h"

#include "midigenesis/ai/budget.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::clibridge;

namespace {
QString fixture(const char* name) { return QStringLiteral(MG_FIXTURE_DIR "/mg1212/") + QString::fromLatin1(name); }
Json script(const char* name) {
    QFile f(fixture(name));
    if (!f.open(QIODevice::ReadOnly)) return Json();
    return Json::parse(f.readAll().toStdString()).value();
}

ClientTool readTrack() {
    ClientTool t;
    t.definition.name = "read_track";
    t.definition.description = "Read a track.";
    t.definition.inputSchema = Json::parse(R"({"type":"object","properties":{"track":{"type":"string"}},"required":["track"],"additionalProperties":false})").value();
    t.handler = [](const Json& in) {
        const std::string tr = in["track"].asString();
        if (tr == "locked") return ToolOutcome{false, "refused: track 'locked' is locked"};
        return ToolOutcome{true, tr == "bass" ? "C2 E2 G2" : "kick snare"};
    };
    return t;
}
std::vector<ClientTool> cellTools() { return {readTrack()}; }
StructuredRequest startRequest() {
    StructuredRequest r;
    r.model = "claude-opus-5-5";
    r.system = "You are the arranger.";
    r.maxTokens = 100;
    r.turns = {{"user", "Arrange the bass."}};
    return r;
}

// Keeps every invocation and its stdout lines.
class RecordingInvoker : public CliInvoker {
public:
    CliRun run(const CliInvocation& inv, const std::function<void()>& pump) override {
        invocations.push_back(inv);
        CliRun r = inner.run(inv, pump);
        runs.push_back(r);
        return r;
    }
    ProcessCliInvoker inner;
    std::vector<CliInvocation> invocations;
    std::vector<CliRun> runs;
};

CliRunnerOptions runnerOptions(const char* scriptName) {
    CliRunnerOptions o;
    o.program = MG_QT_TESTS_EXE;
    o.programArgs = {"cli_bridge_fake_claude"};
    o.bridgeProgram = MG_QT_TESTS_EXE;
    o.bridgeArgs = {"cli_bridge_server"};
    o.wallClockMs = 120000;
    o.listsMaxTurns = o.listsResume = true;  // MG-4116: as if the help listed both; the tests below take them away
    o.extraEnv["MG_FAKE_CLAUDE_SCRIPT"] = fixture(scriptName).toStdString();
    o.extraEnv["ANTHROPIC_API_KEY"] = "planted-not-a-key";  // must never reach the child
    o.extraArgs = {"--bare"};                                // must never reach the child
    return o;
}

// MG-4433: a runner that is busy for 2.5 s after every look at the bridge, so a program that ends meanwhile has surely ended
// before the runner looks again (the order is forced, not left to load).
class SlowPumpInvoker : public CliInvoker {
public:
    CliRun run(const CliInvocation& inv, const std::function<void()>& pump) override {
        runs.push_back(inner.run(inv, [&pump] {
            pump();
            std::this_thread::sleep_for(std::chrono::milliseconds(2500));
        }));
        return runs.back();
    }
    ProcessCliInvoker inner;
    std::vector<CliRun> runs;
};

// A session script of the test's own, written into `dir` (synthetic).
std::string writeScript(const QTemporaryDir& dir, const char* name, const char* json) {
    const QString path = dir.filePath(QString::fromLatin1(name));
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return {};
    f.write(json);
    return path.toStdString();
}

// The same session through the API loop: one tool_use answer per scripted turn, then end_turn.
ToolLoopResult viaApi(const Json& s, const ToolLoopOptions& opts) {
    std::vector<StructuredResponse> resp;
    int n = 0;
    for (const auto& t : s["turns"].asArray()) {
        StructuredResponse r;
        r.ok = true;
        r.text = t["text"].asString();
        r.stopReason = StopReason::ToolUse;
        r.stopReasonRaw = "tool_use";
        for (const auto& c : t["calls"].asArray()) r.toolCalls.push_back({"toolu_" + std::to_string(++n), c["name"].asString(), c["input"]});
        resp.push_back(r);
    }
    StructuredResponse end;
    end.ok = true;
    end.text = s["final"].asString();
    end.stopReason = StopReason::EndTurn;
    end.stopReasonRaw = "end_turn";
    resp.push_back(end);
    ScriptedModelProvider provider("mock-api", claudeCapabilities(), resp);
    return runToolLoop(provider, startRequest(), cellTools(), opts);
}

void sameLoopFields(const ToolLoopResult& api, const ToolLoopResult& cli) {
    QCOMPARE(cli.ok, api.ok);
    QCOMPARE(cli.text, api.text);
    QCOMPARE(cli.iterations, api.iterations);
    QCOMPARE(cli.limitReached, api.limitReached);
    QCOMPARE(cli.toolCallsExecuted, api.toolCallsExecuted);
    QCOMPARE(cli.failure.code, api.failure.code);
    QCOMPARE(cli.log.size(), api.log.size());
    for (std::size_t i = 0; i < api.log.size(); ++i) {
        QCOMPARE(cli.log[i].tool, api.log[i].tool);
        QCOMPARE(cli.log[i].executed, api.log[i].executed);
        QCOMPARE(cli.log[i].isError, api.log[i].isError);
        QCOMPARE(cli.log[i].note, api.log[i].note);
    }
}
}  // namespace

class CliToolLoopTest : public QObject {
    Q_OBJECT
private slots:
    // US1 / SC-001, FR-002, FR-010: the three-turn session equals the API loop; isolation of the child.
    void threeTurnSessionMatchesApiLoop() {
        const Json s = script("three_turn.json");
        ToolLoopOptions opts;
        RecordingInvoker inv;
        const auto out = runCliToolLoop(startRequest(), cellTools(), opts, runnerOptions("three_turn.json"), inv);
        const auto api = viaApi(s, opts);
        QVERIFY2(out.result.ok, out.result.failure.message.c_str());
        sameLoopFields(api, out.result);
        QCOMPARE(out.record["backend"].asString(), std::string("cli"));
        QVERIFY(out.record["mock"].asBool(false));
        QCOMPARE(out.record["stop"].asString(), std::string("end_turn"));
        QVERIFY(out.record["census"]["pass"].asBool(false));
        QCOMPARE(out.record["session_id"].asString(), std::string("s-three"));
        QCOMPARE(out.record["cli_version"].asString(), std::string("fake-0"));
        // isolation: no --bare, no key variable, working folder outside the repository, system prompt hashed
        QCOMPARE(inv.invocations.size(), std::size_t{1});
        const auto& call = inv.invocations[0];
        QVERIFY(std::find(call.args.begin(), call.args.end(), "--bare") == call.args.end());
        for (const auto& [k, v] : call.env) QVERIFY2(k.rfind("ANTHROPIC_", 0) != 0, k.c_str());
        QVERIFY(!QDir::cleanPath(QString::fromStdString(call.workingDir)).startsWith(QDir::cleanPath(QStringLiteral(MG_FIXTURE_DIR "/../.."))));
        for (const auto& line : inv.runs[0].lines)
            if (line.find("\"subtype\":\"init\"") != std::string::npos) QVERIFY(line.find("\"env_key_variables\":[]") != std::string::npos);
        const std::string argv = out.record["argv"].dump();
        QVERIFY(argv.find("You are the arranger.") == std::string::npos);
        QVERIFY(argv.find("<sha256:") != std::string::npos);
        QVERIFY(argv.find("mcp__mgcell__read_track") != std::string::npos);
    }
    // US1 scenario 2: the locked track refuses as in process (handler-enforced; same event and result text).
    void lockedTrackRefusedThroughCli() {
        RecordingInvoker inv;
        const auto out = runCliToolLoop(startRequest(), cellTools(), {}, runnerOptions("three_turn.json"), inv);
        bool seen = false;
        for (const auto& e : out.result.log)
            if (e.note == "tool reported an error") seen = true;
        QVERIFY(seen);
        bool refusedText = false;
        for (const auto& t : out.result.transcript)
            for (const auto& r : t.toolResults)
                if (r.isError && r.content.find("is locked") != std::string::npos) refusedText = true;
        QVERIFY(refusedText);
    }
    // US2 / FR-004, SC-002: one budget, recorded on both sides; a mismatch is flagged.
    void loopBudgetRecordedAndMismatchFlagged() {
        ToolLoopOptions opts;
        opts.maxIterations = 6;
        RecordingInvoker inv;
        const auto out = runCliToolLoop(startRequest(), cellTools(), opts, runnerOptions("three_turn.json"), inv);
        const auto& args = inv.invocations.at(0).args;
        const auto it = std::find(args.begin(), args.end(), "--max-turns");
        QVERIFY(it != args.end() && *(it + 1) == "6");
        QCOMPARE(out.record["loop_turn_budget"].asInt(), std::int64_t{6});
        QCOMPARE(out.record["turns_counted_by"].asString(), std::string("cli"));
        const Json api = apiLoopRecord(opts);
        QCOMPARE(api["loop_turn_budget"].asInt(), std::int64_t{6});
        QCOMPARE(api["turns_counted_by"].asString(), std::string("api"));
        QVERIFY(loopBudgetPair(api, out.record)["comparable"].asBool(false));
        ToolLoopOptions two;
        two.maxIterations = 2;
        Json cli40 = out.record;
        cli40["loop_turn_budget"] = 40;
        const Json pair = loopBudgetPair(apiLoopRecord(two), cli40);
        QVERIFY(!pair["comparable"].asBool(true));
        QCOMPARE(pair["flag"].asString(), std::string("loop_turn_budget_mismatch"));
        QCOMPARE(loopTurnBudget(ToolLoopOptions{99}), 32);
    }
    // US3 scenario 1 / FR-007: limit reached like the API loop; with the option, one resumed final turn.
    void limitReachedThenFinalTurnByResume() {
        const Json s = script("long.json");
        ToolLoopOptions opts;
        opts.maxIterations = 3;
        RecordingInvoker inv;
        auto out = runCliToolLoop(startRequest(), cellTools(), opts, runnerOptions("long.json"), inv);
        sameLoopFields(viaApi(s, opts), out.result);
        QVERIFY(out.result.limitReached);
        QCOMPARE(out.result.failure.code, std::string("tool.loop_limit"));
        QCOMPARE(inv.invocations.size(), std::size_t{1});
        opts.finalTurnWithoutTools = true;
        RecordingInvoker inv2;
        out = runCliToolLoop(startRequest(), cellTools(), opts, runnerOptions("long.json"), inv2);
        QVERIFY(out.result.ok);
        QCOMPARE(out.result.text, std::string("{\"final\":true}"));
        QVERIFY(out.result.finalTurn == FinalTurn::Answered);
        QCOMPARE(out.record["final_turn"].asString(), std::string("resumed_without_tools"));
        QCOMPARE(inv2.invocations.size(), std::size_t{2});
        const auto& resumeArgs = inv2.invocations[1].args;
        QVERIFY(std::find(resumeArgs.begin(), resumeArgs.end(), "--resume") != resumeArgs.end());
        QVERIFY(std::find(resumeArgs.begin(), resumeArgs.end(), "--mcp-config") == resumeArgs.end());
    }
    // MG-4116: a program whose help does not confirm --max-turns never gets it. The budget still holds: the runner ends the
    // process after the last turn's tool results, and the loop reads the same as with the flag.
    void turnBudgetHoldsWithoutMaxTurns() {
        const Json s = script("long.json");
        for (const int budget : {1, 3}) {
            ToolLoopOptions opts;
            opts.maxIterations = budget;
            CliRunnerOptions ro = runnerOptions("long.json");
            ro.listsMaxTurns = false;
            RecordingInvoker inv;
            const auto out = runCliToolLoop(startRequest(), cellTools(), opts, ro, inv);
            QCOMPARE(inv.invocations.size(), std::size_t{1});
            const auto& args = inv.invocations[0].args;
            QVERIFY(std::find(args.begin(), args.end(), "--max-turns") == args.end());
            QVERIFY(inv.runs[0].endedByCaller);
            sameLoopFields(viaApi(s, opts), out.result);
            QCOMPARE(out.result.failure.code, std::string("tool.loop_limit"));
            QCOMPARE(out.record["stop"].asString(), std::string("limit_reached"));
            QCOMPARE(out.record["max_turns_control"].asString(), std::string("enforced_by_parent"));
        }
        // A session that ends within its budget is not cut short.
        CliRunnerOptions ro = runnerOptions("three_turn.json");
        ro.listsMaxTurns = false;
        RecordingInvoker inv;
        const auto whole = runCliToolLoop(startRequest(), cellTools(), {}, ro, inv);
        QVERIFY2(whole.result.ok, whole.result.failure.message.c_str());
        QVERIFY(!inv.runs[0].endedByCaller);
        sameLoopFields(viaApi(script("three_turn.json"), {}), whole.result);
        const auto passed = runCliToolLoop(startRequest(), cellTools(), {}, runnerOptions("three_turn.json"), inv);
        QCOMPARE(passed.record["max_turns_control"].asString(), std::string("passed"));
        QCOMPARE(passed.record["calls_held"].asInt(-1), std::int64_t{0});  // MG-4433: Claude Code keeps the limit, nothing is held
    }
    // MG-4433: the stand-in sends every tool call before the stream lines that come before it (MG_FAKE_CLAUDE_CALL_FIRST),
    // every time. The runner holds each call until the stream has shown it, so no tool runs past the limit, in any order.
    void turnLimitHoldsWhenTheCallComesFirst() {
        const Json s = script("long.json");
        for (const int budget : {1, 3}) {
            ToolLoopOptions opts;
            opts.maxIterations = budget;
            CliRunnerOptions ro = runnerOptions("long.json");
            ro.listsMaxTurns = false;
            ro.extraEnv["MG_FAKE_CLAUDE_CALL_FIRST"] = "3000";
            RecordingInvoker inv;
            const auto out = runCliToolLoop(startRequest(), cellTools(), opts, ro, inv);
            QVERIFY(inv.runs[0].endedByCaller);
            sameLoopFields(viaApi(s, opts), out.result);
            QCOMPARE(out.result.toolCallsExecuted, budget);
            QCOMPARE(out.result.failure.code, std::string("tool.loop_limit"));
            QVERIFY(!failedBeforeSending(out.result.failure));  // MG-3020
            QCOMPARE(out.record["stop"].asString(), std::string("limit_reached"));
            QCOMPARE(out.record["max_turns_control"].asString(), std::string("enforced_by_parent"));
            QVERIFY(out.record["calls_held"].asInt(0) > 0);  // the bad order really happened
        }
        // Within its budget (turn 2 has two calls): every call runs once, in order, and the session ends normally.
        CliRunnerOptions ro = runnerOptions("three_turn.json");
        ro.listsMaxTurns = false;
        ro.extraEnv["MG_FAKE_CLAUDE_CALL_FIRST"] = "3000";
        RecordingInvoker inv;
        const auto whole = runCliToolLoop(startRequest(), cellTools(), {}, ro, inv);
        QVERIFY2(whole.result.ok, whole.result.failure.message.c_str());
        QVERIFY(!inv.runs[0].endedByCaller);
        sameLoopFields(viaApi(script("three_turn.json"), {}), whole.result);
        QVERIFY(whole.record["calls_held"].asInt(0) > 0);
        // A refused tool waits for its line too, and stops the loop like the API loop.
        CliRunnerOptions ru = runnerOptions("unknown_tool.json");
        ru.listsMaxTurns = false;
        ru.extraEnv["MG_FAKE_CLAUDE_CALL_FIRST"] = "3000";
        RecordingInvoker invU;
        const auto refused = runCliToolLoop(startRequest(), cellTools(), {}, ru, invU);
        QCOMPARE(refused.result.failure.code, std::string("tool.unknown"));
        QCOMPARE(viaApi(script("unknown_tool.json"), {}).failure.code, std::string("tool.unknown"));
        QCOMPARE(refused.result.toolCallsExecuted, 0);
        QVERIFY(refused.record["calls_held"].asInt(0) > 0);
    }
    // MG-4433 (reader SS, fault 2): a tool use of Claude Code's own that never reaches the bridge (here a denied Bash) must
    // not let a later call through: with a budget of 2 the call of turn 3 arrives before the line that ends turn 2, and it
    // never runs. Only turn 2's call runs.
    void toolUseWithoutBridgeCallLetsNoLaterCallThrough() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const std::string path = writeScript(dir, "denied.json",
            R"({"session":"s-denied","turns":[{"calls":[{"name":"Bash","input":{"command":"dir"},"bridge":false}]},)"
            R"({"calls":[{"name":"read_track","input":{"track":"bass"}}]},{"calls":[{"name":"read_track","input":{"track":"drums"}}]}],"final":"{}"})");
        QVERIFY(!path.empty());
        ToolLoopOptions opts;
        opts.maxIterations = 2;
        CliRunnerOptions ro = runnerOptions("long.json");
        ro.extraEnv["MG_FAKE_CLAUDE_SCRIPT"] = path;
        ro.listsMaxTurns = false;
        ro.extraEnv["MG_FAKE_CLAUDE_CALL_FIRST"] = "3000";
        RecordingInvoker inv;
        const auto out = runCliToolLoop(startRequest(), cellTools(), opts, ro, inv);
        QVERIFY(inv.runs[0].endedByCaller);
        QCOMPARE(out.result.toolCallsExecuted, 1);
        QCOMPARE(out.record["stop"].asString(), std::string("limit_reached"));
        QVERIFY(out.record["calls_held"].asInt(0) > 0);
    }
    // MG-4433 (reader SS, fault 1): a held call never runs after the program has ended. The program writes the line that
    // shows its call and ends at once, while the call waits; the runner looks again only after it has surely ended.
    void heldCallNeverRunsAfterTheProgramEnded() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const std::string path = writeScript(dir, "gone.json",
            R"({"session":"s-gone","exit_after_call":true,"turns":[{"calls":[{"name":"read_track","input":{"track":"bass"}}]}],"final":"{}"})");
        QVERIFY(!path.empty());
        CliRunnerOptions ro = runnerOptions("long.json");
        ro.extraEnv["MG_FAKE_CLAUDE_SCRIPT"] = path;
        ro.listsMaxTurns = false;
        // Longer than the runner's pause of 2.5 s, so it looks at least once while the call waits and holds it.
        ro.extraEnv["MG_FAKE_CLAUDE_CALL_FIRST"] = "4000";
        SlowPumpInvoker inv;
        const auto out = runCliToolLoop(startRequest(), cellTools(), {}, ro, inv);
        QVERIFY(!inv.runs[0].endedByCaller);
        QCOMPARE(out.result.toolCallsExecuted, 0);
        QVERIFY(out.record["calls_held"].asInt(0) > 0);
    }
    // MG-4433 FR-004: a call that is still held when the run reaches its wall-clock limit never runs, and the record names the
    // limit. The stand-in keeps back the line that shows the call for longer than the limit.
    void heldCallNeverRunsAtTheWallClockLimit() {
        ToolLoopOptions opts;
        opts.maxIterations = 3;
        CliRunnerOptions ro = runnerOptions("long.json");
        ro.listsMaxTurns = false;
        ro.wallClockMs = 15000;                              // time for the start under load; the call waits past the end
        ro.extraEnv["MG_FAKE_CLAUDE_CALL_FIRST"] = "60000";
        RecordingInvoker inv;
        const auto out = runCliToolLoop(startRequest(), cellTools(), opts, ro, inv);
        QVERIFY(inv.runs[0].timedOut && !inv.runs[0].endedByCaller);
        QVERIFY(!out.result.ok);
        QCOMPARE(out.result.failure.code, std::string("cli.timeout"));
        QCOMPARE(out.record["stop"].asString(), std::string("timeout"));
        QCOMPARE(out.result.toolCallsExecuted, 0);
        QVERIFY(out.record["calls_held"].asInt(0) > 0);  // the call was there and waited
        QCOMPARE(inv.invocations.size(), std::size_t{1});  // nothing is started again
    }
    // MG-4116: the final turn needs --resume. Not confirmed: refused by name, nothing more starts. Confirmed: its line carries
    // the isolation flags, and --max-turns only when that is confirmed too.
    void finalTurnNeedsAConfirmedResume() {
        ToolLoopOptions opts;
        opts.maxIterations = 3;
        opts.finalTurnWithoutTools = true;
        CliRunnerOptions ro = runnerOptions("long.json");
        ro.listsMaxTurns = ro.listsResume = false;
        ro.extraArgs = {"--strict-mcp-config", "--bare"};
        RecordingInvoker inv;
        const auto refused = runCliToolLoop(startRequest(), cellTools(), opts, ro, inv);
        QVERIFY(!refused.result.ok);
        QCOMPARE(refused.result.failure.code, std::string("cli.flags_missing"));
        QVERIFY(!failedBeforeSending(refused.result.failure));  // MG-3020: the loop itself had run
        QVERIFY(refused.result.failure.message.find("--resume") != std::string::npos);
        QCOMPARE(refused.record["final_turn"].asString(), std::string("not_sent"));
        QCOMPARE(inv.invocations.size(), std::size_t{1});
        ro.listsResume = true;
        RecordingInvoker inv2;
        const auto answered = runCliToolLoop(startRequest(), cellTools(), opts, ro, inv2);
        QVERIFY2(answered.result.ok, answered.result.failure.message.c_str());
        QCOMPARE(inv2.invocations.size(), std::size_t{2});
        const auto& args = inv2.invocations[1].args;
        QVERIFY(std::find(args.begin(), args.end(), "--strict-mcp-config") != args.end());
        QVERIFY(std::find(args.begin(), args.end(), "--bare") == args.end());
        QVERIFY(std::find(args.begin(), args.end(), "--max-turns") == args.end());
    }
    // US3 scenario 2 / FR-005.
    void modelSwapRefused() {
        RecordingInvoker inv;
        const auto out = runCliToolLoop(startRequest(), cellTools(), {}, runnerOptions("swap.json"), inv);
        QVERIFY(!out.result.ok);
        QCOMPARE(out.result.failure.code, std::string("cli.model_swap"));
        QVERIFY(!failedBeforeSending(out.result.failure));  // MG-3020: the program had run
    }
    // US3 scenario 3 / FR-006, SC-003: no result event = uncertain; never restarted.
    void noResultIsUncertainNoRestart() {
        RecordingInvoker inv;
        const auto out = runCliToolLoop(startRequest(), cellTools(), {}, runnerOptions("no_result.json"), inv);
        QCOMPARE(out.result.failure.code, std::string("cli.uncertain"));
        QCOMPARE(inv.invocations.size(), std::size_t{1});
        QCOMPARE(out.record["stop"].asString(), std::string("uncertain"));
    }
    // US3 scenario 4 / FR-008: an unlisted tool is refused by the bridge and stops the loop like the API loop.
    void unknownToolStopsLoop() {
        const Json s = script("unknown_tool.json");
        RecordingInvoker inv;
        const auto out = runCliToolLoop(startRequest(), cellTools(), {}, runnerOptions("unknown_tool.json"), inv);
        QCOMPARE(out.result.failure.code, std::string("tool.unknown"));
        QCOMPARE(viaApi(s, {}).failure.code, std::string("tool.unknown"));
        QCOMPARE(out.result.toolCallsExecuted, 0);
    }
    // Edge cases: start failure (nothing retried) and a session-start tool outside the bridge (census fails).
    void startFailureAndExtraInitTool() {
        RecordingInvoker inv;
        CliRunnerOptions bad = runnerOptions("three_turn.json");
        bad.program = QDir::tempPath().toStdString() + "/no-such-cli-program-mg1212.exe";
        bad.programArgs.clear();
        auto out = runCliToolLoop(startRequest(), cellTools(), {}, bad, inv);
        QCOMPARE(out.result.failure.code, std::string("cli.start_failed"));
        QCOMPARE(inv.invocations.size(), std::size_t{1});
        RecordingInvoker inv2;
        out = runCliToolLoop(startRequest(), cellTools(), {}, runnerOptions("extra_tool.json"), inv2);
        QVERIFY(!out.record["census"]["pass"].asBool(true));
        QCOMPARE(out.record["census"]["cli_unexpected"].asArray()[0].asString(), std::string("Bash"));
    }
    // MG-3774: with MG_NO_LIVE_CALLS=1 (CTest sets it) a program without the planted marker is refused before it starts;
    // the planted file would only write a file if it ever ran.
    void liveCallRefusedWithoutThePlantedMarker() {
        QVERIFY(noLiveCalls());
        QTemporaryDir tmp;
#ifdef _WIN32
        const QString program = tmp.filePath("claude-planted.cmd");
        const QByteArray body = "@echo started> \"%~dp0started.txt\"\r\n";
#else
        const QString program = tmp.filePath("claude-planted");
        const QByteArray body = "#!/bin/sh\necho started > \"$(dirname \"$0\")/started.txt\"\n";
#endif
        QFile f(program);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(body);
        (void)f.setPermissions(f.permissions() | QFileDevice::ExeOwner | QFileDevice::ExeUser);
        f.close();
        RecordingInvoker inv;
        CliRunnerOptions planted = runnerOptions("three_turn.json");
        planted.program = program.toStdString();
        planted.programArgs.clear();
        const auto out = runCliToolLoop(startRequest(), cellTools(), {}, planted, inv);
        QCOMPARE(out.result.failure.code, std::string("provider.live_refused"));
        QVERIFY(out.result.failure.kind == FailureKind::PolicyRefused);
        QVERIFY(!inv.runs.empty() && !inv.runs[0].started);
        QVERIFY(!QFileInfo::exists(tmp.filePath("started.txt")));
        // The planted fake (the test runner carries the marker) still runs: runnerOptions uses it everywhere above.
    }
    // MG-4742: a run by hand without the variable refuses the same program. The file here is no program at all, so it could
    // not start even if the check were gone; the planted fake still runs.
    void onlyStandInsStartWithoutTheVariable() {
        QTemporaryDir tmp;
        const QString program = tmp.filePath("claude-planted.exe");
        QFile f(program);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("not a program");
        f.close();
        CliRunnerOptions planted = runnerOptions("three_turn.json");
        planted.program = program.toStdString();
        planted.programArgs.clear();
        const auto restore = qScopeGuard([] { qputenv("MG_NO_LIVE_CALLS", "1"); });
        qunsetenv("MG_NO_LIVE_CALLS");
        ProcessCliInvoker byHand;
        const auto refused = runCliToolLoop(startRequest(), cellTools(), {}, planted, byHand);
        QCOMPARE(refused.result.failure.code, std::string("provider.live_refused"));
        QVERIFY(refused.result.failure.message.find("stand-in") != std::string::npos);
        const auto fake = runCliToolLoop(startRequest(), cellTools(), {}, runnerOptions("three_turn.json"), byHand);
        QVERIFY2(fake.result.ok, fake.result.failure.message.c_str());
        // Where a real program was asked for (mg_real_run without --mock yes) the rule lets it go on to the start ...
        ProcessCliInvoker consented(CliPrograms::RealAllowed);
        QCOMPARE(runCliToolLoop(startRequest(), cellTools(), {}, planted, consented).result.failure.code, std::string("cli.start_failed"));
        // ... and the variable still stops it.
        qputenv("MG_NO_LIVE_CALLS", "1");
        QCOMPARE(runCliToolLoop(startRequest(), cellTools(), {}, planted, consented).result.failure.code, std::string("provider.live_refused"));
    }
    // MG-4742: a folder with the program's name in the working folder must not hide an unmarked program of that name in PATH.
    // The program is a copy of a harmless system tool that prints the computer's name or nothing.
    void aFolderWithTheProgramsNameHidesNothing() {
        QTemporaryDir work, bin;
#ifdef _WIN32
        const QString tool = qEnvironmentVariable("SystemRoot") + "/System32/hostname.exe", suffix = ".exe";
#else
        const QString tool = QStandardPaths::findExecutable("true"), suffix;
#endif
        QVERIFY(QFile::copy(tool, bin.filePath("mg4742probe" + suffix)));
        QVERIFY(QDir(work.path()).mkdir("mg4742probe"));
        const QByteArray path = qgetenv("PATH");
        const QString folder = QDir::currentPath();
        const auto restore = qScopeGuard([&] {
            qputenv("PATH", path);
            QDir::setCurrent(folder);
            qputenv("MG_NO_LIVE_CALLS", "1");
        });
        qputenv("PATH", QDir::toNativeSeparators(bin.path()).toLocal8Bit() + QDir::listSeparator().toLatin1() + path);
        QVERIFY(QDir::setCurrent(work.path()));
        CliInvocation inv;
        inv.program = "mg4742probe";
        inv.workingDir = work.path().toStdString();
        inv.env = allowListedEnvironment();
        inv.wallClockMs = 20000;
        for (const bool guard : {true, false}) {
            if (guard) qputenv("MG_NO_LIVE_CALLS", "1");
            else qunsetenv("MG_NO_LIVE_CALLS");
            const CliRun run = ProcessCliInvoker().run(inv, {});
            QVERIFY2(!run.started, guard ? "started with the variable at 1" : "started without the variable");
            QCOMPARE(run.refusal, std::string("provider.live_refused"));
        }
        // Only the folder, no such program: nothing starts and nothing is refused.
        inv.program = "mg4742absent";
        QVERIFY(QDir(work.path()).mkdir("mg4742absent"));
        const CliRun none = ProcessCliInvoker().run(inv, {});
        QVERIFY(!none.started && none.refusal.empty());
    }
    // FR-001: the orch::ToolLoopRunner seam; the provider is never called.
    // MG-4369: the tool loop's environment gets the number of Claude Code's own repeats from the same function as every other
    // route, not from a copy of a list: 0 also when the caller's variables say 5.
    void toolLoopEnvironmentAsksForNoRepeats() {
        const auto env = allowListedEnvironment({{"CLAUDE_CODE_MAX_RETRIES", "5"}});
        QVERIFY(env.count("CLAUDE_CODE_MAX_RETRIES") == 1);
        QCOMPARE(QString::fromStdString(env.at("CLAUDE_CODE_MAX_RETRIES")), QString("0"));
        QVERIFY(allowListedEnvironment().count("CLAUDE_CODE_MAX_RETRIES") == 1);
    }
    // MG-4369 T041: the loop counts Claude Code's own repeat lines into its record, by error and status; none gives 0
    void toolLoopCountsRepeats() {
        RecordingInvoker inv;
        const auto out = runCliToolLoop(startRequest(), cellTools(), {}, runnerOptions("repeats.json"), inv);
        QVERIFY2(out.result.ok, out.result.failure.message.c_str());
        const Json& r = out.record["repeats"];
        QCOMPARE(r["count"].asInt(-1), std::int64_t{2});
        QCOMPARE(r["lines"].asArray().size(), std::size_t{2});
        QCOMPARE(r["lines"].asArray()[0]["error"].asString(), std::string("unknown"));
        QVERIFY(r["lines"].asArray()[0]["status"].isNull());
        QCOMPARE(r["lines"].asArray()[1]["error"].asString(), std::string("rate_limit"));
        QCOMPARE(r["lines"].asArray()[1]["status"].asInt(), std::int64_t{429});
        QCOMPARE(r["limit_requested"].asInt(-1), std::int64_t{0});
        RecordingInvoker inv2;
        QCOMPARE(runCliToolLoop(startRequest(), cellTools(), {}, runnerOptions("three_turn.json"), inv2).record["repeats"]["count"].asInt(-1),
                 std::int64_t{0});
    }
    void runnerSeamAdapter() {
        auto inv = std::make_shared<RecordingInvoker>();
        Json seen;
        auto runner = makeCliToolLoopRunner(runnerOptions("three_turn.json"), inv, [&](const Json& r) { seen = r; });
        ScriptedModelProvider unused("never-called", claudeCapabilities(), {});
        const auto r = runner("arranger", unused, startRequest(), cellTools(), {});
        QVERIFY(r.ok);
        QCOMPARE(unused.calls(), 0);
        QCOMPARE(seen["backend"].asString(), std::string("cli"));
    }
};

MG_QTEST_GUILESS_MAIN(test_cli_tool_loop, CliToolLoopTest)
#include "test_cli_tool_loop.moc"
