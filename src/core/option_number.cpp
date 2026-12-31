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

Result<double> readNumber(const std::string& option, const std::string& text) {
    if (const auto v = parseNumber(text)) return *v;
    return Result<double>::fail("cli.usage", option + " must be a number, with a point before decimals (got '" + text + "')");
}

Result<double> readNumberFromZero(const std::string& option, const std::string& text) {
    if (const auto v = parseNumber(text); v && *v >= 0) return *v;
    return Result<double>::fail("cli.usage", option + " must be a number from 0, with a point before decimals (got '" + text + "')");
}

Result<std::uint64_t> readWhole(const std::string& option, const std::string& text, std::uint64_t lowest, std::uint64_t highest) {
    std::uint64_t v = 0;
    // from_chars takes no blank and no sign for an unsigned number, and reports one that is too large.
    const auto [end, ec] = std::from_chars(text.data(), text.data() + text.size(), v);
    if (ec == std::errc() && end == text.data() + text.size() && v >= lowest && v <= highest) return v;
    return Result<std::uint64_t>::fail("cli.usage", option + " must be a whole number from " + std::to_string(lowest) + " to " +
                                                        std::to_string(highest) + " (got '" + text + "')");
}

}  // namespace mg
