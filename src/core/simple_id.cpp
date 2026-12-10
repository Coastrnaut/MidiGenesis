// MG-1032 simple ids: explicit ASCII grammars instead of regular expressions (see simple_id.h).
#include "midigenesis/core/simple_id.h"

#include <cstdio>
#include <string>

#include "midigenesis/core/errors.h"

namespace mg::ids {

namespace {

bool lowerHex(char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); }
bool asciiDigit(char c) { return c >= '0' && c <= '9'; }

std::string printable(std::string_view s) {
    constexpr std::size_t kMaxShown = 64;
    std::string out;
    for (std::size_t i = 0; i < s.size() && i < kMaxShown; ++i) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 0x20 || c >= 0x7f || c == '\\') {
            char b[8];
            std::snprintf(b, sizeof b, "\\x%02X", c);
            out += b;
        } else {
            out += static_cast<char>(c);
        }
    }
    if (s.size() > kMaxShown) out += "...";
    return out;
}

Result<std::uint64_t> malformed(std::string_view what, std::string_view s, const std::string& reason) {
    return err::makeError(err::kIdMalformed, std::string(what) + " '" + printable(s) + "': " + reason);
}

}  // namespace

namespace {
Result<std::uint64_t> parseNamed(std::string_view what, std::string_view s, std::string_view prefix, int minDigits, int maxDigits) {
    if (s.empty()) return malformed(what, s, "empty");
    if (s.substr(0, prefix.size()) != prefix) return malformed(what, s, "expected prefix '" + std::string(prefix) + "'");
    const std::string_view digits = s.substr(prefix.size());
    for (std::size_t i = 0; i < digits.size(); ++i)
        if (!asciiDigit(digits[i]))
            return malformed(what, s, "character at byte " + std::to_string(prefix.size() + i) + " is not an ASCII digit");
    const int n = static_cast<int>(digits.size());
    if (n < minDigits || n > maxDigits)
        return malformed(what, s, minDigits == maxDigits ? "expected " + std::to_string(minDigits) + " digits"
                                                         : "expected " + std::to_string(minDigits) + ".." + std::to_string(maxDigits) + " digits");
    if (n > minDigits && digits.front() == '0') return malformed(what, s, "leading zero");
    if (n > 19) return malformed(what, s, "out of range");
    std::uint64_t v = 0;
    for (const char c : digits) {
        const std::uint64_t d = static_cast<std::uint64_t>(c - '0');
        if (v > (UINT64_MAX - d) / 10) return malformed(what, s, "out of range");
        v = v * 10 + d;
    }
    return v;
}
}  // namespace

bool isLowerHex(std::string_view s, std::size_t digits) {
    if (s.size() != digits) return false;
    for (const char c : s)
        if (!lowerHex(c)) return false;
    return true;
}

bool isPrefixedHex(std::string_view s, std::string_view prefix, std::size_t digits) {
    return s.size() == prefix.size() + digits && s.substr(0, prefix.size()) == prefix && isLowerHex(s.substr(prefix.size()), digits);
}

bool isSimpleName(std::string_view s, std::size_t maxLen) {
    if (s.empty() || s.size() > maxLen) return false;
    auto lowerAlnum = [](char c) { return (c >= 'a' && c <= 'z') || asciiDigit(c); };
    if (!lowerAlnum(s.front())) return false;
    for (std::size_t i = 0; i < s.size(); ++i) {
        const char c = s[i];
        if (!lowerAlnum(c) && c != '-' && c != '_' && c != '.') return false;
        if (c == '.' && i + 1 < s.size() && s[i + 1] == '.') return false;
    }
    return true;
}

bool hasPathSyntax(std::string_view s) {
    return s.find('/') != std::string_view::npos || s.find('\\') != std::string_view::npos ||
           s.find("..") != std::string_view::npos || s.find(':') != std::string_view::npos;
}

Result<std::uint64_t> parseNumbered(std::string_view s, std::string_view prefix, int minDigits, int maxDigits) {
    return parseNamed("'" + std::string(prefix) + "' id", s, prefix, minDigits, maxDigits);
}
Result<std::uint64_t> parseFeatureId(std::string_view s) { return parseNamed("feature id", s, "MG-", 3, 18); }
Result<std::uint64_t> parseExperimentId(std::string_view s) { return parseNamed("experiment id", s, "E", 2, 3); }

}  // namespace mg::ids
