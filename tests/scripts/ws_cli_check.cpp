// MG-332 workspace.ws_cli_process, converted to C++ by MG-967 (Round 7 HA; was ws_cli_check.py).
// Process test: the real midigenesis_ws executable against a real second session. Checks: create/info/export through
// the real program on a non-ASCII path; while workspace_lock_holder holds the project, info reports "in use" and exits
// 0, a write command exits 7 and stores nothing; after release the write succeeds; a no-op commit is refused; the
// legacy Qt-free CLI reads the exported .mgproj (`midigenesis analyze`) and prints its version. With WS_MCP_EXE, the
// workspace-enabled MCP host lists the song tools (no approval tool), answers song.info, refuses song.propose without
// the launch grant, accepts it with the grant and releases the lock on exit. Every child is stopped on every exit
// path (the lock holder by its Session destructor). Prints "ws_cli_check: OK" on success; "FAIL ..." lines otherwise.
// Usage: mg_core_tests ws_cli_check WS_EXE LOCK_HOLDER_EXE [--program NAME] LEGACY_CLI_EXE WORK_DIR [WS_MCP_EXE]
// Assertion map: specs/967-mg-967-convert-workspace-oracles/evidence/ws_cli_check.assertion-map.md
#include "json_canon.h"
#include "mg_test_main.h"
#include "subprocess.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

std::vector<std::string> g_fails;

void check(bool cond, const std::string& id, const std::string& what) {
    if (!cond) {
        g_fails.push_back(id + " " + what);
        std::printf("FAIL %s\n", what.c_str());
        std::fflush(stdout);
    }
}

struct Out {
    int code = -1;
    std::string out;
    std::string err;
};

Out run(const std::string& exe, std::vector<std::string> args, const std::string& stdinText = std::string()) {
    mgh::RunSpec spec;
    spec.program = exe;
    spec.args = std::move(args);
    spec.stdinText = stdinText;
    spec.timeoutSeconds = 120;
    const auto r = mgh::run(spec);
    return {r.exitCode, r.out, r.err};
}

// UTF-8 text <-> filesystem path (std::string paths would use the ANSI code page on Windows).
fs::path u8path(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }
std::string u8text(const fs::path& p) {
    const std::u8string u = p.u8string();
    return std::string(u.begin(), u.end());
}

std::optional<mgh::JsonValue> json(const std::string& text) {
    try {
        return mgh::parseJson(text);
    } catch (const mgh::JsonError&) {
        return std::nullopt;
    }
}

// Member path lookup; nullptr when any step is missing.
const mgh::JsonValue* at(const std::optional<mgh::JsonValue>& v, std::initializer_list<const char*> path) {
    if (!v) {
        return nullptr;
    }
    const mgh::JsonValue* cur = &*v;
    for (const char* key : path) {
        cur = cur->find(key);
        if (!cur) {
            return nullptr;
        }
    }
    return cur;
}

bool isTrue(const mgh::JsonValue* v) { return v && v->kind == mgh::JsonValue::Kind::Bool && v->boolean; }
bool isFalse(const mgh::JsonValue* v) { return v && v->kind == mgh::JsonValue::Kind::Bool && !v->boolean; }
bool isString(const mgh::JsonValue* v, const std::string& s) {
    return v && v->kind == mgh::JsonValue::Kind::String && v->text == s;
}

std::string jsonQuoted(const std::string& s) {
    std::string out = "\"";
    for (const char c : s) {
        if (c == '"' || c == '\\') {
            out.push_back('\\');
        }
        out.push_back(c);
    }
    return out + "\"";
}

// A workspace command request (mg.workspace.command/1); params is JSON object text.
std::string command(const std::string& name, const std::string& params) {
    return "{\"schema\": \"mg.workspace.command/1\", \"command\": " + jsonQuoted(name) + ", \"params\": " + params + "}";
}

std::string tail(const std::string& s, std::size_t n) { return s.size() > n ? s.substr(s.size() - n) : s; }

