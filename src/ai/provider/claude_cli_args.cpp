// MG-1206: command line and child environment of the Claude Code CLI backend (Qt-free; starts nothing). The isolation
// set follows research amendment v2 section 3 (owner Q8); --bare is never passed (it forces API-key authentication).
#include <algorithm>
#include <cctype>

#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/core/project.h"

namespace mg::ai {

namespace {

std::string upper(std::string_view s) {
    std::string out(s);
    for (auto& c : out) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return out;
}

bool namePart(std::string_view s) {
    if (s.empty()) return false;
    return std::all_of(s.begin(), s.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
    });
}

// mcp__<server>__<tool>, both parts [A-Za-z0-9_-] and non-empty.
bool validToolName(std::string_view n) {
    constexpr std::string_view prefix = "mcp__";
    if (n.substr(0, prefix.size()) != prefix) return false;
    const std::string_view rest = n.substr(prefix.size());
    const std::size_t sep = rest.find("__");
    if (sep == std::string_view::npos || sep == 0) return false;
    return namePart(rest.substr(0, sep)) && namePart(rest.substr(sep + 2));
}

CliArgsResult refuse(FailureKind kind, std::string code, std::string message) {
    CliArgsResult r;
    r.failure = makeFailure(kind, std::move(code), std::move(message));
    return r;
}

}  // namespace

bool isCliModelAlias(std::string_view model) { return model == "opus" || model == "sonnet" || model == "haiku"; }

CliOptionalSupport cliOptionalSupport(const CliFlagReport& report) {
    CliOptionalSupport s{report.mayPass("--max-turns"), report.mayPass("--effort"), {}};
    s.helpRead = true;  // MG-4116
    s.missingRequired = report.missingRequired;
    return s;
}

std::vector<std::string> cliEffortLevels(std::string_view helpText) {
    // Split into lines (CRLF and LF read the same).
    std::vector<std::string_view> lines;
    for (std::size_t at = 0; at <= helpText.size();) {
        std::size_t end = helpText.find('\n', at);
        if (end == std::string_view::npos) end = helpText.size();
        std::string_view line = helpText.substr(at, end - at);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        lines.push_back(line);
        at = end + 1;
    }
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (!cliHelpListsFlag(lines[i], "--effort")) continue;
        // The text after the flag on its line, then the next line: the first "( ... )" there holds the levels.
        std::string text(lines[i].substr(lines[i].find("--effort") + 8));
        if (i + 1 < lines.size()) text += "\n" + std::string(lines[i + 1]);
        const std::size_t open = text.find('(');
        const std::size_t close = open == std::string::npos ? std::string::npos : text.find(')', open);
        if (close == std::string::npos) return {};
        std::vector<std::string> levels;
        const std::string inner = text.substr(open + 1, close - open - 1);
        for (std::size_t at = 0; at <= inner.size();) {
            std::size_t comma = inner.find(',', at);
            if (comma == std::string::npos) comma = inner.size();
            std::string word = inner.substr(at, comma - at);
            word.erase(0, word.find_first_not_of(" \t"));
            word.erase(word.find_last_not_of(" \t") + 1);
            if ((word == "low" || word == "medium" || word == "high" || word == "xhigh" || word == "max") &&
                std::find(levels.begin(), levels.end(), word) == levels.end())
                levels.push_back(word);
            at = comma + 1;
        }
        return levels;
    }
    return {};
}

std::string cliTransmittedText(const std::string& system, const std::string& stdinText) {
    return system.empty() ? stdinText : system + "\n\n" + stdinText;  // MG-3719 (contracts/transmit.md)
}

const std::vector<CliBuiltinPlugin>& cliBuiltinPlugins() {
    // MG-3768: names seen in the init event of no-send probes (CONSENT-NOTE 537ccbae). A new CLI version can add names;
    // add them here with the version they were first seen on. Recorded as a CLI-arm behaviour change (FR-006).
    static const std::vector<CliBuiltinPlugin> list = {
        {"cc-plugin-agents-md", "2.1.332"},
        {"cc-plugin-plugin-authoring", "2.1.332"},
        {"cc-plugin-privacy", "2.1.332"},
        {"cc-plugin-flag", "2.1.353"},
        {"cc-plugin-flag-gate", "2.1.353"},
        {"cc-plugin-verbs", "2.1.353"},
    };
    return list;
}

const std::string& cliSettingsJson() {
    static const std::string text = [] {
        std::string s = "{\"disableAllHooks\":true,\"enabledPlugins\":{";
        bool first = true;
        for (const auto& p : cliBuiltinPlugins()) {
            s += (first ? "\"" : ",\"") + p.name + "@builtin\":false";
            first = false;
        }
        return s + "}}";
    }();
    return text;
}

