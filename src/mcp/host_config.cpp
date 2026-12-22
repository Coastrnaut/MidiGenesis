// MG-198 host configuration generator (see header and the host configuration reference part of docs/mcp/README.md). Facts used (official pages accessed
// 2026-11-30): Claude Code `claude mcp add [options] <name> -- <command> [args...]`, scopes local/project/user, `.mcp.json`
// `mcpServers` entries with `type` stdio; Claude Desktop `%APPDATA%\Claude\claude_desktop_config.json` with `mcpServers` entries,
// absolute paths, full restart, logs in `%APPDATA%\Claude\logs`. Observed with Claude Code 2.1.312: tool names reach the model as
// `mcp__<server>__<tool>` with dots replaced by underscores.
#include "midigenesis/mcp/host_config.h"

#include <algorithm>
#include <cctype>
#include <set>

#include "midigenesis/core/text.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/mcp/permissions.h"
#include "midigenesis/mcp/tool_registry.h"

namespace mg::mcp {

namespace {

constexpr std::size_t kMaxPath = 1024;

std::string lower(std::string_view s) { return mg::text::asciiLower(s); }  // MG-1023: shared helper

bool validName(std::string_view n) {
    if (n.empty() || n.size() > 64) return false;
    for (char c : n)
        if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-')) return false;
    return true;
}

std::vector<std::string> uniqueGrants(const std::vector<std::string>& grants) {
    std::vector<std::string> out;
    for (const auto& g : grants)
        if (std::find(out.begin(), out.end(), g) == out.end()) out.push_back(g);
    return out;
}

std::vector<std::string> serverArgs(const HostConfigRequest& r) {
    std::vector<std::string> a;
    for (const auto& root : r.roots) {
        a.emplace_back("--root");
        a.push_back(root);
    }
    for (const auto& g : uniqueGrants(r.grants)) {
        a.emplace_back("--grant");
        a.push_back(g);
    }
    return a;
}

const char* scopeName(HostScope s) {
    switch (s) {
        case HostScope::Local: return "local";
        case HostScope::Project: return "project";
        case HostScope::User: return "user";
    }
    return "local";
}

// JSON text with key order command, args (canonical dump sorts keys; hosts accept any order, this order reads better).
void appendDocument(std::string& out, const char* label, const Json& doc) {
    out += "// --- begin ";
    out += label;
    out += " ---\n";
    out += doc.dump(2);
    out += "\n// --- end ";
    out += label;
    out += " ---\n";
}

}  // namespace

Result<HostKind> parseHostKind(std::string_view text) {
    if (text == "claude-code") return HostKind::ClaudeCode;
    if (text == "mcp-json") return HostKind::McpJson;
    if (text == "claude-desktop") return HostKind::ClaudeDesktop;
    if (text == "all") return HostKind::All;
    return Error{"mcp.hostconfig.bad_host", "host must be claude-code, mcp-json, claude-desktop or all"};
}

Result<HostScope> parseHostScope(std::string_view text) {
    if (text == "local") return HostScope::Local;
    if (text == "project") return HostScope::Project;
    if (text == "user") return HostScope::User;
    return Error{"mcp.hostconfig.bad_scope", "scope must be local, project or user"};
}

Status validateHostPath(std::string_view p) {
    if (p.size() > kMaxPath) return Error{"mcp.hostconfig.bad_path", "path longer than 1024 bytes"};
    for (char c : p)
        if (c == '"' || static_cast<unsigned char>(c) < 0x20 || c == 0x7f)
            return Error{"mcp.hostconfig.bad_path", "path contains a double quote or a control character"};
    if (p.size() >= 2 && (p[0] == '\\' || p[0] == '/') && (p[1] == '\\' || p[1] == '/'))
        return Error{"mcp.hostconfig.unc_path", "network (UNC) paths are not supported; use a local drive path"};
    // docs/lab/macos.md MAC-RUN-009: off Windows a path that starts with exactly one '/' is absolute (the '//' form is
    // refused above). Drive paths stay accepted everywhere, so the Windows rule and output are unchanged.
    if constexpr (!platform::kWindows) {
        if (!p.empty() && p[0] == '/') return okStatus();
    }
    if (p.size() < 3 || !std::isalpha(static_cast<unsigned char>(p[0])) || p[1] != ':' || (p[2] != '\\' && p[2] != '/'))
        return Error{"mcp.hostconfig.relative_path", "paths must be absolute (for example C:\\Users\\you\\Music); hosts start the "
                                                     "server from an unspecified working directory"};
    return okStatus();
}

std::string quoteWindowsArg(std::string_view arg) {
    const bool needs = arg.empty() || arg.find_first_of(" \t&|<>^();,%") != std::string_view::npos;
    if (!needs) return std::string(arg);
    std::string out = "\"";
    out += arg;
    std::size_t trailing = 0;
    for (auto it = arg.rbegin(); it != arg.rend() && *it == '\\'; ++it) ++trailing;
    out.append(trailing, '\\');  // backslashes before the closing quote are doubled
    out += '"';
    return out;
}

std::string hostToolName(std::string_view server, std::string_view tool) {
    std::string out = "mcp__";
    out += server;
    out += "__";
    for (char c : tool) out += (std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-') ? c : '_';
    return out;
}

std::vector<std::string> defaultGrantAllowList(const ToolRegistry& registry, std::string_view server) {
    const auto& defaults = defaultGrants();
    std::vector<std::string> out;
    for (const auto* t : registry.tools()) {
        const bool runnable = std::all_of(t->capabilities.begin(), t->capabilities.end(), [&](const std::string& c) {
            return std::find(defaults.begin(), defaults.end(), c) != defaults.end();
        });
        if (runnable) out.push_back(hostToolName(server, t->name));
    }
    return out;
}

bool looksLikeBuildTree(std::string_view path) {
    std::size_t start = 0;
    while (start <= path.size()) {
        std::size_t end = path.find_first_of("\\/", start);
        if (end == std::string_view::npos) end = path.size();
        const std::string c = lower(path.substr(start, end - start));
        if (c == "build" || c == "out" || c.rfind("build-", 0) == 0 || c.rfind("cmake-build", 0) == 0) return true;
        start = end + 1;
    }
    return false;
}

Json hostServerEntry(const HostConfigRequest& request, bool withType) {
    Json e = Json::object();
    if (withType) e["type"] = Json("stdio");
    e["command"] = Json(request.exe);
    JsonArray args;
    for (auto& a : serverArgs(request)) args.emplace_back(std::move(a));
    e["args"] = Json(std::move(args));
    return e;
}

std::string claudeCodeCommand(const HostConfigRequest& request) {
    std::string c = "claude mcp add --transport stdio --scope ";
    c += scopeName(request.scope);
    c += ' ';
    c += request.name;
    c += " -- ";
    c += quoteWindowsArg(request.exe);
    for (const auto& a : serverArgs(request)) {
        c += ' ';
        c += quoteWindowsArg(a);
    }
    return c;
}

Json mcpJsonDocument(const HostConfigRequest& request) {
    Json d = Json::object();
    d["mcpServers"] = Json::object();
    d["mcpServers"][request.name] = hostServerEntry(request, true);
    return d;
}

Json claudeDesktopDocument(const HostConfigRequest& request) {
    Json d = Json::object();
    d["mcpServers"] = Json::object();
    d["mcpServers"][request.name] = hostServerEntry(request, false);
    return d;
}

std::vector<ReadinessStep> connectionReadiness(const HostConfigRequest& request) {
    const bool code = request.host == HostKind::ClaudeCode || request.host == HostKind::McpJson || request.host == HostKind::All;
    const bool desktop = request.host == HostKind::ClaudeDesktop || request.host == HostKind::All;
    std::vector<ReadinessStep> steps;
    if (looksLikeBuildTree(request.exe))
        steps.push_back({1, "install a copy outside the build tree", "action needed",
                         "the executable lies in a build tree; copy it to an installed folder and print the configuration again "
                         "with --exe (docs/mcp/README.md, step \"Install a copy outside the build tree\")"});
    else
        steps.push_back({1, "install a copy outside the build tree", "ready", "the executable is not in a build tree"});
    std::string reg, restart, confirm;
    if (code) {
        reg += request.host == HostKind::McpJson ? "Claude Code: paste the .mcp.json entry into the project root"
                                                 : "Claude Code: run the printed command (or paste the .mcp.json entry)";
        restart += "Claude Code: start a new session";
        confirm += "Claude Code: claude mcp list shows '" + request.name + "' connected";
    }
    if (desktop) {
        const char* sep = code ? "; " : "";
        reg += std::string(sep) + "Claude Desktop: merge the entry into claude_desktop_config.json";
        restart += std::string(sep) + "Claude Desktop: fully quit and restart Desktop";
        confirm += std::string(sep) + "Claude Desktop: the server's tools appear in Desktop";
    }
    steps.push_back({2, "register with the host", "to do by you", reg});
    steps.push_back({3, "restart or reload the host", "to do by you", restart});
    steps.push_back({4, "confirm the handshake", "not observed", confirm + " (this generator never connects to a host)"});
    return steps;
}

std::string renderReadiness(const std::vector<ReadinessStep>& steps) {
    std::string t = "// Connection readiness (" + std::to_string(steps.size()) +
                    " steps; this generator cannot see the host, so the handshake is never marked ready):\n";
    for (const auto& s : steps)
        t += "// " + std::to_string(s.number) + ". " + s.name + " [" + s.state + "]: " + s.action + "\n";
    return t;
}

Result<HostConfigOutput> renderHostConfig(const HostConfigRequest& request, const ToolRegistry& registry) {
    if (!validName(request.name))
        return Error{"mcp.hostconfig.bad_name", "server name must be 1..64 letters, digits, '_' or '-'"};
    if (auto s = validateHostPath(request.exe); !s.ok()) return Error{s.error().code, "executable: " + s.error().message};
    for (const auto& root : request.roots)
        if (auto s = validateHostPath(root); !s.ok()) return Error{s.error().code, "root: " + s.error().message};
    const auto& grantable = launchGrantable();
    for (const auto& g : request.grants)
        if (std::find(grantable.begin(), grantable.end(), g) == grantable.end())
            return Error{"mcp.hostconfig.bad_grant", "grants are candidate.write or export.render (got '" + g.substr(0, 64) + "')"};

    HostConfigOutput out;
    if (looksLikeBuildTree(request.exe))
        out.warnings.push_back("the executable lies in a build tree; install a copy first (Windows locks a running executable, so a "
                               "rebuild fails while a host keeps the server open): see docs/mcp/README.md");
    if (request.roots.empty())
        out.warnings.push_back("no --root given: the server will list no projects");

    std::string& t = out.text;
    const bool all = request.host == HostKind::All;
    t += "// MidiGenesis MCP server '" + request.name + "' - host configuration (prints only; no file was changed)\n";
    if (all || request.host == HostKind::ClaudeCode) {
        t += "\n// Claude Code: run in a terminal (scope " + std::string(scopeName(request.scope)) +
             "; local and user are stored in ~/.claude.json, project in .mcp.json), then check with: claude mcp list\n";
        t += claudeCodeCommand(request) + "\n";
    }
    if (all || request.host == HostKind::McpJson) {
        t += "\n// Claude Code project scope: .mcp.json in the project root (Claude Code asks for approval before first use)\n";
        appendDocument(t, ".mcp.json", mcpJsonDocument(request));
    }
    if (all || request.host == HostKind::ClaudeDesktop) {
        t += "\n// Claude Desktop: Settings > Developer > Edit Config opens %APPDATA%\\Claude\\claude_desktop_config.json; merge this\n"
             "// entry into its mcpServers object, then fully quit and restart Desktop. Server stderr: %APPDATA%\\Claude\\logs\\mcp-server-" +
             request.name + ".log\n";
        appendDocument(t, "claude_desktop_config.json", claudeDesktopDocument(request));
    }
    const auto allow = defaultGrantAllowList(registry, request.name);
    t += "\n// Tool names in the host: mcp__" + request.name +
         "__<tool> with dots replaced by underscores (workspace.open_session -> " + hostToolName(request.name, "workspace.open_session") +
         "). Use these names in allow-lists (--allowedTools or permissions.allow); mcp__" + request.name +
         " allows every tool of this server.\n";
    t += "// Tools that run under the default grants (" + std::to_string(allow.size()) + "):\n";
    std::string line = "//";
    for (const auto& n : allow) {
        if (line.size() + n.size() + 1 > 120) {
            t += line + "\n";
            line = "//";
        }
        line += " " + n;
    }
    t += line + "\n";
    t += "\n" + renderReadiness(connectionReadiness(request));  // MG-2367: appended; the text above is unchanged
    return out;
}

}  // namespace mg::mcp