// One MCP stdio conversation: all messages on stdin, then EOF; replies by id.
struct McpResult {
    int code = -1;
    std::string err;
    std::vector<std::pair<std::string, mgh::JsonValue>> replies;  // id text -> message
    const mgh::JsonValue* reply(const std::string& id) const {
        for (const auto& [k, v] : replies) {
            if (k == id) {
                return &v;
            }
        }
        return nullptr;
    }
};

McpResult mcpSession(const std::string& exe, const std::string& ws, std::vector<std::string> extra,
                     const std::vector<std::string>& messages) {
    mgh::RunSpec spec;
    spec.program = exe;
    spec.args = {"--workspace", ws};
    spec.args.insert(spec.args.end(), extra.begin(), extra.end());
    for (const auto& m : messages) {
        spec.stdinText += m + "\n";
    }
    spec.timeoutSeconds = 60;
    const auto r = mgh::run(spec);
    McpResult res;
    res.code = r.exitCode;
    res.err = r.err;
    std::size_t start = 0;
    while (start < r.out.size()) {
        std::size_t nl = r.out.find('\n', start);
        if (nl == std::string::npos) {
            nl = r.out.size();
        }
        std::string line = r.out.substr(start, nl - start);
        start = nl + 1;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (auto msg = json(line)) {
            if (const auto* id = msg->find("id")) {
                res.replies.push_back({mgh::canonical(*id), *msg});
            }
        }
    }
    return res;
}

std::string dump(const mgh::JsonValue* v, std::size_t n) { return v ? mgh::canonical(*v).substr(0, n) : "{}"; }

}  // namespace

