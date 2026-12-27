#pragma once
// MG-1212: run one tool loop as one Claude Code CLI process with the tool bridge (MG-1210) served by the bridge host
// (MG-1211), and turn the CLI's stream-json events into the same ai::ToolLoopResult the API loop gives, plus a cell
// record (contract specs/1212-mg-1212-cli-tool-loop-runner/contracts/cli-loop-record.md) with the loop turn budget
// (research C1), the tool census (MG-1213) and the divergences. The CLI process is started through the CliInvoker seam:
// ProcessCliInvoker here is an interim invoker, and readCliStream an interim stream reader, until group A's MG-1206/1207
// land (recorded divergence). Never passes --bare; the child environment is allow-listed; no credential file is read.
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "bridge_protocol.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/orchestration/role_tool_session.h"

namespace mg::clibridge {

inline constexpr int kCliWallClockMsDefault = 900000;

struct CliInvocation {
    std::string program;
    std::vector<std::string> args;
    std::string workingDir;
    std::map<std::string, std::string> env;  // the whole child environment (allow-listed)
    std::string stdinText;
    int wallClockMs = kCliWallClockMsDefault;
    // MG-4116: asked after each output line; true ends the process there (our own child only) and drops what came after it.
    std::function<bool(const std::string& line)> endAfterLine;
};
struct CliRun {
    bool started = false;
    bool timedOut = false;
    bool endedByCaller = false;      // MG-4116: endAfterLine ended it
    int exitCode = -1;
    std::vector<std::string> lines;  // stdout, one stream-json event per line
    std::string refusal;             // MG-3774: provider.live_refused when the guard refused the start (nothing started)
};
class CliInvoker {
public:
    virtual ~CliInvoker() = default;
    // Runs the process to its end; `pump` is called often while it runs (the bridge host is served from it).
    virtual CliRun run(const CliInvocation& inv, const std::function<void()>& pump) = 0;
};
// MG-4742: which program ProcessCliInvoker may start. A real one only where the caller asks for it by name: the consented
// runs of `mg_real_run ... --backend cli --cli-program FILE` without `--mock yes` (tests/tools/real_validation.cpp).
enum class CliPrograms { StandInsOnly, RealAllowed };
// Interim QProcess invoker: wall-clock limit, kills only its own child. A program without the planted marker is refused
// with provider.live_refused unless RealAllowed was given and MG_NO_LIVE_CALLS is not 1.
class ProcessCliInvoker : public CliInvoker {
public:
    explicit ProcessCliInvoker(CliPrograms allowed = CliPrograms::StandInsOnly) : allowed_(allowed) {}
    CliRun run(const CliInvocation& inv, const std::function<void()>& pump) override;

private:
    CliPrograms allowed_;
};

struct CliRunnerOptions {
    std::string program;                   // the CLI (tests: mg_qt_tests)
    std::vector<std::string> programArgs;  // leading arguments (tests: cli_bridge_fake_claude)
    std::string bridgeProgram;             // the bridge (mg_real_run in MG-1215; tests: mg_qt_tests)
    std::vector<std::string> bridgeArgs;   // leading arguments (tool-bridge / cli_bridge_server)
    std::string model = "claude-opus-5-5";
    bool mock = true;
    int wallClockMs = kCliWallClockMsDefault;
    // MG-4116: the optional flags that the program's --help lists. A flag that is not confirmed is never passed: without
    // --max-turns the runner itself ends the process after the budget's last turn; without --resume there is no final turn.
    bool listsMaxTurns = false;
    bool listsResume = false;
    std::vector<std::string> extraArgs;            // isolation flags (MG-1215, research v2), recorded
    std::map<std::string, std::string> extraEnv;   // test-only additions; key variables are never accepted
};

struct CliLoopOutcome {
    ai::ToolLoopResult result;
    Json record;
};

// The loop turn budget of a cell: clamp(maxIterations, 1, 32), the same on both backends.
int loopTurnBudget(const ai::ToolLoopOptions& opts);
// The allow-listed child environment built from the current process environment plus `extra` (key variables dropped).
std::map<std::string, std::string> allowListedEnvironment(const std::map<std::string, std::string>& extra = {});

CliLoopOutcome runCliToolLoop(const ai::StructuredRequest& req, const std::vector<ai::ClientTool>& tools, const ai::ToolLoopOptions& opts,
                              const CliRunnerOptions& ro, CliInvoker& invoker);

// API side of the budget fields and the pair check (research C1).
Json apiLoopRecord(const ai::ToolLoopOptions& opts);
Json loopBudgetPair(const Json& apiRecord, const Json& cliRecord);

// The orch::ToolLoopRunner seam (role sessions); `onRecord` receives each loop's cell record.
orch::ToolLoopRunner makeCliToolLoopRunner(CliRunnerOptions ro, std::shared_ptr<CliInvoker> invoker,
                                           std::function<void(const Json&)> onRecord = {});

}  // namespace mg::clibridge
