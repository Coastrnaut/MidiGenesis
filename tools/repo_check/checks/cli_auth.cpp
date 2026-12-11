// cli-auth (CTest governance.r8_cli_auth and governance.r8_cli_auth_selftest; MG-1223,
// specs/1223-mg-1223-repo-check-cli-auth/contracts/cli-auth.md).
//   mg_repo_check cli-auth [--root DIR] [--files LIST] [--self-test]
// Owner amendment 2026-12-11 (CLAUDE.md offline-default bullet): the Claude Code CLI backend never passes --bare, refuses
// to start when an API-key variable is set (names only, values never read) and never reads, copies or logs Claude Code's
// stored credentials (Q6). This check scans the CLI backend files line by line with plain substring tests:
//   bare_passed           a C++ line with the literal "--bare" (or "--bare=) and an argument-building call; a shell line
//                         with the word --bare
//   api_key_read          an API-key variable name with a value read or copy on the same line
//   credential_file       the name .credentials.json
//   allow_without_reason  the marker `cli-auth: allow` with no reason after it
// Comment lines and lines carrying `cli-auth: allow <reason>` are skipped. Text rules cannot prove behaviour: group A's
// unit tests remain the behavioural proof; the planted self-test cases include group A's legitimate shapes.
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr std::string_view kMarker = "cli-auth: allow";

bool contains(std::string_view s, std::string_view part) { return s.find(part) != std::string_view::npos; }

bool containsAny(std::string_view s, const std::vector<std::string_view>& parts) {
    for (const auto p : parts)
        if (contains(s, p)) return true;
    return false;
}

std::string fileName(std::string_view path) {
    const auto slash = path.rfind('/');
    return std::string(slash == std::string_view::npos ? path : path.substr(slash + 1));
}

bool endsWith(std::string_view s, std::string_view suffix) {
    return s.size() >= suffix.size() && s.substr(s.size() - suffix.size()) == suffix;
}

// FR-001: the CLI backend files.
bool inScope(std::string_view path) {
    if (path.rfind("tools/repo_check/", 0) == 0 || path.rfind("tests/repo_check/", 0) == 0) return false;
    if (contains(path, "cli_bridge/")) return true;
    const std::string name = fileName(path);
    return containsAny(name, {"claude_cli", "cli_bridge", "cli_lane", "cli-lane", "lane_switch"});
}

bool isShell(std::string_view path) { return endsWith(path, ".sh"); }
bool isCode(std::string_view path) {
    return endsWith(path, ".cpp") || endsWith(path, ".h") || endsWith(path, ".hpp") || endsWith(path, ".cc");
}

bool isWordChar(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
}

// The word --bare (not --bare-metal or x--bare).
bool hasBareWord(std::string_view line) {
    for (std::size_t at = line.find("--bare"); at != std::string_view::npos; at = line.find("--bare", at + 1)) {
        const bool leftOk = at == 0 || !isWordChar(line[at - 1]);
        const std::size_t end = at + 6;
        const bool rightOk = end >= line.size() || !isWordChar(line[end]);
        if (leftOk && rightOk) return true;
    }
    return false;
}

// API-key variable names (contract): the fixed list, or a word starting ANTHROPIC_ and ending _KEY or _TOKEN.
bool hasApiKeyName(std::string_view line) {
    if (containsAny(line, {"ANTHROPIC_API_KEY", "ANTHROPIC_AUTH_TOKEN", "CLAUDE_CODE_OAUTH_TOKEN", "AWS_BEARER_TOKEN_BEDROCK"}))
        return true;
    for (std::size_t at = line.find("ANTHROPIC_"); at != std::string_view::npos; at = line.find("ANTHROPIC_", at + 1)) {
        std::size_t end = at;
        while (end < line.size() && ((line[end] >= 'A' && line[end] <= 'Z') || (line[end] >= '0' && line[end] <= '9') || line[end] == '_'))
            ++end;
        const std::string_view word = line.substr(at, end - at);
        if (endsWith(word, "_KEY") || endsWith(word, "_TOKEN")) return true;
    }
    return false;
}

