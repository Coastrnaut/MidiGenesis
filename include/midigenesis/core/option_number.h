#pragma once
// MG-4870: the one reader of a number typed as a command option. The whole text is the number, or it is refused: a comma, a
// blank, a unit or an exponent where a whole number is wanted never leaves a part of the text as the value. Pure C++20, no Qt.
#include <cstdint>
#include <limits>
#include <optional>
#include <string>

#include "midigenesis/core/result.h"

namespace mg {

// A complete finite decimal number (optional sign, digits, point, exponent); nothing before or after it.
std::optional<double> parseNumber(const std::string& text);

// `option` is the name as typed ("--tempo"). The refusals have the code "cli.usage" and read "--tempo must be a number, with
// a point before decimals (got '120,5')" and "--seed must be a whole number from 0 to 9 (got '1,500')".
Result<double> readNumber(const std::string& option, const std::string& text);
Result<double> readNumberFromZero(const std::string& option, const std::string& text);  // the same, not below 0
// Decimal digits only.
Result<std::uint64_t> readWhole(const std::string& option, const std::string& text, std::uint64_t lowest = 0,
                                std::uint64_t highest = std::numeric_limits<std::uint64_t>::max());

}  // namespace mg
