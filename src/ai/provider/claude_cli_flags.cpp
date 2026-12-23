// MG-1205: flag table and help-text flag check of the Claude Code CLI backend (Qt-free, no process, no network).
// Findings of the one manual capture (Claude Code 2.1.332, 2026-12-11): every required flag below is listed;
// --max-turns and --system-prompt-file are not (specs/1205-mg-1205-cli-fake-and-flags/research.md R1).
#include <algorithm>

#include "midigenesis/ai/claude_cli.h"

namespace mg::ai {

std::string cliFlagClassName(CliFlagClass c) {
    switch (c) {
        case CliFlagClass::Required: return "required";
        case CliFlagClass::Optional: return "optional";
        case CliFlagClass::Forbidden: return "forbidden";
    }
    return "unknown";
}

const std::vector<CliFlag>& cliBackendFlags() {
    static const std::vector<CliFlag> flags = {
        {"--print", CliFlagClass::Required, "non-interactive print mode (-p)"},
        {"--output-format", CliFlagClass::Required, "stream-json output for the parser"},
        {"--verbose", CliFlagClass::Required, "stream-json in print mode needs verbose output"},
        {"--include-hook-events", CliFlagClass::Required, "hook events appear in the stream so a cell with any hook is void"},
        {"--model", CliFlagClass::Required, "pins the full model id (the factory route may name the alias opus, sonnet or haiku)"},
        {"--tools", CliFlagClass::Required, "\"\" turns every built-in tool off"},
        {"--allowedTools", CliFlagClass::Required, "allows exactly the cell's MidiGenesis MCP tools"},
        {"--disallowedTools", CliFlagClass::Required, "denies Skill and Agent"},
        {"--strict-mcp-config", CliFlagClass::Required, "only the MCP servers named by --mcp-config start"},
        {"--mcp-config", CliFlagClass::Required, "the per-cell MCP configuration (tool bridge, group B)"},
        {"--permission-mode", CliFlagClass::Required, "dontAsk: anything not allowed is denied"},
        {"--no-session-persistence", CliFlagClass::Required, "no session transcript saved by Claude Code (owner Q7)"},
        {"--setting-sources", CliFlagClass::Required, "project,local: user settings, hooks and plugins are not read (Q8)"},
        {"--settings", CliFlagClass::Required, "inline {\"disableAllHooks\": true} plus enabledPlugins with every known built-in plugin false (MG-3768)"},
        {"--disable-slash-commands", CliFlagClass::Required, "no skills or commands"},
        {"--system-prompt", CliFlagClass::Required, "the product's system prompt replaces the default"},
        {"--max-turns", CliFlagClass::Optional, "turn cap; when absent the parent enforces the cap (divergence recorded)"},
        {"--effort", CliFlagClass::Optional, "effort level; when absent the cell records effort not controlled"},
        {"--bare", CliFlagClass::Forbidden, "never passed: bare mode authenticates only with an API key"},
    };
    return flags;
}

namespace {
// The needed flags, in table order, that `support` does not confirm (all of them when no help was read).
std::string unconfirmedFlags(const CliOptionalSupport& support, bool usesTools) {
    const auto& toolOnly = cliToolOnlyFlags();
    std::string names;
    for (const auto& f : cliBackendFlags()) {
        if (f.cls != CliFlagClass::Required) continue;
        if (!usesTools && std::find(toolOnly.begin(), toolOnly.end(), f.name) != toolOnly.end()) continue;
        const auto& m = support.missingRequired;
        if (support.helpRead && std::find(m.begin(), m.end(), f.name) == m.end()) continue;
        names += (names.empty() ? "" : ", ") + f.name;
    }
    return names;
}
}  // namespace

ProviderFailure cliProgramChangedRefusal(bool usesTools) {
    return makeFailure(FailureKind::PolicyRefused, "cli.flags_missing",
                       "Claude Code's program file is not the one whose --help was read (it was updated or replaced), so " +
                           unconfirmedFlags(CliOptionalSupport{}, usesTools) +
                           ", which this call needs, could not be confirmed; nothing was started. Try again: the new program is asked first");
}

std::optional<ProviderFailure> cliFlagsRefusal(const CliOptionalSupport& support, bool usesTools) {
    const std::string names = unconfirmedFlags(support, usesTools);
    if (names.empty()) return std::nullopt;
    const std::string text =
        support.helpRead
            ? "Claude Code's --help does not list " + names + ", which this call needs; nothing was sent"
            : "Claude Code's --help could not be read twice (" + (support.helpProblem.empty() ? std::string("no help read") : support.helpProblem) +
                  ") and no earlier help of this program is stored, so " + names +
                  ", which this call needs, could not be confirmed; nothing was sent";
    return makeFailure(FailureKind::PolicyRefused, "cli.flags_missing", text);
}

bool CliFlagReport::mayPass(std::string_view flag) const {
    for (const auto& r : rows)
        if (r.flag == flag) return r.present && r.cls != CliFlagClass::Forbidden;
    return false;
}

bool cliHelpListsFlag(std::string_view text, std::string_view flag) {
    if (flag.empty()) return false;
    auto leftOk = [&](std::size_t pos) {
        if (pos == 0) return true;
        const char c = text[pos - 1];
        return c == ' ' || c == ',' || c == '\n' || c == '\r' || c == '\t';
    };
    auto rightOk = [&](std::size_t end) {
        if (end >= text.size()) return true;
        const char c = text[end];
        return c == ' ' || c == ',' || c == '=' || c == '<' || c == '[' || c == '\n' || c == '\r' || c == '\t';
    };
    for (std::size_t pos = text.find(flag); pos != std::string_view::npos; pos = text.find(flag, pos + 1))
        if (leftOk(pos) && rightOk(pos + flag.size())) return true;
    return false;
}

CliFlagReport checkCliHelp(std::string_view helpText, bool mock, std::string versionText) {
    CliFlagReport rep;
    rep.mock = mock;
    rep.versionText = std::move(versionText);
    for (const auto& f : cliBackendFlags()) {
        CliFlagRow row{f.name, f.cls, cliHelpListsFlag(helpText, f.name), f.purpose};
        if (!row.present && f.name == "--print") row.present = cliHelpListsFlag(helpText, "-p");
        if (!row.present && f.cls == CliFlagClass::Required) rep.missingRequired.push_back(f.name);
        rep.rows.push_back(std::move(row));
    }
    rep.ok = rep.missingRequired.empty();
    return rep;
}

Json flagReportJson(const CliFlagReport& report) {
    JsonArray rows;
    for (const auto& r : report.rows)
        rows.push_back(Json(JsonObject{{"flag", r.flag}, {"class", cliFlagClassName(r.cls)}, {"present", r.present}, {"purpose", r.purpose}}));
    JsonArray missing;
    for (const auto& m : report.missingRequired) missing.push_back(Json(m));
    return Json(JsonObject{{"schema", "mg.claude_cli.flag_report/1"},
                           {"ok", report.ok},
                           {"mock", report.mock},
                           {"version_text", report.versionText},
                           {"flags", Json(std::move(rows))},
                           {"missing_required", Json(std::move(missing))}});
}

}  // namespace mg::ai
