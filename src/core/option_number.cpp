#include "midigenesis/core/option_number.h"

#include <cerrno>
#include <charconv>
#include <cmath>
#include <cstdlib>

namespace mg {

std::optional<double> parseNumber(const std::string& text) {
    if (text.empty()) return std::nullopt;
    // Only plain decimal syntax: sign, digits, point, exponent (no spaces, hex, inf or nan words).
    for (char c : text)
        if (!((c >= '0' && c <= '9') || c == '.' || c == '-' || c == '+' || c == 'e' || c == 'E')) return std::nullopt;
    errno = 0;
    char* end = nullptr;
    const double v = std::strtod(text.c_str(), &end);
    if (end != text.c_str() + text.size() || errno == ERANGE || !std::isfinite(v)) return std::nullopt;
    return v;
}

namespace {

// The text without blanks and line ends around it: "$(cat seed.txt)" of a Windows text file ends in a carriage return.
std::string bare(const std::string& text) {
    const auto from = text.find_first_not_of(" \t\r\n"), to = text.find_last_not_of(" \t\r\n");
    return from == std::string::npos ? std::string() : text.substr(from, to - from + 1);
}

// Everything the programs read before with a clear meaning ("+7", " 7", "0x78", "9e1"); refused when a part is left over.
std::optional<double> wholeText(const std::string& given) {
    const std::string text = bare(given);
    if (text.empty()) return std::nullopt;
    errno = 0;
    char* end = nullptr;
    const double v = std::strtod(text.c_str(), &end);
    if (end != text.c_str() + text.size() || errno == ERANGE || !std::isfinite(v)) return std::nullopt;
    return v;
}

}  // namespace

Result<double> readNumber(const std::string& option, const std::string& text) {
    if (const auto v = wholeText(text)) return *v;
    return Result<double>::fail("cli.usage", option + " must be a number, with a point before decimals (got '" + text + "')");
}

Result<double> readNumberFromZero(const std::string& option, const std::string& text) {
    if (const auto v = wholeText(text); v && *v >= 0) return *v;
    return Result<double>::fail("cli.usage", option + " must be a number from 0, with a point before decimals (got '" + text + "')");
}

Result<std::uint64_t> readWhole(const std::string& option, const std::string& text, std::uint64_t lowest, std::uint64_t highest) {
    std::uint64_t v = 0;
    std::string digits = bare(text);
    if (!digits.empty() && digits.front() == '+') digits.erase(0, 1);
    // Ruling 335: "2.0" is the whole number 2; "2.5" keeps its part after the point and is refused.
    if (const auto point = digits.find('.'); point != std::string::npos && point > 0 && digits.find_first_not_of('0', point + 1) == std::string::npos)
        digits.erase(point);
    // from_chars takes no sign for an unsigned number, and reports one that is too large.
    const auto [end, ec] = std::from_chars(digits.data(), digits.data() + digits.size(), v);
    if (ec == std::errc() && end == digits.data() + digits.size() && v >= lowest && v <= highest) return v;
    return Result<std::uint64_t>::fail("cli.usage", option + " must be a whole number from " + std::to_string(lowest) + " to " +
                                                        std::to_string(highest) + " (got '" + text + "')");
}

}  // namespace mg
