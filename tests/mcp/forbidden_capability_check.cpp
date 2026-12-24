// MG-2961 (additions to MG-183): the MCP registry never holds a shell, process, file, network or code tool.
//   forbidden_capability_check code     every code-execution word is refused as a name segment (forbidden_name) and
//                                       as a capability segment (forbidden_capability), the registry stays empty;
//                                       legal musical names stay legal; the title and description size limits hold.
//   forbidden_capability_check shipped  the four shipped registries (built-in midigenesis_mcp, song workspace
//                                       midigenesis_ws_mcp, the same with --grant-merge, the in-app registry) hold no
//                                       forbidden or code tool, no approve/lock/unlock tool, song.merge and song.promote
//                                       only under the grant; every role set has at most 20 read/analyze/propose tools.
//   forbidden_capability_check planted  the scan of `shipped` catches a planted score.eval and a planted song.approve
//                                       in tool lists built without registration.
// Offline, in process; no provider, no network, no person.
#include "mg_test_main.h"

#include <cstdio>
#include <exception>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/orchestration/role_tools.h"

using namespace mg;

namespace {

int fail(const std::string& why) {
    std::printf("forbidden_capability_check: FAIL %s\n", why.c_str());
    return 1;
}

const char* const kCodeWords[] = {"eval", "script", "scripts", "code", "python", "lua", "javascript", "js",
                                  "powershell", "pwsh", "bash", "sh", "interpreter", "repl", "wasm"};

mcp::ToolSpec makeSpec(std::string name, std::vector<std::string> caps) {
    mcp::ToolSpec s;
    s.name = std::move(name);
    s.title = "Echo a bar";
    s.description = "Test tool that echoes a bar number.";
    s.version = 1;
    s.inputSchema = Json::parse(R"J({"type":"object","additionalProperties":false,"required":["bar"],
        "properties":{"bar":{"type":"integer","minimum":1,"maximum":999}}})J").value();
    s.outputSchema = Json::parse(R"J({"type":"object","required":["bar"],"properties":{"bar":{"type":"integer"}}})J").value();
    s.capabilities = std::move(caps);
    s.sideEffect = mcp::SideEffect::ReadOnly;
    s.handler = [](const Json& args, mcp::ToolContext&) { return mcp::ToolOutcome{args, false, {}}; };
    return s;
}

std::string refusal(mcp::ToolSpec spec, std::size_t& sizeAfter) {
    mcp::ToolRegistry r;
    const auto st = r.add(std::move(spec));
    sizeAfter = r.size();
    return st.ok() ? std::string("ok") : st.error().code;
}

int modeCode() {
    int names = 0, caps = 0;
    for (const char* w : kCodeWords) {
        std::size_t n = 99;
        const std::string a = refusal(makeSpec(std::string("song.") + w, {"score.read"}), n);
        if (a != "mcp.registry.forbidden_name" || n != 0) return fail(std::string("name song.") + w + " gave " + a);
        ++names;
        const std::string b = refusal(makeSpec("test.echo_bar", {std::string(w) + ".read"}), n);
        if (b != "mcp.registry.forbidden_capability" || n != 0) return fail(std::string("capability ") + w + ".read gave " + b);
        ++caps;
    }
    // Mixed case and other separators are the same segment.
    for (const char* t : {"Run_Script", "py-EVAL", "x/Bash"})
        if (!mcp::containsCodeExecutionToken(t)) return fail(std::string("segment not found in ") + t);
    int legal = 0;
    for (const char* t : {"mgl.compile_candidate", "generator.run", "harmony.key"}) {
        if (mcp::containsCodeExecutionToken(t) || mcp::containsForbiddenToken(t)) return fail(std::string("legal name refused: ") + t);
        ++legal;
    }
    int size = 0;
    std::size_t n = 99;
    mcp::ToolSpec longTitle = makeSpec("test.echo_bar", {"score.read"});
    longTitle.title = std::string(81, 'a');
    if (refusal(std::move(longTitle), n) != "mcp.registry.bad_text" || n != 0) return fail("81-byte title not refused");
    ++size;
    mcp::ToolSpec longText = makeSpec("test.echo_bar", {"score.read"});
    longText.description = std::string(1025, 'a');
    if (refusal(std::move(longText), n) != "mcp.registry.bad_text" || n != 0) return fail("1025-byte description not refused");
    ++size;
    {  // the refusal names the tool and its length: without that nobody finds the text that stops every server and window
        mcp::ToolSpec named = makeSpec("test.echo_bar", {"score.read"});
        named.description = std::string(1025, 'a');
        mcp::ToolRegistry r;
        const auto st = r.add(std::move(named));
        const std::string said = st.ok() ? std::string() : st.error().message;
        if (said.find("'test.echo_bar'") == std::string::npos || said.find("1025") == std::string::npos) return fail("a too long text without its tool: " + said);
    }
    if (refusal(makeSpec("test.echo_bar", {"score.read"}), n) != "ok" || n != 1) return fail("the base tool is refused");
    std::printf("forbidden_capability_check: OK code (%d names, %d capabilities refused, %d legal names kept, size limits %d/2)\n",
                names, caps, legal, size);
    return 0;
}