std::string cliArgvSha256(const std::vector<std::string>& args) {
    std::string joined;
    for (std::size_t i = 0; i < args.size(); ++i) {
        if (i) joined.push_back('\0');
        joined += args[i];
    }
    return sha256Hex(joined);
}

CliArgsResult buildCliArgs(const CliInvocation& inv) {
    auto hasBare = [](std::string_view v) { return v.find("--bare") != std::string_view::npos; };
    bool bare = hasBare(inv.model) || hasBare(inv.systemPrompt) || hasBare(inv.effort) || hasBare(inv.mcpConfigPath);
    for (const auto& t : inv.allowedTools) bare = bare || hasBare(t);
    if (bare) return refuse(FailureKind::PolicyRefused, "cli.bare_refused", "--bare is never passed to Claude Code; nothing was started");
    const bool alias = inv.allowModelAlias && isCliModelAlias(inv.model);  // MG-3909: the factory route only
    if (!alias && (inv.model.rfind("claude-", 0) != 0 || inv.model.size() <= 7 || !namePart(inv.model)))
        return refuse(FailureKind::InvalidRequest, "cli.model_invalid", "the CLI backend needs a full model id starting with claude- (no alias)");
    if (!inv.effort.empty() && inv.effort != "low" && inv.effort != "medium" && inv.effort != "high" && inv.effort != "xhigh" &&
        inv.effort != "max")
        return refuse(FailureKind::InvalidRequest, "cli.effort_invalid", "effort must be one of low, medium, high, xhigh, max");
    if (inv.systemPrompt.size() > kCliMaxSystemPromptBytes)
        return refuse(FailureKind::InvalidRequest, "cli.prompt_too_long",
                      "the system prompt is longer than 24000 bytes and cannot be passed on the command line");
    for (const auto& t : inv.allowedTools)
        if (!validToolName(t)) return refuse(FailureKind::InvalidRequest, "cli.tool_name_invalid", "an allowed tool name is not mcp__<server>__<tool>");
    if (inv.maxTurns < 0) return refuse(FailureKind::InvalidRequest, "cli.max_turns_invalid", "the turn cap cannot be negative");
    // MG-4116 FR-008: the last check. With a help report, a required flag this line passes that the help does not list
    // refuses the call (tool flags only when passed; --system-prompt only when there is one). Without a report the call is
    // refused, naming the flags, unless the caller says openly that it asked for none (mg_real_run without --cli-help).
    if (!inv.support.helpRead && !inv.support.helpNotAsked) {
        CliArgsResult r;
        r.failure = *cliFlagsRefusal(inv.support, !inv.allowedTools.empty() || !inv.mcpConfigPath.empty());
        return r;
    }
    if (inv.support.helpRead) {
        CliOptionalSupport s = inv.support;
        auto& m = s.missingRequired;
        m.erase(std::remove_if(m.begin(), m.end(), [&](const std::string& f) {
                    return (f == "--mcp-config" && inv.mcpConfigPath.empty()) || (f == "--allowedTools" && inv.allowedTools.empty()) ||
                           (f == "--system-prompt" && inv.systemPrompt.empty());
                }),
                m.end());
        if (auto f = cliFlagsRefusal(s, true)) {
            CliArgsResult r;
            r.failure = *f;
            return r;
        }
    }

    CliArgs a;
    auto& v = a.args;
    v = {"-p",
         "--output-format", "stream-json",
         "--verbose",
         "--include-hook-events",
         "--model", inv.model,
         "--tools", "",
         "--setting-sources", "project,local",
         "--settings", cliSettingsJson(),
         "--disable-slash-commands",
         "--disallowedTools", "Skill,Agent",
         "--permission-mode", "dontAsk",
         "--no-session-persistence",
         "--strict-mcp-config"};
    if (!inv.mcpConfigPath.empty()) {
        v.push_back("--mcp-config");
        v.push_back(inv.mcpConfigPath);
    }
    if (!inv.allowedTools.empty()) {
        std::string joined;
        for (const auto& t : inv.allowedTools) joined += (joined.empty() ? "" : ",") + t;
        v.push_back("--allowedTools");
        v.push_back(joined);
    }
    a.maxTurnsControl = "not_requested";
    if (inv.maxTurns > 0) {
        if (inv.support.maxTurns) {
            v.push_back("--max-turns");
            v.push_back(std::to_string(inv.maxTurns));
            a.maxTurnsControl = "passed";
        } else {
            a.maxTurnsControl = "not_controlled_by_cli";
        }
    }
    a.effortControl = "not_requested";
    if (!inv.effort.empty()) {
        if (inv.support.effort) {
            v.push_back("--effort");
            v.push_back(inv.effort);
            a.effortControl = "passed";
        } else {
            a.effortControl = "not_controlled_by_cli";
        }
    }
    if (!inv.systemPrompt.empty()) {
        v.push_back("--system-prompt");
        v.push_back(inv.systemPrompt);
    }
    CliArgsResult r;
    r.args = std::move(a);
    return r;
}

