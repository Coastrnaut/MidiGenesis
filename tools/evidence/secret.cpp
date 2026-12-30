// See secret.h.
#include "secret.h"

#include <cctype>
#include <regex>

namespace mgevidence {

std::optional<std::size_t> secretLike(const std::vector<std::string>& argv) {
    static const std::regex text[] = {std::regex("sk-ant-"), std::regex("sk-[A-Za-z0-9_-]{20,}"),
                                      std::regex(R"(\bbearer\s+\S)", std::regex::icase), std::regex("AKIA[A-Z0-9]{16}")};
    static const std::regex option("(^|-)(key|token|password|secret)$", std::regex::icase);
    static const std::regex run("[A-Za-z0-9+=_-]{40,}");
    static const std::regex hex("[0-9a-f]{40}|[0-9a-f]{64}");
    static const std::regex upper("[A-Z]"), lower("[a-z]"), digit("[0-9]");
    for (std::size_t i = 0; i < argv.size(); ++i) {
        const std::string& t = argv[i];
        for (const auto& p : text)
            if (std::regex_search(t, p)) return i;
        if (i > 0 && argv[i - 1].rfind("--", 0) == 0 && std::regex_search(argv[i - 1].substr(2), option)) return i;
        for (std::sregex_iterator it(t.begin(), t.end(), run), end; it != end; ++it) {
            const std::string r = it->str();
            if (std::regex_match(r, hex)) continue;
            if (std::regex_search(r, upper) && std::regex_search(r, lower) && std::regex_search(r, digit)) return i;
        }
    }
    return std::nullopt;
}

namespace {

bool alnum(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0; }
bool runChar(char c) { return alnum(c) || c == '+' || c == '=' || c == '_' || c == '-'; }
bool skChar(char c) { return alnum(c) || c == '_' || c == '-'; }
bool space(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' || c == '\v'; }
char low(char c) { return static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }

bool lowerHexDigest(std::string_view r) {
    if (r.size() != 40 && r.size() != 64) return false;
    for (char c : r)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}

bool endsWithNoCase(std::string_view s, std::string_view tail) {
    if (s.size() < tail.size()) return false;
    for (std::size_t i = 0; i < tail.size(); ++i)
        if (low(s[s.size() - tail.size() + i]) != tail[i]) return false;
    return true;
}

// sk-ant-, sk- + 20 [A-Za-z0-9_-], "bearer" + space + a non-space (word start, any case), AKIA + 16 [A-Z0-9].
bool wordPattern(std::string_view t) {
    for (std::size_t i = 0; i < t.size(); ++i) {
        if (t.compare(i, 7, "sk-ant-") == 0) return true;
        if (t.compare(i, 3, "sk-") == 0) {
            std::size_t n = 0;
            while (i + 3 + n < t.size() && skChar(t[i + 3 + n])) ++n;
            if (n >= 20) return true;
        }
        if (i + 6 <= t.size() && (i == 0 || !(alnum(t[i - 1]) || t[i - 1] == '_'))) {
            bool bearer = true;
            for (std::size_t k = 0; k < 6; ++k)
                if (low(t[i + k]) != "bearer"[k]) bearer = false;
            if (bearer) {
                std::size_t j = i + 6, sp = 0;
                while (j < t.size() && space(t[j])) ++j, ++sp;
                if (sp > 0 && j < t.size()) return true;
            }
        }
        if (t.compare(i, 4, "AKIA") == 0 && i + 20 <= t.size()) {
            bool ok = true;
            for (std::size_t k = 4; k < 20; ++k) {
                const char c = t[i + k];
                if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))) ok = false;
            }
            if (ok) return true;
        }
    }
    return false;
}

// A run of 40+ [A-Za-z0-9+=_-] holding an upper-case letter, a lower-case letter and a digit, not a hex digest.
bool mixedRun(std::string_view t) {
    for (std::size_t i = 0; i < t.size();) {
        if (!runChar(t[i])) {
            ++i;
            continue;
        }
        std::size_t j = i;
        while (j < t.size() && runChar(t[j])) ++j;
        const std::string_view r = t.substr(i, j - i);
        if (r.size() >= 40 && !lowerHexDigest(r)) {
            bool up = false, lo = false, dg = false;
            for (char c : r) {
                up = up || (c >= 'A' && c <= 'Z');
                lo = lo || (c >= 'a' && c <= 'z');
                dg = dg || (c >= '0' && c <= '9');
            }
            if (up && lo && dg) return true;
        }
        i = j;
    }
    return false;
}

// `"<name>": "<value>"` (either quote), `<name>=<value>` or `<name>: <value>` with a name ending in key, token, password or secret and a
// string value of 8+ characters that is not a hex digest. Numbers, booleans and null are not string values.
bool namedValue(std::string_view t) {
    for (std::size_t i = 0; i < t.size(); ++i) {
        if (t[i] != '=' && t[i] != ':') continue;
        std::size_t e = i;  // the name ends before e (skip a closing quote and spaces)
        while (e > 0 && space(t[e - 1])) --e;
        const bool quotedName = e > 0 && (t[e - 1] == '"' || t[e - 1] == '\'');
        if (quotedName) --e;
        std::size_t b = e;
        while (b > 0 && (skChar(t[b - 1]) || t[b - 1] == '.')) --b;
        const std::string_view name = t.substr(b, e - b);
        if (name.empty()) continue;
        if (!(endsWithNoCase(name, "key") || endsWithNoCase(name, "token") || endsWithNoCase(name, "password") ||
              endsWithNoCase(name, "secret")))
            continue;
        std::size_t v = i + 1;
        while (v < t.size() && space(t[v])) ++v;
        std::string value;
        if (v < t.size() && (t[v] == '{' || t[v] == '[')) continue;  // an object or list, not a string value
        if (v < t.size() && (t[v] == '"' || t[v] == '\'')) {
            const char q = t[v];
            std::size_t k = v + 1;
            while (k < t.size() && t[k] != q) {
                if (t[k] == '\\' && k + 1 < t.size()) ++k;
                value.push_back(t[k]);
                ++k;
            }
        } else {
            std::size_t k = v;
            while (k < t.size() && !space(t[k]) && t[k] != ',' && t[k] != ';' && t[k] != '&' && t[k] != '}' && t[k] != ']')
                value.push_back(t[k++]);
            if (value == "true" || value == "false" || value == "null") continue;
            bool number = !value.empty();
            for (char c : value)
                if (!((c >= '0' && c <= '9') || c == '.' || c == '-' || c == '+' || c == 'e' || c == 'E')) number = false;
            if (number) continue;
        }
        if (value.size() >= 8 && !lowerHexDigest(value)) return true;
    }
    return false;
}

}  // namespace

bool keyShapedText(std::string_view text) { return wordPattern(text); }

bool secretLikeText(std::string_view text) { return wordPattern(text) || mixedRun(text) || namedValue(text); }

}  // namespace mgevidence
