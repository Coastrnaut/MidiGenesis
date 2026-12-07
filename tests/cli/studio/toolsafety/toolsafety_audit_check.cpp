// MG-692 (R6-113): tool contract audit checks.
//   r6_toolsafety_audit_check core                                core.r6_tool_contract_audit
//   r6_toolsafety_audit_check census <golden> [--write]           governance.r6_role_subset_census
//   r6_toolsafety_audit_check cli <midigenesis_ws> <golden>       cli.r6_toolsafety_audit
// Prints "r6_toolsafety_audit_check: OK <mode>" on success. Offline; reads compiled-in tables (and the golden file).
#include "mg_test_main.h"

#include <cstdio>
#ifndef _WIN32
#include <sys/wait.h>
#endif
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/mcp/tool_registry.h"
#include "studio_core.h"
#include "studio_toolsafety.h"

namespace fs = std::filesystem;
using mg::Json;
namespace st = mg::studio;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                    \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            ++g_failures;                                                                     \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                     \
    } while (0)

const char* kUpdate = "mg_core_tests r6_toolsafety_audit_check census tests/cli/studio/toolsafety/census.golden.json --write";

std::string censusText(const Json& c) { return c.dump(1) + "\n"; }

std::string readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    std::string s = ss.str(), o;
    for (char ch : s)
        if (ch != '\r') o += ch;  // checkouts may turn LF into CRLF
    return o;
}

Json audit(const st::ToolAuditInput& in) { return st::runToolAudit(in); }

bool hasFinding(const Json& c, const std::string& code, const std::string& tool, const std::string& role) {
    for (const auto& f : c["findings"].asArray())
        if (f["code"].asString() == code && (tool.empty() || f["tool"].asString() == tool) && (role.empty() || f["role"].asString() == role))
            return true;
    return false;
}

Json schema(const char* text) { return Json::parse(text).value(); }

st::ToolView planted(const std::string& name, const char* s) {
    st::ToolView v;
    v.name = name;
    v.source = "registry";
    v.hosts = {"midigenesis_mcp"};
    v.sideEffect = "read_only";
    v.capabilities = {"score.read"};
    v.inputSchema = schema(s);
    v.description = "planted test-only tool";
    return v;
}

int modeCore() {
    mg::mcp::ToolRegistry storage;
    const st::ToolAuditInput shipped = st::shippedAuditInput(storage);
    const Json c = audit(shipped);
    EXPECT(c["format"].asString() == "mg.toolsafety.census" && c["version"].asInt() == 1, "format and version");
    EXPECT(c["pass"].asBool(), "shipped tables pass: " + c["findings"].dump());
    EXPECT(c["findings"].size() == 0, "0 findings on the shipped tables");
    EXPECT(c["roles"].size() == 20, "20 roles");
    for (const auto& r : c["roles"].asArray()) {
        EXPECT(r["strict_count"].asInt() <= 20, "role strict count <= 20: " + r["role"].asString());
        for (const auto& cls : r["classes"].asArray())
            EXPECT(cls.asString() == "read" || cls.asString() == "analyze" || cls.asString() == "propose", "role class " + cls.asString());
    }
    // Every tool of both hosts and every song tool listed exactly once.
    const auto plain = mg::mcp::builtinRegistry();
    auto ws = mg::mcp::builtinRegistry();
    mg::mcp::registerSongWorkspaceTools(ws);
    auto merge = ws;
    mg::mcp::registerSongMergeTools(merge);
    std::set<std::string> seen, plainRows, wsRows, mergeRows;
    for (const auto& t : c["tools"].asArray()) {
        const std::string key = t["name"].asString() + "|" + t["source"].asString();
        EXPECT(seen.insert(key).second, "one row per tool: " + key);
        for (const auto& h : t["hosts"].asArray()) {
            if (h.asString() == "midigenesis_mcp") plainRows.insert(t["name"].asString());
            if (h.asString() == "midigenesis_ws_mcp") wsRows.insert(t["name"].asString());
        }
        if (t["grant"].asString() == "merge") mergeRows.insert(t["name"].asString());
        EXPECT(t["mutating"].asBool() == (t["class"].asString() == "project_mutation"), "mutating iff project_mutation");
        if (t["mutating"].asBool() || t["class"].asString() == "export") EXPECT(t["roles"].size() == 0, "no role offered " + key);
    }
    EXPECT(plainRows.size() == plain.size(), "every midigenesis_mcp tool listed");
    EXPECT(wsRows.size() == merge.size(), "every midigenesis_ws_mcp tool listed (merge grant included)");
    EXPECT(mergeRows.size() == merge.size() - ws.size() && !mergeRows.empty(), "merge-grant tools marked");
    EXPECT(c["counts"]["song_tools"].asInt() > 0, "song tools listed");
    EXPECT(censusText(c) == censusText(audit(shipped)), "deterministic");

    // US3: planted schema defects.
    {
        st::ToolAuditInput in = shipped;
        in.tools.push_back(planted("zz.open", R"({"type": "object", "additionalProperties": false, "properties": {
            "o": {"type": "object", "properties": {"k": {"type": "integer", "minimum": 0, "maximum": 1}}}}})"));
        in.tools.push_back(planted("zz.unbounded", R"({"type": "object", "additionalProperties": false, "properties": {"s": {"type": "string"}}})"));
        in.tools.push_back(planted("zz.required", R"({"type": "object", "additionalProperties": false, "required": ["x"], "properties": {}})"));
        const Json bad = audit(in);
        EXPECT(!bad["pass"].asBool(), "planted schemas fail");
        EXPECT(hasFinding(bad, "tool.open_schema", "zz.open", ""), "open nested object named");
        bool pathOk = false;
        for (const auto& f : bad["findings"].asArray())
            if (f["tool"].asString() == "zz.open" && f["path"].asString() == "/properties/o") pathOk = true;
        EXPECT(pathOk, "open object path /properties/o");
        EXPECT(hasFinding(bad, "tool.unbounded", "zz.unbounded", ""), "unbounded string named");
        EXPECT(hasFinding(bad, "tool.required_missing", "zz.required", ""), "missing required named");
        const mg::Error e = st::auditFailure(bad);
        EXPECT(e.code == "studio.toolsafety.audit_failed", "failure code");
        EXPECT(st::exitCodeFor(e.code) == 5, "audit failure exits 5");
        EXPECT(e.message.rfind(std::to_string(bad["findings"].size()) + " finding(s):", 0) == 0, "failure message starts with the count");
    }
    // US2: planted role defects.
    {
        st::ToolAuditInput in = shipped;
        std::string target;
        for (auto& set : in.roles) {
            if (set.tools.empty()) continue;
            target = set.role;
            mg::orch::RoleToolEntry e;
            e.tool = "song.merge";
            e.cls = mg::orch::ToolClass::Propose;
            set.tools.push_back(e);
            mg::orch::RoleToolEntry u;
            u.tool = "nosuch.tool";
            u.cls = mg::orch::ToolClass::Read;
            set.tools.push_back(u);
            break;
        }
        const Json bad = audit(in);
        EXPECT(!target.empty(), "a provider role exists");
        EXPECT(hasFinding(bad, "role.mutating", "song.merge", target), "mutating entry named with role " + target);
        EXPECT(hasFinding(bad, "role.unknown_tool", "nosuch.tool", target), "unknown tool named");
    }
    {
        st::ToolAuditInput in = shipped;
        std::string target;
        for (auto& set : in.roles) {
            if (set.tools.empty()) continue;
            target = set.role;
            auto base = set.tools.front();
            base.availability = mg::orch::ToolAvailability::Both;  // counts in both bindings
            for (int i = 0; i < 21; ++i) set.tools.push_back(base);
            break;
        }
        const Json bad = audit(in);
        EXPECT(hasFinding(bad, "role.too_many_strict", "", target), "21 tools named with role " + target);
    }
    if (g_failures) return 1;
    std::printf("r6_toolsafety_audit_check: OK core\n");
    return 0;
}