bool isCredentialVariable(std::string_view name) {
    const std::string u = upper(name);
    for (const char* part : {"API_KEY", "AUTH_TOKEN", "OAUTH_TOKEN", "SECRET", "PASSWORD", "ACCESS_KEY"})
        if (u.find(part) != std::string::npos) return true;
    if (u.rfind("ANTHROPIC_", 0) == 0 || u.rfind("AWS_", 0) == 0) return true;
    return u == "CLAUDE_CODE_USE_BEDROCK" || u == "CLAUDE_CODE_USE_VERTEX" || u == "CLAUDE_CODE_USE_FOUNDRY" ||
           u == "GOOGLE_APPLICATION_CREDENTIALS";
}

const EnvMap& cliIsolationVariables() {
    static const EnvMap vars = {
        {"CLAUDE_CODE_DISABLE_NONESSENTIAL_TRAFFIC", "1"},
        {"CLAUDE_CODE_DISABLE_CLAUDE_MDS", "1"},
        {"CLAUDE_CODE_DISABLE_AUTO_MEMORY", "1"},
        {"DISABLE_AUTOUPDATER", "1"},
    };
    return vars;
}

const EnvMap& cliRepeatVariables() {
    static const EnvMap vars = {{kCliMaxRetriesVariable, "0"}};  // MG-4369: no repeat by Claude Code itself
    return vars;
}

std::vector<std::string> cliRepeatVariablesNotPassed(const EnvMap& parent, const EnvMap& extra) {
    std::vector<std::string> out;
    for (const auto& [name, value] : cliRepeatVariables()) {
        (void)value;
        bool held = false;
        for (const EnvMap* m : {&parent, &extra})
            for (const auto& [k, v] : *m)
                if (upper(k) == name) held = true;
        if (held) out.push_back(name);
    }
    return out;
}

EnvMap buildCliEnvironment(const EnvMap& parent, const EnvMap& extra, int maxOutputTokens) {
    static const char* const allow[] = {"PATH", "PATHEXT", "SYSTEMROOT", "SYSTEMDRIVE", "WINDIR", "COMSPEC", "TEMP", "TMP", "TMPDIR",
                                        "USERPROFILE", "HOMEDRIVE", "HOMEPATH", "HOME", "APPDATA", "LOCALAPPDATA", "PROGRAMDATA",
                                        "PROGRAMFILES", "USERNAME", "USER", "LOGNAME", "LANG", "LC_ALL", "LC_CTYPE", "XDG_CONFIG_HOME",
                                        "XDG_DATA_HOME", "XDG_RUNTIME_DIR", "NUMBER_OF_PROCESSORS", "PROCESSOR_ARCHITECTURE", "OS",
                                        "CLAUDE_CONFIG_DIR"};  // MG-3911: which login the CLI uses (path only)
    auto allowed = [](const std::string& u) {
        return std::any_of(std::begin(allow), std::end(allow), [&](const char* a) { return u == a; });
    };
    auto reserved = [](const std::string& u) {
        if (u == "CLAUDE_CODE_MAX_OUTPUT_TOKENS") return true;
        // MG-3915: the effort reaches the program only as --effort <level> on the command line, never through a variable
        if (u == "CLAUDE_CODE_EFFORT_LEVEL") return true;
        for (const auto& [k, v] : cliIsolationVariables())
            if (u == k) return true;
        for (const auto& [k, v] : cliRepeatVariables())  // MG-4369: always 0, set below
            if (u == k) return true;
        return false;
    };
    EnvMap out;
    for (const auto& [k, v] : parent) {
        const std::string u = upper(k);
        if (u == "CLAUDE_CONFIG_DIR" && v.empty()) continue;  // names no folder: the same as not set
        if (allowed(u) && !isCredentialVariable(k)) out[k] = v;
    }
    for (const auto& [k, v] : extra) {
        const std::string u = upper(k);
        if (k.empty() || isCredentialVariable(k) || reserved(u)) continue;
        out[k] = v;
    }
    for (const auto& [k, v] : cliIsolationVariables()) out[k] = v;
    for (const auto& [k, v] : cliRepeatVariables()) out[k] = v;
    if (maxOutputTokens > 0) out["CLAUDE_CODE_MAX_OUTPUT_TOKENS"] = std::to_string(maxOutputTokens);
    return out;
}

}  // namespace mg::ai
