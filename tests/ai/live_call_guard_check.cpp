// MG-3774: the Qt-free live-call guard rule (switch, planted stand-ins, refusal, usage-argument rule). Planted values
// only; nothing here starts a process or opens a connection.
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/core/platform.h"

using namespace mg;
using namespace mg::ai;

namespace {
int g_fail = 0;
#define EXPECT(cond)                                                    \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++g_fail;                                                   \
        }                                                               \
    } while (0)

void switchCase() {
    // CTest sets the switch for every test (FR-007).
    EXPECT(noLiveCalls());
    platform::setEnv(kNoLiveCallsVariable, "0");
    EXPECT(!noLiveCalls());
    EXPECT(!liveCallRefusal(LiveRoute::ClaudeCli, "claude.exe", false));  // off: never refused
    platform::setEnv(kNoLiveCallsVariable, "true");
    EXPECT(!noLiveCalls());
    platform::unsetEnv(kNoLiveCallsVariable);
    EXPECT(!noLiveCalls());
    platform::setEnv(kNoLiveCallsVariable, "1");
    EXPECT(noLiveCalls());
    const auto r = liveCallRefusal(LiveRoute::ClaudeApi, "api.anthropic.com:443", false);
    EXPECT(r && r->code == "provider.live_refused" && r->message.find("nothing was started") != std::string::npos);
    EXPECT(!liveCallRefusal(LiveRoute::LocalHttp, "127.0.0.1:5000", true));  // a planted stand-in goes on
}

void portsCase() {
    platform::setEnv(kPlantedStandInPortsVariable, "x, 8080,70000,,8080, 0,42");
    const auto ports = plantedStandInPorts();
    EXPECT(ports.size() == 2 && ports[0] == 8080 && ports[1] == 42);
    EXPECT(registerPlantedStandInPort(5001) && registerPlantedStandInPort(5001));
    EXPECT(!registerPlantedStandInPort(0) && !registerPlantedStandInPort(65536));
    EXPECT(plantedStandInPorts().size() == 3);
    EXPECT(isPlantedHttpTarget("127.0.0.1", 5001) && isPlantedHttpTarget("localhost", 8080) && isPlantedHttpTarget("::1", 42));
    EXPECT(!isPlantedHttpTarget("127.0.0.1", 1234));        // LM Studio's port is not planted
    EXPECT(!isPlantedHttpTarget("api.example.com", 5001));  // only loopback hosts
    platform::unsetEnv(kPlantedStandInPortsVariable);
    EXPECT(plantedStandInPorts().empty() && !isPlantedHttpTarget("127.0.0.1", 5001));
}

void hostsCase() {
    EXPECT(isLoopbackHost("localhost") && isLoopbackHost("LOCALHOST.") && isLoopbackHost("127.0.0.1") && isLoopbackHost("127.1.2.3"));
    EXPECT(isLoopbackHost("::1") && isLoopbackHost("[::1]"));
    EXPECT(!isLoopbackHost("127.0.0") && !isLoopbackHost("127.0.0.256") && !isLoopbackHost("127.example.com"));
    EXPECT(!isLoopbackHost("10.0.0.1") && !isLoopbackHost("localhost.example.com") && !isLoopbackHost(""));
    EXPECT(classifyHttpRoute("127.0.0.1") == LiveRoute::LocalHttp && classifyHttpRoute("Api.Anthropic.com") == LiveRoute::ClaudeApi);
    EXPECT(classifyHttpRoute("llm.example.org") == LiveRoute::CompatibleHttps);
    EXPECT(liveRouteName(LiveRoute::ClaudeCli) == "claude_cli" && liveRouteName(LiveRoute::CompatibleHttps) == "compatible_https");
}

void markerCase() {
    const std::string m = plantedStandInMarker();
    EXPECT(m.rfind("MG-PLANTED-STAND-IN/1", 0) == 0);
    EXPECT(bytesCarryPlantedMarker(std::string("\x00\x01 header ", 10) + m + " tail"));
    EXPECT(!bytesCarryPlantedMarker("MG-PLANTED-STAND-IN/0 something else"));
    EXPECT(!bytesCarryPlantedMarker(""));
}

void usageArgsCase() {
    const std::vector<std::string> normal = {"-p", "/usage"};
    EXPECT(!checkUsageReportArgs(normal));
    // MG-3908: the old form (isolation flags after /usage) made Claude Code send "/usage" to the model; it is refused.
    const auto old = checkUsageReportArgs({"-p", "/usage", "--setting-sources", "project,local", "--tools", ""});
    EXPECT(old && old->code == "cli.usage.bad_argument");
    EXPECT(!checkUsageReportArgs({"fake_claude_cli", "-p", "/usage"}));
    // The incident: Git Bash turned /usage into a path before Claude Code saw it.
    const auto path = checkUsageReportArgs({"-p", "C:/Program Files/Git/usage"});
    EXPECT(path && path->code == "cli.usage.bad_argument");
    EXPECT(checkUsageReportArgs({"-p", "/usage", "-p", "C:/Program Files/Git/usage"}));  // -p twice
    EXPECT(checkUsageReportArgs({"/usage"}));                                           // no -p
    EXPECT(checkUsageReportArgs({"-p"}));                                               // nothing after -p
    EXPECT(checkUsageReportArgs({"-p", "/usage "}));                                    // not the exact literal
    EXPECT(checkUsageReportArgs({"--print", "hello", "-p", "/usage"}));                 // --print is -p
}
}  // namespace

MG_TEST_MAIN_ARGS(live_call_guard_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "all";
    if (which == "refusal-line") {  // FR-004: the one stderr line, read by test_claude_cli_live_guard
        platform::setEnv(kNoLiveCallsVariable, "1");
        return liveCallRefusal(LiveRoute::ClaudeApi, "api.anthropic.com:443", false) ? 0 : 1;
    }
    if (which != "all") {
        std::printf("usage: live_call_guard_check all|refusal-line\n");
        return 2;
    }
    switchCase();
    portsCase();
    hostsCase();
    markerCase();
    usageArgsCase();
    if (g_fail) return 1;
    std::printf("live_call_guard_check: OK (all)\n");
    return 0;
}