int compareGolden(const std::string& actual, const fs::path& golden) {
    const std::string want = readFile(golden);
    if (want == actual) return 0;
    std::istringstream a(actual), w(want);
    std::string la, lw;
    int line = 0;
    for (;;) {
        ++line;
        const bool ga = static_cast<bool>(std::getline(a, la)), gw = static_cast<bool>(std::getline(w, lw));
        if (!ga && !gw) break;
        if (!ga || !gw || la != lw) {
            std::printf("FAIL census differs from %s at line %d\n  golden: %s\n  built:  %s\nupdate: %s\n", golden.string().c_str(), line,
                        gw ? lw.c_str() : "(end)", ga ? la.c_str() : "(end)", kUpdate);
            return 1;
        }
    }
    return 1;
}

int modeCensus(const fs::path& golden, bool write) {
    mg::mcp::ToolRegistry storage;
    const std::string text = censusText(audit(st::shippedAuditInput(storage)));
    if (write) {
        std::ofstream f(golden, std::ios::binary);
        f << text;
        std::printf("written %s\n", golden.string().c_str());
    }
    if (compareGolden(text, golden)) return 1;
    std::printf("r6_toolsafety_audit_check: OK census\n");
    return 0;
}

std::string quoteArg(const std::string& s) { return "\"" + s + "\""; }

int modeCli(const std::string& ws, const fs::path& golden) {
    const std::string cmd = "\"" + quoteArg(ws) + " studio toolsafety audit --json 2>NUL\"";
#ifdef _WIN32
    FILE* p = _popen(cmd.c_str(), "rb");
#else
    FILE* p = popen((quoteArg(ws) + " studio toolsafety audit --json 2>/dev/null").c_str(), "r");
#endif
    if (!p) {
        std::printf("FAIL cannot start %s\n", ws.c_str());
        return 1;
    }
    std::string out;
    char buf[8192];
    std::size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, p)) > 0) out.append(buf, n);
#ifdef _WIN32
    const int code = _pclose(p);
#else
    const int waitStatus = pclose(p);  // POSIX wait status: decode the exit code
    const int code = WIFEXITED(waitStatus) ? WEXITSTATUS(waitStatus) : -1;
#endif
    EXPECT(code == 0, "exit 0, got " + std::to_string(code));
    auto env = Json::parse(out);
    EXPECT(env.ok(), "envelope parses");
    if (!env.ok()) return 1;
    EXPECT(env.value()["schema"].asString() == "mg.studio.cli/1" && env.value()["ok"].asBool(), "envelope ok");
    EXPECT(env.value()["command"].asString() == "toolsafety audit", "command name");
    if (g_failures) return 1;
    if (compareGolden(censusText(env.value()["result"]), golden)) return 1;
    std::printf("r6_toolsafety_audit_check: OK cli\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_toolsafety_audit_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "core") return modeCore();
    if (mode == "census" && argc > 2) return modeCensus(argv[2], argc > 3 && std::string(argv[3]) == "--write");
    if (mode == "cli" && argc > 3) return modeCli(argv[2], argv[3]);
    std::printf("usage: r6_toolsafety_audit_check core | census <golden> [--write] | cli <midigenesis_ws> <golden>\n");
    return 2;
}
