#pragma once
// MG-3774: no live model call outside a consented run. The Qt-free rule every live route applies before it starts a
// process or opens a connection (specs/3774-mg-3774-no-live-call-guard/contracts/live-call-guard.md):
//   - the switch MG_NO_LIVE_CALLS is on only at exactly "1" (CTest sets it for every test);
//   - with the switch on, a route refuses with provider.live_refused unless its target is a planted stand-in: a
//     program file carrying the planted marker (compiled only into the test runners), or a loopback target whose port
//     is listed in MG_PLANTED_STAND_IN_PORTS (test mock servers register their own port);
//   - each refusal writes one line to standard error (route, target, reason; never prompt text, keys or environment).
// The usage reader's argument rule (the item after -p is exactly /usage, -p once) lives here too.
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"

namespace mg::ai {

inline constexpr const char* kNoLiveCallsVariable = "MG_NO_LIVE_CALLS";
inline constexpr const char* kPlantedStandInPortsVariable = "MG_PLANTED_STAND_IN_PORTS";
inline constexpr const char* kLiveRefusedCode = "provider.live_refused";
inline constexpr const char* kUsageBadArgumentCode = "cli.usage.bad_argument";

enum class LiveRoute { ClaudeCli, ClaudeApi, CompatibleHttps, LocalHttp };
// "claude_cli", "claude_api", "compatible_https", "local_http".
std::string liveRouteName(LiveRoute route);

// True when MG_NO_LIVE_CALLS is exactly "1" in this process's environment, read at each call.
bool noLiveCalls();

// The ports listed in MG_PLANTED_STAND_IN_PORTS (comma-separated decimal 1..65535; other items ignored).
std::vector<int> plantedStandInPorts();
// Appends `port` to MG_PLANTED_STAND_IN_PORTS (no duplicates), so this process and children started afterwards treat
// a loopback target on it as a planted stand-in. Tests only. False when the port is out of range or the write fails.
bool registerPlantedStandInPort(int port);

// "localhost", an IPv4 literal in 127.0.0.0/8, or "::1" / "[::1]" (case-insensitive, a trailing dot ignored).
bool isLoopbackHost(std::string_view host);
// A loopback host whose port is a registered planted stand-in.
bool isPlantedHttpTarget(std::string_view host, int port);
// Loopback -> LocalHttp; api.anthropic.com -> ClaudeApi; anything else -> CompatibleHttps.
LiveRoute classifyHttpRoute(std::string_view host);

// The marker a planted stand-in program file carries. Built at run time, so a product binary never holds it whole.
std::string plantedStandInMarker();
// True when `bytes` contain the marker.
bool bytesCarryPlantedMarker(std::string_view bytes);
// True when the file at `utf8Path` contains the marker (read in 1 MiB pieces; false when it cannot be read).
bool fileCarriesPlantedMarker(const std::string& utf8Path);

// With the switch on and `plantedStandIn` false: the refusal (code provider.live_refused), after writing its one
// stderr line. Otherwise nullopt (the route may go on).
std::optional<Error> liveCallRefusal(LiveRoute route, std::string_view target, bool plantedStandIn);

// MG-3774 AC-3: the usage reader's full argument list (prefix arguments included) must hold "-p" exactly once, followed
// by exactly "/usage". Otherwise cli.usage.bad_argument; nothing may start.
std::optional<Error> checkUsageReportArgs(const std::vector<std::string>& args);

}  // namespace mg::ai