bool isCommentLine(std::string_view trimmed) {
    return trimmed.rfind("//", 0) == 0 || trimmed.rfind("#", 0) == 0 || trimmed.rfind("*", 0) == 0 ||
           trimmed.rfind("/*", 0) == 0;
}

struct Finding {
    int line = 0;
    std::string rule, hint;
};

// Scans one file's text (path decides C++ or shell rules).
std::vector<Finding> scanText(std::string_view path, std::string_view text) {
    std::vector<Finding> out;
    const bool shell = isShell(path);
    int lineNo = 0;
    for (const auto& raw : splitLines(text)) {
        ++lineNo;
        const std::string line = trim(raw);
        if (line.empty()) continue;
        if (const auto at = line.find(kMarker); at != std::string::npos) {
            if (trim(line.substr(at + kMarker.size())).empty())
                out.push_back({lineNo, "allow_without_reason", "a cli-auth: allow marker needs a reason"});
            continue;
        }
        if (isCommentLine(line)) continue;
        if (contains(line, ".credentials.json"))
            out.push_back({lineNo, "credential_file", "Claude Code's stored credentials are never read, copied or logged (owner Q6)"});
        if (shell) {
            if (hasBareWord(line))
                out.push_back({lineNo, "bare_passed", "--bare is never passed: it forces API-key authentication"});
            if (hasApiKeyName(line) && containsAny(line, {"$", "export ", "="}))
                out.push_back({lineNo, "api_key_read", "an API-key variable is read or set; only the C++ preflight checks names"});
            continue;
        }
        // A comparison against the literal (== "--bare", != "--bare") is a guard that refuses or filters the flag,
        // not a pass (group B's fake CLI and tool loop on feat/mg-1210-1214-cli-bridge).
        const bool comparesBare = containsAny(line, {"== \"--bare\"", "!= \"--bare\""});
        if ((contains(line, "\"--bare\"") || contains(line, "\"--bare=")) && !comparesBare &&
            containsAny(line, {"push_back(", "emplace_back(", "append(", "<<", "+=", "insert(", "args.", "argv"}))
            out.push_back({lineNo, "bare_passed", "--bare is never passed: it forces API-key authentication"});
        if (hasApiKeyName(line) &&
            containsAny(line, {"getenv(", "qgetenv(", "qEnvironmentVariable(", ".value(", "insert(", "setenv(", "putenv(",
                               "env[", "environment["}))
            out.push_back({lineNo, "api_key_read", "API-key variables are checked by name only; values are never read or copied"});
    }
    return out;
}

int scanTree(const Context& ctx) {
    Reporter rep;
    int files = 0;
    for (const auto& rel : listFiles(ctx.root, ctx.files)) {
        if (!inScope(rel) || !(isCode(rel) || isShell(rel))) continue;
        const auto text = readText(ctx.root / pathFromUtf8(rel));
        if (!text) continue;
        ++files;
        for (const auto& f : scanText(rel, *text)) rep.defect(rel, f.line, f.rule + ": " + f.hint);
    }
    if (rep.count() == 0) {
        std::cout << "cli-auth: OK files=" << files << "\n";
        return kExitOk;
    }
    return rep.finish();
}

int run(const Context& ctx) { return scanTree(ctx); }

bool flags(std::string_view path, std::string_view line, std::string_view rule) {
    for (const auto& f : scanText(path, line))
        if (f.rule == rule) return true;
    return false;
}

