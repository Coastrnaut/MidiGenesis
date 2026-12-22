// MG-2367 (extends MG-198) Qt-free check, backlog.r8_094.ac01: `midigenesis_mcp --print-config` ends with a four-step
// connection readiness section (install, register, restart, handshake). The install step is "action needed" exactly when the
// executable lies in a build tree (the MG-198 rule) and "ready" otherwise; register and restart are "to do by you"; the
// handshake is always "not observed", because the generator never talks to a host. The MG-198 text above the section and the
// refusals are unchanged. Planted faults: the MG-198 output without the section, and an install step marked ready for a
// build-tree path, must both be rejected by the oracle. Pure text: no file, no process, no network.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/mcp/host_config.h"
#include "midigenesis/mcp/tool_registry.h"

namespace {
namespace mcp = mg::mcp;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

const char* kHeading =
    "// Connection readiness (4 steps; this generator cannot see the host, so the handshake is never marked ready):\n";
const char* kNames[4] = {"install a copy outside the build tree", "register with the host", "restart or reload the host",
                         "confirm the handshake"};

std::string lineAt(const std::string& text, std::size_t pos) {
    const std::size_t end = text.find('\n', pos);
    return text.substr(pos, end == std::string::npos ? std::string::npos : end - pos);
}

// Oracle: the section is the strict suffix of the text, right after the MG-198 tool list, and its states follow the rules.
bool readinessOk(const std::string& text, bool buildTree, std::string* why) {
    const std::size_t h = text.rfind(kHeading);
    if (h == std::string::npos) return *why = "no readiness heading", false;
    if (text.rfind("// Tools that run under the default grants", h) == std::string::npos)
        return *why = "section is not after the MG-198 tool list", false;
    std::size_t pos = h + std::string(kHeading).size();
    for (int i = 0; i < 4; ++i) {
        if (pos >= text.size()) return *why = "fewer than 4 steps", false;
        const std::string line = lineAt(text, pos);
        const std::string prefix = "// " + std::to_string(i + 1) + ". " + kNames[i] + " [";
        if (line.rfind(prefix, 0) != 0) return *why = "step " + std::to_string(i + 1) + " out of order: " + line, false;
        const std::size_t close = line.find("]: ", prefix.size());
        if (close == std::string::npos || close + 3 >= line.size()) return *why = "step without state or action", false;
        const std::string state = line.substr(prefix.size(), close - prefix.size());
        const char* want = i == 0 ? (buildTree ? "action needed" : "ready") : i == 3 ? "not observed" : "to do by you";
        if (state != want) return *why = "step " + std::to_string(i + 1) + " state '" + state + "', want '" + want + "'", false;
        if (i == 0 && buildTree && line.find("docs/mcp/README.md") == std::string::npos)
            return *why = "install step does not point to the guide", false;
        pos += line.size() + 1;
    }
    if (pos != text.size()) return *why = "text continues after the 4 steps", false;
    return true;
}

}  // namespace

MG_TEST_MAIN(mg2367_readiness_check) {
    const auto reg = mcp::builtinRegistry();
    const std::vector<std::string> buildPaths = {"C:\\w\\build\\Release\\midigenesis_mcp.exe", "D:\\x\\out\\midigenesis_mcp.exe",
                                                 "C:\\s\\cmake-build-release\\midigenesis_mcp.exe"};
    const std::vector<std::string> installed = {"E:\\Apps\\MidiGenesis\\mcp\\midigenesis_mcp.exe",
                                                "C:\\Users\\you\\AppData\\Local\\MidiGenesis\\mcp\\midigenesis_mcp.exe"};
    const mcp::HostKind hosts[] = {mcp::HostKind::ClaudeCode, mcp::HostKind::McpJson, mcp::HostKind::ClaudeDesktop,
                                   mcp::HostKind::All};
    int outputs = 0;
    std::string lastBuildTreeText;
    for (int group = 0; group < 2; ++group) {
        for (const auto& exe : group == 0 ? buildPaths : installed) {
            const bool bt = mcp::looksLikeBuildTree(exe);
            check(bt == (group == 0), "build-tree rule for " + exe);
            for (const auto host : hosts) {
                mcp::HostConfigRequest r;
                r.host = host;
                r.exe = exe;
                r.roots = {"D:\\Music\\Midi Genesis"};
                const auto out = mcp::renderHostConfig(r, reg);
                check(out.ok(), "accepted request renders for " + exe);
                if (!out.ok()) continue;
                const std::string& t = out.value().text;
                ++outputs;
                std::string why;
                check(readinessOk(t, bt, &why), "readiness for " + exe + ": " + why);
                // The section is exactly renderReadiness(connectionReadiness(r)) appended after one blank line.
                const std::string section = mcp::renderReadiness(mcp::connectionReadiness(r));
                check(t.size() > section.size() + 1 && t.compare(t.size() - section.size(), section.size(), section) == 0 &&
                          t[t.size() - section.size() - 1] == '\n',
                      "section is the strict suffix");
                // Host actions: Claude Desktop alone never names the Claude Code command (MG-198 unit rule).
                if (host == mcp::HostKind::ClaudeDesktop)
                    check(t.find("claude mcp add") == std::string::npos && section.find("Claude Desktop") != std::string::npos,
                          "desktop-only readiness names Desktop, not claude mcp add");
                if (host == mcp::HostKind::ClaudeCode || host == mcp::HostKind::McpJson)
                    check(section.find("claude mcp list") != std::string::npos, "Claude Code readiness names claude mcp list");
                if (host == mcp::HostKind::All)
                    check(section.find("claude mcp list") != std::string::npos && section.find("Claude Desktop") != std::string::npos,
                          "all names both hosts");
                for (unsigned char c : t) check(c < 0x80, "ASCII only");
                check(section.find("[ready]: ") == std::string::npos || !bt, "no ready install step in a build tree");
                check(section.find("confirm the handshake [ready]") == std::string::npos, "handshake never ready");
                if (bt) lastBuildTreeText = t;
            }
        }
    }
    check(outputs == 20, "20 outputs (5 paths x 4 hosts)");

    // Refusals are unchanged: an error and no text.
    mcp::HostConfigRequest bad;
    bad.exe = "relative\\midigenesis_mcp.exe";
    const auto refused = mcp::renderHostConfig(bad, reg);
    check(!refused.ok() && refused.error().code == "mcp.hostconfig.relative_path", "relative executable still refused");

    // Planted fault (a): MG-198 behaviour, the output without the readiness section.
    std::string why;
    const std::size_t cut = lastBuildTreeText.rfind(kHeading);
    const std::string mg198 = cut == std::string::npos ? lastBuildTreeText : lastBuildTreeText.substr(0, cut - 1);
    const bool caughtA = !readinessOk(mg198, true, &why);
    check(caughtA, "planted MG-198 output is rejected");
    std::printf("planted fault (MG-198 output without readiness): %s\n", caughtA ? "caught" : "MISSED");
    // Planted fault (b): the install step ignores the build-tree path.
    std::string plantedB = lastBuildTreeText;
    const std::size_t s = plantedB.find("build tree [action needed]");
    if (s != std::string::npos) plantedB.replace(s, std::string("build tree [action needed]").size(), "build tree [ready]");
    const bool caughtB = s != std::string::npos && !readinessOk(plantedB, true, &why);
    check(caughtB, "planted ready install step is rejected");
    std::printf("planted fault (install step ready in a build tree): %s\n", caughtB ? "caught" : "MISSED");

    if (failures) return 1;
    std::printf("mg2367_readiness_check: OK\n");
    return 0;
}
