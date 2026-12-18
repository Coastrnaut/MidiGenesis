// MG-1209: auth preflight rules of the Claude Code CLI backend (Qt-free; names only, never values; reads no file).
// Research amendment v2 section 3: refuse when an API-key or routing variable is set, log the subscription auth mode.
#include <algorithm>
#include <cctype>

#include "midigenesis/ai/claude_cli.h"

namespace mg::ai {

namespace {

std::string upper(std::string_view s) {
    std::string out(s);
    for (auto& c : out) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return out;
}

bool endsWith(const std::string& s, std::string_view suffix) {
    return s.size() >= suffix.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}

}  // namespace

bool isApiKeyVariable(std::string_view name) {
    static const char* const named[] = {"ANTHROPIC_API_KEY",         "ANTHROPIC_AUTH_TOKEN",      "ANTHROPIC_BASE_URL",
                                        "ANTHROPIC_BEDROCK_BASE_URL", "ANTHROPIC_VERTEX_BASE_URL", "ANTHROPIC_FOUNDRY_BASE_URL",
                                        "CLAUDE_CODE_OAUTH_TOKEN",   "CLAUDE_CODE_USE_BEDROCK",   "CLAUDE_CODE_USE_VERTEX",
                                        "CLAUDE_CODE_USE_FOUNDRY",   "AWS_BEARER_TOKEN_BEDROCK"};
    const std::string u = upper(name);
    for (const char* n : named)
        if (u == n) return true;
    return u.rfind("ANTHROPIC_", 0) == 0 && (endsWith(u, "_KEY") || endsWith(u, "_TOKEN"));
}

std::vector<std::string> apiKeyVariables(const EnvMap& parent, const EnvMap& extra) {
    std::vector<std::string> out;
    auto add = [&](const EnvMap& m) {
        for (const auto& [k, v] : m) {
            (void)v;  // values are never read
            if (!isApiKeyVariable(k)) continue;
            const std::string u = upper(k);
            if (std::none_of(out.begin(), out.end(), [&](const std::string& o) { return upper(o) == u; })) out.push_back(k);
        }
    };
    add(parent);
    add(extra);
    std::sort(out.begin(), out.end(), [](const std::string& a, const std::string& b) { return upper(a) < upper(b); });
    return out;
}

std::string cliVersionToken(std::string_view text) {
    auto space = [](char c) { return std::isspace(static_cast<unsigned char>(c)) != 0; };
    std::size_t b = 0, e = text.size();
    while (b < e && space(text[b])) ++b;
    while (e > b && space(text[e - 1])) --e;
    const std::string_view t = text.substr(b, e - b);
    if (t.empty() || !std::isdigit(static_cast<unsigned char>(t[0]))) return std::string(t);
    std::size_t n = 0;
    while (n < t.size() && !space(t[n])) ++n;
    return std::string(t.substr(0, n));
}

bool sameCliVersion(std::string_view a, std::string_view b) { return cliVersionToken(a) == cliVersionToken(b); }

CliPreflight cliAuthPreflight(const EnvMap& parent, const EnvMap& extra, std::string cliVersion, std::string binarySha256) {
    CliPreflight p;
    p.cliVersion = std::move(cliVersion);
    p.binarySha256 = std::move(binarySha256);
    p.offending = apiKeyVariables(parent, extra);
    if (!p.offending.empty()) {
        std::string names;
        for (const auto& n : p.offending) names += (names.empty() ? "" : ", ") + n;
        p.failure = makeFailure(FailureKind::PolicyRefused, "cli.api_key_env",
                                "API-key variables are set (" + names +
                                    "); Claude Code would bill an API account instead of the subscription. Unset them and retry; nothing was started.");
        p.logLine = "claude-cli preflight: refused; api_key_variables=" + names;
        return p;
    }
    p.ok = true;
    p.authMode = kCliAuthSubscription;
    p.logLine = "claude-cli preflight: auth=" + p.authMode + "; cli_version=" + p.cliVersion + "; binary_sha256=" + p.binarySha256 +
                "; api_key_variables=none";
    return p;
}

}  // namespace mg::ai
