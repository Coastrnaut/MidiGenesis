#pragma once
// MG-4060: the values that are not a Claude key: the 14 of MG-1300 AC-2 and today's console address with and without the
// scheme. One list for every route test. All values are synthetic (they contain "fake" or are public page addresses).
#include <cctype>
#include <string>
#include <string_view>

namespace mgtest {

struct WrongClaudeKey {
    const char* value;
    const char* reason;  // keyShapeIssueName
    const char* code;    // cred.* code of the store, ring, file and command routes
};

inline constexpr WrongClaudeKey kWrongClaudeKeys[] = {
    {"sk-proj-fakeFAKEfake0000000000000000000000", "wrong_provider", "cred.wrong_provider"},
    {"sk-svcacct-fake00000000000000000000000000", "wrong_provider", "cred.wrong_provider"},
    {"sk-or-v1-fake000000000000000000000000000000", "wrong_provider", "cred.wrong_provider"},
    {"AIzaFakeFakeFakeFakeFakeFakeFakeFake0000", "wrong_provider", "cred.wrong_provider"},
    {"gsk_fake0000000000000000000000000000000", "wrong_provider", "cred.wrong_provider"},
    {"xai-fake00000000000000000000000000000000", "wrong_provider", "cred.wrong_provider"},
    {"hf_fakefakefakefakefakefakefakefake00", "wrong_provider", "cred.wrong_provider"},
    {"pplx-fake000000000000000000000000000000", "wrong_provider", "cred.wrong_provider"},
    {"https://console.anthropic.com/settings/keys", "url", "cred.web_address"},
    {"console.anthropic.com/settings/keys", "url", "cred.web_address"},
    {"  HTTPS://CONSOLE.ANTHROPIC.COM/settings/keys  ", "url", "cred.web_address"},
    {"www.anthropic.com/api", "url", "cred.web_address"},
    {"api.anthropic.com/v1/models", "url", "cred.web_address"},
    {"claude.ai/settings", "url", "cred.web_address"},
    {"https://platform.claude.com/settings/keys", "url", "cred.web_address"},
    {"platform.claude.com/settings/keys", "url", "cred.web_address"},
};
inline constexpr int kWrongClaudeKeyCount = static_cast<int>(sizeof(kWrongClaudeKeys) / sizeof(kWrongClaudeKeys[0]));
static_assert(kWrongClaudeKeyCount == 16);

// True when `text` holds 8 characters in a row of `value` (letter case ignored).
inline bool holdsPartOf(std::string_view text, std::string_view value) {
    auto low = [](std::string_view s) {
        std::string o(s);
        for (auto& c : o) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return o;
    };
    const std::string t = low(text), v = low(value);
    for (std::size_t i = 0; i + 8 <= v.size(); ++i) {
        const std::string part = v.substr(i, 8);
        if (part.find(' ') == std::string::npos && t.find(part) != std::string::npos) return true;
    }
    return false;
}

}  // namespace mgtest
