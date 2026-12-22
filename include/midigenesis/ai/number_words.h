#pragma once
// MG-3329: an English number in words, in the MG-886 forms. The prompt reader (ai.h) and the brief reader
// (composer/brief.h) both call this one function, so they read the same words (as beat_unit.h does for MG-1408).
#include <cstddef>
#include <optional>
#include <string_view>
#include <utility>

namespace mg::ai {

// An English number in words at i, 1..999 ("ninety", "fifty-four", "one hundred fifty-four", "two hundred and ten";
// case-insensitive whole words); the value and the index after it, or nothing.
std::optional<std::pair<double, std::size_t>> readNumberWords(std::string_view text, std::size_t i);

}  // namespace mg::ai
