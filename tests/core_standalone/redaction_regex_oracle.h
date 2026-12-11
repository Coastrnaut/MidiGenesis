#pragma once
// MG-1031 test-only oracle: the retired regular-expression redaction, kept verbatim so core.redaction_parity can show
// the boundary secret scanner removes at least everything the old code removed. Three functions:
//   oracle::redactText     the redactText of src/ai/consent/privacy.cpp before MG-1031 (listed and session secrets, the
//                          eleven std::regex passes, the MG-488 long-run fallback and the withheld text, personal terms)
//   oracle::maskConnect    the redactKey of src/ai/provider/claude_connect.cpp before MG-1031
//   oracle::maskCredential the token rules of redactSecrets in src/qt/credentials.cpp before MG-1031 (QRegularExpression
//                          there; std::regex with icase here, on UTF-8; identical for the ASCII rules they use)
// Never used by product code. Patterns and pass order are copied unchanged from base 74acb434b.
#include <algorithm>
#include <cctype>
#include <optional>
#include <regex>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/core/platform.h"

namespace oracle {

namespace detail {
using std::regex;
inline const auto kIcase = std::regex::ECMAScript | std::regex::icase;

inline std::string replaceAll(const std::string& in, const regex& re, const char* placeholder, int* count, int keep = 0) {
    std::string out;
    out.reserve(in.size());
    auto begin = std::sregex_iterator(in.begin(), in.end(), re);
    std::size_t last = 0;
    for (auto it = begin; it != std::sregex_iterator(); ++it) {
        const auto& m = *it;
        out.append(in, last, static_cast<std::size_t>(m.position(0)) - last);
        if (keep > 0) out += m.str(keep);
        out += placeholder;
        last = static_cast<std::size_t>(m.position(0) + m.length(0));
        if (count) ++*count;
    }
    out.append(in, last, std::string::npos);
    return out;
}

inline bool wordChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; }

inline std::string replaceTerm(const std::string& in, const std::string& term, int* count) {
    if (term.size() < 3) return in;
    std::string lowerIn(in), lowerTerm(term);
    std::transform(lowerIn.begin(), lowerIn.end(), lowerIn.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    std::transform(lowerTerm.begin(), lowerTerm.end(), lowerTerm.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    std::string out;
    std::size_t pos = 0, last = 0;
    while ((pos = lowerIn.find(lowerTerm, pos)) != std::string::npos) {
        const bool startOk = pos == 0 || !wordChar(in[pos - 1]);
        const bool endOk = pos + term.size() >= in.size() || !wordChar(in[pos + term.size()]);
        if (startOk && endOk) {
            out.append(in, last, pos - last);
            out += "[personal]";
            last = pos + term.size();
            ++*count;
        }
        pos += term.size();
    }
    out.append(in, last, std::string::npos);
    return out;
}

constexpr std::size_t kMaxRedactableRun = 256;
inline bool runSeparator(unsigned char ch) {
    return std::isspace(ch) || ch == '"' || ch == '\'' || ch == '<' || ch == '>' || ch == '|' || ch == ',' || ch == ';';
}
inline std::size_t longestRun(const std::string& t) {
    std::size_t best = 0, run = 0;
    for (const char c : t) {
        run = runSeparator(static_cast<unsigned char>(c)) ? 0 : run + 1;
        if (run > best) best = run;
    }
    return best;
}

inline std::string regexPasses(std::string t, mg::ai::RedactionReport& r) {
    static const regex skAnt(R"(sk-ant-[A-Za-z0-9_\-]{8,})");
    static const regex bearer(R"(Bearer\s+[A-Za-z0-9._~+/=\-]{8,})", kIcase);
    static const regex apiKey(R"((x-)?api[_\-]?key\s*[=:]\s*[^\s,;"']+)", kIcase);
    static const regex jsonCredential(
        R"re(("(?:x-api-key|api[_\-]?key|access_token|refresh_token|auth_token|api_token|id_token|bearer_token|session_token|password|passwd|secret|client_secret|authorization)"\s*:\s*)(?!"\[secret\]")"(?:[^"\\]|\\.)*")re",
        kIcase);
    static const regex thirdPartyKey(
        R"((^|[^A-Za-z0-9_\-])(sk-[A-Za-z0-9_\-]{20,}|gh[pousr]_[A-Za-z0-9]{20,}|AKIA[0-9A-Z]{16}|xox[abprs]-[A-Za-z0-9\-]{10,}))");
    t = replaceAll(t, jsonCredential, "\"[secret]\"", &r.secrets, 1);
    t = replaceAll(t, skAnt, "[secret]", &r.secrets);
    t = replaceAll(t, thirdPartyKey, "[secret]", &r.secrets, 1);
    t = replaceAll(t, bearer, "[secret]", &r.secrets);
    t = replaceAll(t, apiKey, "[secret]", &r.secrets);
    static const regex email(R"([A-Za-z0-9._%+\-]+@[A-Za-z0-9.\-]+\.[A-Za-z]{2,})");
    t = replaceAll(t, email, "[email]", &r.emails);
    static const regex fileUrl(R"(file:/{2,3}[^\s"'<>|]*)", kIcase);
    static const regex unc(R"(\\\\[A-Za-z0-9._$\-]+\\[^\s"'<>|]*)");
    static const regex drive(R"((^|[^A-Za-z0-9_])[A-Za-z]:[\\/][^\s"'<>|]*)");
    static const regex home(R"((^|[\s(\[{"'=,:;])(~/[^\s"'<>|]*|/(home|Users|root|tmp|var|mnt|opt|etc|srv|media)(/[^\s"'<>|]*)?))");
    static const regex absUnix(R"((^|[\s(\[{"'=,:;])/[A-Za-z0-9._\-]+/[A-Za-z0-9._\-]+[^\s"'<>|]*)");
    t = replaceAll(t, fileUrl, "[path]", &r.paths);
    t = replaceAll(t, unc, "[path]", &r.paths);
    t = replaceAll(t, drive, "[path]", &r.paths, 1);
    t = replaceAll(t, home, "[path]", &r.paths, 1);
    t = replaceAll(t, absUnix, "[path]", &r.paths, 1);
    return t;
}

// One attempt: nullopt on regex_error (Windows) or where the POSIX build took the long-run route (longest run over
// 256 or text over 1 Mi characters). The oracle runs on the caller's stack: parity inputs are short.
inline std::optional<std::string> attempt(const std::string& t, mg::ai::RedactionReport& r) {
    if constexpr (!mg::platform::kRegexBoundsItsComplexity) {
        if (longestRun(t) > kMaxRedactableRun || t.size() > (std::size_t(1) << 20)) return std::nullopt;
    }
    try {
        return regexPasses(t, r);
    } catch (const std::regex_error&) {
        return std::nullopt;
    }
}
}  // namespace detail

inline std::string redactText(std::string_view text, const mg::ai::PrivacyPolicy& p, mg::ai::RedactionReport* report = nullptr) {
    using namespace detail;
    mg::ai::RedactionReport r;
    r.charsBefore = text.size();
    std::string s(text);
    std::vector<std::string> all = p.secrets;
    for (auto& k : mg::ai::sessionSecrets()) all.push_back(std::move(k));
    for (const auto& secret : all) {
        if (secret.size() < 4) continue;
        std::size_t pos = 0;
        while ((pos = s.find(secret, pos)) != std::string::npos) {
            s.replace(pos, secret.size(), "[secret]");
            ++r.secrets;
            pos += 8;
        }
    }
    const mg::ai::RedactionReport beforeRegex = r;
    if (auto first = attempt(s, r)) {
        s = std::move(*first);
    } else {
        r = beforeRegex;
        std::string shortened;
        std::size_t run = 0, runStart = 0;
        auto flush = [&] {
            if (run > kMaxRedactableRun) {
                shortened += "[long token]";
                ++r.secrets;
            } else {
                shortened.append(s, runStart, run);
            }
        };
        for (std::size_t i = 0; i < s.size(); ++i) {
            const unsigned char ch = static_cast<unsigned char>(s[i]);
            if (runSeparator(ch)) {
                if (run) flush();
                run = 0;
                shortened += s[i];
            } else {
                if (!run) runStart = i;
                ++run;
            }
        }
        if (run) flush();
        if (auto second = attempt(shortened, r)) {
            s = std::move(*second);
        } else {
            r = beforeRegex;
            s = "[text withheld: it could not be checked for private data]";
            ++r.secrets;
        }
    }
    for (const auto& term : p.personalTerms) s = replaceTerm(s, term, &r.personal);
    r.charsAfter = s.size();
    if (report) *report += r;
    return s;
}

// redactKey of src/ai/provider/claude_connect.cpp before MG-1031.
inline std::string maskConnect(std::string text, std::string_view key) {
    auto isSpace = [](char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' || c == '\v'; };
    auto lower = [](std::string s) {
        for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return s;
    };
    while (!key.empty() && isSpace(key.front())) key.remove_prefix(1);
    while (!key.empty() && isSpace(key.back())) key.remove_suffix(1);
    const std::string marker = "[REDACTED]";
    const auto k = key;
    if (!k.empty()) {
        for (std::size_t pos = text.find(k); pos != std::string::npos; pos = text.find(k, pos + marker.size())) text.replace(pos, k.size(), marker);
    }
    auto tokenEnd = [&](std::size_t from) {
        std::size_t e = from;
        while (e < text.size() && !isSpace(text[e]) && text[e] != '"' && text[e] != '\'' && text[e] != ',' && text[e] != '}') ++e;
        return e;
    };
    for (std::size_t pos = text.find("sk-ant-"); pos != std::string::npos; pos = text.find("sk-ant-", pos + marker.size())) {
        text.replace(pos, tokenEnd(pos) - pos, marker);
    }
    std::string low = lower(text);
    for (std::size_t pos = low.find("bearer "); pos != std::string::npos; pos = low.find("bearer ", pos + 7)) {
        const std::size_t start = pos + 7;
        const std::size_t end = tokenEnd(start);
        if (end > start && text.compare(start, end - start, marker) != 0) {
            text.replace(start, end - start, marker);
            low = lower(text);
        }
    }
    return text;
}

// The rules of redactSecrets (src/qt/credentials.cpp) before MG-1031, on UTF-8: listed values (trimmed, >= 4) and
// session secrets, then sk-ant-, bearer and x-api-key.
inline std::string maskCredential(std::string out, const std::vector<std::string>& secrets) {
    const std::string marker = "[REDACTED]";
    auto replaceAllPlain = [&](const std::string& what) {
        if (what.empty()) return;
        for (std::size_t pos = out.find(what); pos != std::string::npos; pos = out.find(what, pos + marker.size())) out.replace(pos, what.size(), marker);
    };
    auto trimmed = [](std::string s) {
        auto sp = [](char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' || c == '\v'; };
        while (!s.empty() && sp(s.front())) s.erase(s.begin());
        while (!s.empty() && sp(s.back())) s.pop_back();
        return s;
    };
    for (const auto& s : secrets)
        if (trimmed(s).size() >= 4) replaceAllPlain(trimmed(s));
    for (const auto& s : mg::ai::sessionSecrets()) replaceAllPlain(s);
    static const std::regex keyLike(R"(sk-ant-[A-Za-z0-9_\-]{4,})");
    static const std::regex bearer(R"((bearer\s+)[^\s"',;]+)", detail::kIcase);
    static const std::regex apiKeyHeader(R"((x-api-key\s*[:=]\s*)[^\s"',;]+)", detail::kIcase);
    out = detail::replaceAll(out, keyLike, "[REDACTED]", nullptr);
    out = detail::replaceAll(out, bearer, "[REDACTED]", nullptr, 1);
    out = detail::replaceAll(out, apiKeyHeader, "[REDACTED]", nullptr, 1);
    return out;
}

}  // namespace oracle
