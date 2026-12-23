// MG-3774: see include/midigenesis/ai/live_call_guard.h.
#include "midigenesis/ai/live_call_guard.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstdio>
#include <fstream>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"

namespace mg::ai {

namespace {
std::string lower(std::string_view s) {
    std::string out(s);
    for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

std::optional<int> portNumber(std::string_view s) {
    while (!s.empty() && s.front() == ' ') s.remove_prefix(1);
    while (!s.empty() && s.back() == ' ') s.remove_suffix(1);
    int v = 0;
    const auto [end, ec] = std::from_chars(s.data(), s.data() + s.size(), v);
    if (s.empty() || ec != std::errc() || end != s.data() + s.size() || v < 1 || v > 65535) return std::nullopt;
    return v;
}
}  // namespace

std::string liveRouteName(LiveRoute route) {
    switch (route) {
        case LiveRoute::ClaudeCli: return "claude_cli";
        case LiveRoute::ClaudeApi: return "claude_api";
        case LiveRoute::CompatibleHttps: return "compatible_https";
        case LiveRoute::LocalHttp: return "local_http";
    }
    return "unknown";
}

bool noLiveCalls() {
    const auto v = platform::getEnv(kNoLiveCallsVariable);
    return v && *v == "1";
}

std::vector<int> plantedStandInPorts() {
    std::vector<int> ports;
    const auto v = platform::getEnv(kPlantedStandInPortsVariable);
    if (!v) return ports;
    std::string_view rest(*v);
    while (!rest.empty()) {
        const auto comma = rest.find(',');
        const std::string_view item = rest.substr(0, comma);
        if (const auto p = portNumber(item); p && std::find(ports.begin(), ports.end(), *p) == ports.end()) ports.push_back(*p);
        if (comma == std::string_view::npos) break;
        rest.remove_prefix(comma + 1);
    }
    return ports;
}

bool registerPlantedStandInPort(int port) {
    if (port < 1 || port > 65535) return false;
    std::vector<int> ports = plantedStandInPorts();
    if (std::find(ports.begin(), ports.end(), port) != ports.end()) return true;
    ports.push_back(port);
    std::string value;
    for (std::size_t i = 0; i < ports.size(); ++i) value += (i ? "," : "") + std::to_string(ports[i]);
    return platform::setEnv(kPlantedStandInPortsVariable, value);
}

bool isLoopbackHost(std::string_view host) {
    std::string h = lower(host);
    while (!h.empty() && h.back() == '.') h.pop_back();
    if (h == "localhost" || h == "::1" || h == "[::1]") return true;
    // An IPv4 literal 127.a.b.c.
    if (h.rfind("127.", 0) != 0) return false;
    int parts = 0;
    std::string_view rest(h);
    while (true) {
        const auto dot = rest.find('.');
        const std::string_view part = rest.substr(0, dot);
        int v = 0;
        const auto [end, ec] = std::from_chars(part.data(), part.data() + part.size(), v);
        if (part.empty() || ec != std::errc() || end != part.data() + part.size() || v < 0 || v > 255) return false;
        ++parts;
        if (dot == std::string_view::npos) break;
        rest.remove_prefix(dot + 1);
    }
    return parts == 4;
}

bool isPlantedHttpTarget(std::string_view host, int port) {
    if (!isLoopbackHost(host)) return false;
    const auto ports = plantedStandInPorts();
    return std::find(ports.begin(), ports.end(), port) != ports.end();
}

LiveRoute classifyHttpRoute(std::string_view host) {
    if (isLoopbackHost(host)) return LiveRoute::LocalHttp;
    std::string h = lower(host);
    while (!h.empty() && h.back() == '.') h.pop_back();
    if (h == "api.anthropic.com") return LiveRoute::ClaudeApi;
    return LiveRoute::CompatibleHttps;
}

std::string plantedStandInMarker() {
    std::string m = "MG-PLANTED-";
    m += "STAND-IN/1 (MG-3774 test runner, never a live model)";
    return m;
}

bool bytesCarryPlantedMarker(std::string_view bytes) { return bytes.find(plantedStandInMarker()) != std::string_view::npos; }

bool fileCarriesPlantedMarker(const std::string& utf8Path) {
    std::ifstream in(pathFromUtf8(utf8Path), std::ios::binary);
    if (!in) return false;
    const std::string marker = plantedStandInMarker();
    std::string window;
    std::string piece(std::size_t{1} << 20, '\0');
    while (in) {
        in.read(piece.data(), static_cast<std::streamsize>(piece.size()));
        const auto got = static_cast<std::size_t>(in.gcount());
        if (got == 0) break;
        window.append(piece.data(), got);
        if (bytesCarryPlantedMarker(window)) return true;
        window.erase(0, window.size() > marker.size() ? window.size() - (marker.size() - 1) : 0);
    }
    return false;
}

std::optional<Error> liveCallRefusal(LiveRoute route, std::string_view target, bool plantedStandIn) {
    if (plantedStandIn || !noLiveCalls()) return std::nullopt;
    const std::string reason =
        "MG_NO_LIVE_CALLS=1 is set: no live model call outside a consented run; nothing was started";
    const std::string line = std::string(kLiveRefusedCode) + " route=" + liveRouteName(route) + " target=" + std::string(target) +
                             ": " + reason + "\n";
    std::fputs(line.c_str(), stderr);
    std::fflush(stderr);
    return Error{kLiveRefusedCode, reason};
}

std::optional<Error> checkUsageReportArgs(const std::vector<std::string>& args) {
    std::size_t flags = 0, at = 0;
    for (std::size_t i = 0; i < args.size(); ++i)
        if (args[i] == "-p" || args[i] == "--print") {
            ++flags;
            at = i;
        }
    if (flags != 1 || at + 1 >= args.size() || args[at + 1] != "/usage")
        return Error{kUsageBadArgumentCode,
                     "the usage report is asked for only with the literal /usage argument; another prompt argument was found, so "
                     "nothing was started"};
    // MG-3908: nothing may follow /usage (with the old --setting-sources ... form Claude Code sent "/usage" to the model).
    if (at + 2 != args.size())
        return Error{kUsageBadArgumentCode,
                     "the usage report is asked for with exactly -p /usage; another argument follows /usage, so nothing was started"};
    return std::nullopt;
}

}  // namespace mg::ai