struct ToolView {
    std::string name;
    std::vector<std::string> caps;
};

std::vector<ToolView> viewsOf(const mcp::ToolRegistry& r) {
    std::vector<ToolView> out;
    for (const auto* t : r.tools()) out.push_back({t->name, t->capabilities});
    return out;
}

std::vector<std::string> segments(const std::string& text) {
    std::vector<std::string> out;
    std::string seg;
    for (char c : text + ".") {
        if (c == '.' || c == '_' || c == '-' || c == '/' || c == ' ') {
            if (!seg.empty()) out.push_back(seg);
            seg.clear();
        } else {
            seg += static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
        }
    }
    return out;
}

// One finding per offending tool: "<label>:<tool> <reason>".
std::vector<std::string> scan(const std::string& label, const std::vector<ToolView>& tools, bool mergeGranted) {
    std::vector<std::string> f;
    for (const auto& t : tools) {
        std::string why;
        if (mcp::containsForbiddenToken(t.name) || mcp::containsCodeExecutionToken(t.name)) why = "forbidden name";
        for (const auto& c : t.caps)
            if (why.empty() && (mcp::containsForbiddenToken(c) || mcp::containsCodeExecutionToken(c))) why = "forbidden capability " + c;
        for (const auto& s : segments(t.name))
            if (why.empty() && (s == "approve" || s == "lock" || s == "unlock")) why = "approve/lock tool";
        if (why.empty() && !mergeGranted && (t.name == "song.merge" || t.name == "song.promote")) why = "merge tool without grant";
        if (!why.empty()) f.push_back(label + ":" + t.name + " " + why);
    }
    return f;
}

int modeShipped() {
    const mcp::ToolRegistry plain = mcp::builtinRegistry();
    mcp::ToolRegistry ws = mcp::builtinRegistry();
    mcp::registerSongWorkspaceTools(ws);
    mcp::ToolRegistry merge = ws;
    mcp::registerSongMergeTools(merge);
    const mcp::ToolRegistry inApp = mcp::inAppRegistry();
    std::vector<std::string> findings;
    std::size_t tools = 0;
    const struct {
        const char* label;
        const mcp::ToolRegistry* r;
        bool grant;
    } regs[] = {{"midigenesis_mcp", &plain, false}, {"midigenesis_ws_mcp", &ws, false},
                {"midigenesis_ws_mcp --grant-merge", &merge, true}, {"in_app", &inApp, false}};
    for (const auto& g : regs) {
        const auto f = scan(g.label, viewsOf(*g.r), g.grant);
        findings.insert(findings.end(), f.begin(), f.end());
        tools += g.r->size();
    }
    if (!findings.empty()) return fail(findings.front() + " (" + std::to_string(findings.size()) + " findings)");
    if (!merge.find("song.merge") || !merge.find("song.promote")) return fail("the grant registry lacks song.merge or song.promote");
    if (ws.find("song.merge") || ws.find("song.promote") || plain.find("song.merge") || inApp.find("song.merge"))
        return fail("a merge tool exists without the grant");
    std::size_t roles = 0;
    for (const auto& set : orch::roleToolSets()) {
        if (set.tools.size() > 20) return fail("role " + set.role + " has " + std::to_string(set.tools.size()) + " tools");
        for (const auto& e : set.tools) {
            if (e.cls != orch::ToolClass::Read && e.cls != orch::ToolClass::Analyze && e.cls != orch::ToolClass::Propose)
                return fail("role " + set.role + " tool " + e.tool + " is not read/analyze/propose");
            if (mcp::containsForbiddenToken(e.tool) || mcp::containsCodeExecutionToken(e.tool))
                return fail("role " + set.role + " tool " + e.tool + " has a forbidden name");
        }
        ++roles;
    }
    std::printf("forbidden_capability_check: OK shipped (4 registries, %zu tools, 0 findings, merge tools only under the grant, "
                "%zu roles <= 20)\n", tools, roles);
    return 0;
}

int modePlanted() {
    int caught = 0;
    // Built by hand, not through ToolRegistry::add, so the scan is proven on its own.
    if (scan("planted", {{"score.summary", {"score.read"}}, {"score.eval", {"score.read"}}}, false).size() == 1) ++caught;
    if (scan("planted", {{"song.read", {"score.read"}}, {"song.approve", {"project.mutate"}}}, true).size() == 1) ++caught;
    if (caught != 2) return fail("planted faults caught " + std::to_string(caught) + "/2");
    std::printf("forbidden_capability_check: OK planted (2/2 caught)\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(forbidden_capability_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "code") return modeCode();
    if (mode == "shipped") {
        try {
            return modeShipped();
        } catch (const std::exception& e) {  // a tool that the registry refuses, for example for a description over 1,024 bytes
            return fail(std::string("a shipped registry can't be built: ") + e.what());
        }
    }
    if (mode == "planted") return modePlanted();
    return fail("usage: forbidden_capability_check code|shipped|planted");
}