void selfTest(Cases& cs, const Context&) {
    const std::string cpp = "src/ai/provider/claude_cli_args.cpp";
    const std::string sh = "docs/lab/engineering/runs/cli-lane.sh";
    // US1: forbidden lines.
    cs.expect("bare_push_back", flags(cpp, "    args.push_back(\"--bare\");", "bare_passed"));
    cs.expect("bare_stream", flags(cpp, "    cmd << \"--bare\";", "bare_passed"));
    cs.expect("key_getenv", flags(cpp, "    const char* k = std::getenv(\"ANTHROPIC_API_KEY\");", "api_key_read"));
    cs.expect("key_qenv", flags(cpp, "    auto k = qEnvironmentVariable(\"ANTHROPIC_AUTH_TOKEN\");", "api_key_read"));
    cs.expect("key_env_copy", flags(cpp, "    env.insert(\"ANTHROPIC_AUTH_TOKEN\", parent.value(\"ANTHROPIC_AUTH_TOKEN\"));", "api_key_read"));
    cs.expect("key_pattern", flags(cpp, "    env[\"ANTHROPIC_FOUNDRY_API_KEY\"] = v;", "api_key_read"));
    cs.expect("shell_bare", flags(sh, "claude -p --bare --model claude-opus-5-5", "bare_passed"));
    cs.expect("shell_key", flags(sh, "echo \"$ANTHROPIC_API_KEY\"", "api_key_read"));
    cs.expect("shell_export", flags(sh, "export ANTHROPIC_API_KEY=x", "api_key_read"));
    // US3: credential files.
    cs.expect("credential_file", flags(cpp, "    QFile f(home + \"/.claude/.credentials.json\");", "credential_file"));
    // US2: group A's legitimate shapes (feat/mg-1205-1209-cli-adapter) and other safe lines give no defect.
    const std::vector<std::string> safe = {
        "    auto hasBare = [](std::string_view v) { return v.find(\"--bare\") != std::string_view::npos; };",
        "        {\"--bare\", CliFlagClass::Forbidden, \"never passed: bare mode authenticates only with an API key\"},",
        "    if (bare) return refuse(FailureKind::PolicyRefused, \"cli.bare_refused\", \"--bare is never passed to Claude Code\");",
        "// --bare is never passed (it forces API-key authentication).",
        "    static const char* const named[] = {\"ANTHROPIC_API_KEY\", \"ANTHROPIC_AUTH_TOKEN\", \"ANTHROPIC_BASE_URL\",",
        "    args.push_back(\"--bare-metal\");",
        "    args.push_back(\"--bare\");  // cli-auth: allow planted refusal fixture for the adapter's own test",
        "        if (std::string(argv[i]) == \"--bare\") return 9;  // the runner must never pass it",
        "            if (a != \"--bare\") args.push_back(a);",
    };
    int i = 0;
    for (const auto& line : safe) cs.expect("safe_" + std::to_string(++i), scanText(cpp, line).empty());
    cs.expect("shell_comment", scanText(sh, "# never pass --bare; never read $ANTHROPIC_API_KEY").empty());
    cs.expect("marker_without_reason", flags(cpp, "    x = 1;  // cli-auth: allow", "allow_without_reason"));
    // Scope (FR-001).
    cs.expect("scope_adapter", inScope("src/ai/provider/claude_cli_args.cpp") && inScope("tests/tools/cli_bridge/bridge_host.cpp") &&
                                   inScope("tools/evidence/lane_switch.cpp") && inScope("docs/lab/engineering/runs/cli-lane.sh"));
    cs.expect("scope_excluded", !inScope("src/qt/key_ring_vault.cpp") && !inScope("tests/tools/real_validation.cpp") &&
                                    !inScope("tools/repo_check/checks/cli_auth.cpp"));
    // Whole-tree runs on planted trees: a clean tree passes, a planted line fails and is named.
    TempTree clean("cli_auth_clean");
    clean.write("src/ai/provider/claude_cli_args.cpp", safe[0] + "\n" + safe[1] + "\n");
    clean.write("src/qt/key_ring_vault.cpp", "auto k = qEnvironmentVariable(\"ANTHROPIC_API_KEY\");\n");
    Context c1{clean.root(), std::nullopt, {}};
    const auto ok = runCaptured(run, c1);
    cs.expect("tree_clean", ok.exit == kExitOk && ok.contains("cli-auth: OK files=1"));
    TempTree dirty("cli_auth_dirty");
    dirty.write("src/ai/provider/claude_cli_args.cpp", safe[0] + "\nargs.push_back(\"--bare\");\n");
    Context c2{dirty.root(), std::nullopt, {}};
    const auto bad = runCaptured(run, c2);
    cs.expect("tree_planted", bad.exit == kExitDefects && bad.contains("claude_cli_args.cpp:2") && bad.contains("bare_passed"));
}

}  // namespace

MG_REPO_CHECK(cli_auth, "cli-auth", "CLI backend code never passes --bare, reads API keys or credential files (MG-1223)", run,
              selfTest);

}  // namespace mg::repo_check