MG_TEST_MAIN_ARGS(ws_cli_check, int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    std::vector<std::string> holderProgram;
    const auto pit = std::find(args.begin(), args.end(), "--program");
    if (pit != args.end() && pit + 1 != args.end()) {
        holderProgram.push_back(*(pit + 1));
        args.erase(pit, pit + 2);
    }
    if (args.size() < 4) {
        std::printf("usage: ws_cli_check WS_EXE LOCK_HOLDER_EXE [--program NAME] LEGACY_CLI_EXE WORK_DIR [WS_MCP_EXE]\n");
        return 2;
    }
    const std::string wsExe = args[0], holderExe = args[1], legacyExe = args[2];
    const fs::path work = args[3];
    const std::string mcpExe = args.size() > 4 ? args[4] : std::string();
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);

    // Non-ASCII paths through the real program (wide command line converted to UTF-8).
    const fs::path uni = work / u8path("Lied \xC3\xBC.mgworkspace");
    auto r = run(wsExe, {"create", u8text(uni), "--title", "Unicode song", "--json"});
    check(r.code == 0 && fs::exists(uni / "workspace.lock"), "WSCLI-001",
          "create on a non-ASCII path: exit " + std::to_string(r.code) + " " + r.err);
    r = run(wsExe, {"info", u8text(uni), "--json"});
    check(r.code == 0 && isString(at(json(r.out), {"workspace", "title"}), "Unicode song"), "WSCLI-002",
          "info on a non-ASCII path");
    const fs::path uexp = work / u8path("Export \xC3\xA9.mid");
    r = run(wsExe, {"export", u8text(uni), "--out", u8text(uexp)});
    check(r.code == 0 && fs::is_regular_file(uexp), "WSCLI-003",
          "export to a non-ASCII path: exit " + std::to_string(r.code) + " " + r.err);

    // The lock holder test tool takes an ANSI command line, so the shared workspace uses an ASCII path.
    const std::string ws = (work / "song.mgworkspace").string();
    r = run(wsExe, {"create", ws, "--title", "Process song", "--json"});
    check(r.code == 0 && isTrue(at(json(r.out), {"ok"})), "WSCLI-004",
          "create exit " + std::to_string(r.code) + " " + r.err);
    r = run(wsExe, {"history", ws, "--json"});
    std::string token;
    {
        const auto h = json(r.out);
        const auto* revs = at(h, {"revisions"});
        if (revs && revs->kind == mgh::JsonValue::Kind::Array && !revs->items.empty()) {
            if (const auto* t = revs->items[0].find("token")) {
                token = t->text;
            }
        }
    }
    check(!token.empty(), "WSCLI-024", "history lists the first revision token");

    {
        mgh::RunSpec hs;
        hs.program = holderExe;
        hs.args = holderProgram;
        hs.args.push_back(ws);
        mgh::Session holder(hs);  // stopped by its destructor on every exit path
        const auto line = holder.readLine(60);
        check(line && line->rfind("holding", 0) == 0, "WSCLI-005", "lock holder did not start: " + line.value_or(""));
        r = run(wsExe, {"info", ws, "--json"});
        const auto info = json(r.out);
        const auto* inUse = at(info, {"inUse"});
        check(r.code == 0 && isTrue(inUse), "WSCLI-006",
              "info while held: exit " + std::to_string(r.code) + " inUse " + dump(inUse, 20));
        check(isString(at(info, {"holder", "app"}), "MidiGenesis") && at(info, {"holder"}) &&
                  !at(info, {"holder", "pid"}),
              "WSCLI-007", "holder description fields");
        r = run(wsExe, {"command", ws, "--request", "-"},
                command("branch.create", "{\"name\": \"while-held\", \"kind\": \"draft\", \"from\": \"main\"}"));
        check(r.code == 7 && isString(at(json(r.out), {"error", "code"}), "ws.cli.in_use"), "WSCLI-008",
              "write while held: exit " + std::to_string(r.code));
        r = run(wsExe, {"command", ws, "--request", "-"}, command("branch.list", "{}"));
        const auto listed = json(r.out);  // kept alive: at() points into it
        const auto* branches = at(listed, {"result", "branches"});
        check(r.code == 0 && branches && branches->kind == mgh::JsonValue::Kind::Array && branches->items.size() == 1,
              "WSCLI-009", "read command while held");
        if (!mcpExe.empty()) {
            r = run(mcpExe, {"--workspace", ws, "--grant-propose"}, std::string());
            check(r.code == 7, "WSCLI-010",
                  "MCP host with propose grant while held: exit " + std::to_string(r.code) + " " + r.err);
        }
        holder.writeLine("release");
        holder.closeStdin();
        holder.wait(30);
    }

    r = run(wsExe, {"command", ws, "--request", "-"},
            command("branch.create", "{\"name\": \"after\", \"kind\": \"draft\", \"from\": \"main\"}"));
    check(r.code == 0 && isTrue(at(json(r.out), {"ok"})), "WSCLI-011",
          "write after release: exit " + std::to_string(r.code));

    r = run(wsExe, {"command", ws, "--request", "-"},
            command("change.commit", "{\"branch\": \"main\", \"base\": " + jsonQuoted(token) +
                                         ", \"kind\": \"manual_edit\", \"reason\": \"x\"}"));
    check(r.code == 7, "WSCLI-012", "noop commit refused (exit " + std::to_string(r.code) + ")");

    const std::string exported = (work / "export.mgproj").string();  // ASCII: the legacy CLI reads an ANSI line
    r = run(wsExe, {"export", ws, "--out", exported});
    check(r.code == 0 && fs::is_regular_file(exported), "WSCLI-013",
          "export exit " + std::to_string(r.code) + " " + r.err);
    r = run(legacyExe, {"analyze", exported});
    check(r.code == 0, "WSCLI-014", "legacy CLI reads the export: exit " + std::to_string(r.code) + " " + r.err);
    r = run(legacyExe, {"--version"});
    check(r.code == 0 && r.out.rfind("midigenesis ", 0) == 0, "WSCLI-015", "legacy CLI version");

    if (!mcpExe.empty()) {
        const std::string init =
            "{\"jsonrpc\": \"2.0\", \"id\": 1, \"method\": \"initialize\", \"params\": {\"protocolVersion\": "
            "\"2025-11-25\", \"capabilities\": {}, \"clientInfo\": {\"name\": \"check\", \"version\": \"1\"}}}";
        const std::vector<std::string> msgs = {
            init,
            "{\"jsonrpc\": \"2.0\", \"method\": \"notifications/initialized\"}",
            "{\"jsonrpc\": \"2.0\", \"id\": 2, \"method\": \"tools/list\"}",
            "{\"jsonrpc\": \"2.0\", \"id\": 3, \"method\": \"tools/call\", \"params\": {\"name\": \"song.info\", "
            "\"arguments\": {}}}",
            "{\"jsonrpc\": \"2.0\", \"id\": 4, \"method\": \"tools/call\", \"params\": {\"name\": \"song.propose\", "
            "\"arguments\": {}}}"};
        auto m = mcpSession(mcpExe, ws, {}, msgs);
        check(m.code == 0, "WSCLI-016", "MCP host exit " + std::to_string(m.code) + " " + tail(m.err, 400));
        std::vector<std::string> names;
        if (const auto* r2 = m.reply("2")) {
            const auto* res = r2->find("result");
            const auto* tools = res ? res->find("tools") : nullptr;
            if (tools && tools->kind == mgh::JsonValue::Kind::Array) {
                for (const auto& t : tools->items) {
                    if (const auto* n = t.find("name")) {
                        names.push_back(n->text);
                    }
                }
            }
        }
        std::string shown = "[";
        for (const auto& n : names) {
            shown += (shown.size() > 1 ? ", " : "") + n;
        }
        shown += "]";
        const auto has = [&](const std::string& n) { return std::find(names.begin(), names.end(), n) != names.end(); };
        check(has("song.info") && has("song.read"), "WSCLI-017", "song tools listed: " + shown);
        check(std::none_of(names.begin(), names.end(),
                           [](const std::string& n) {
                               return n.find("approve") != std::string::npos || n.find("merge") != std::string::npos;
                           }),
              "WSCLI-018", "no approval tool listed");
        const auto* r3msg = m.reply("3");
        const auto* r3 = r3msg ? r3msg->find("result") : nullptr;
        const bool r3ok = r3 && r3->kind == mgh::JsonValue::Kind::Object && !r3->members.empty() &&
                          !isTrue(r3->find("isError"));
        check(r3ok, "WSCLI-019", "song.info answered: " + dump(r3, 300));
        const auto* r4 = m.reply("4");
        const auto* r4res = r4 ? r4->find("result") : nullptr;
        const bool refused = (r4 && r4->find("error")) || (r4res && isTrue(r4res->find("isError")));
        const std::string r4text = r4 ? mgh::canonical(*r4) : "{}";
        check(refused && r4text.find("candidate.write") != std::string::npos, "WSCLI-020",
              "song.propose refused for the missing grant: " + r4text.substr(0, 300));

        // With the launch grant on a free workspace: the host serves as the writer, exits 0 and releases the lock.
        auto g = mcpSession(mcpExe, ws, {"--grant-propose"}, {msgs[0], msgs[1], msgs[2], msgs[4]});
        check(g.code == 0, "WSCLI-021", "MCP host with propose grant exit " + std::to_string(g.code) + " " +
                                            tail(g.err, 400));
        // MG-1711 SC-001: the tools that need the grant are listed only when it was given.
        const auto toolsText = [](const auto& session) {
            const auto* listed = session.reply("2");
            return listed ? mgh::canonical(*listed) : std::string();
        };
        for (const char* tool : {"\"song.propose\"", "\"song.compose_draft\""}) {
            check(toolsText(m).find(tool) == std::string::npos, "WSCLI-091", std::string("not listed without the grant: ") + tool);
            check(toolsText(g).find(tool) != std::string::npos, "WSCLI-092", std::string("listed with the grant: ") + tool);
        }
        const auto* g4 = g.reply("4");
        const std::string g4text = g4 ? mgh::canonical(*g4) : "{}";
        check(g4text.find("candidate.write") == std::string::npos, "WSCLI-022",
              "propose not refused for the grant when granted: " + g4text.substr(0, 300));
        r = run(wsExe, {"info", ws, "--json"});
        check(r.code == 0 && isFalse(at(json(r.out), {"inUse"})), "WSCLI-023",
              "lock released after the MCP host exits");
    }

    if (!g_fails.empty()) {
        return 1;
    }
    std::printf("ws_cli_check: OK\n");
    return 0;
}
