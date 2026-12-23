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

// MG-4134 (request reading 3): the spoken tempo form "one forty" (a ones word one..nine, a space or a hyphen, then a number
// from ten to ninety-nine in words) as ones x 100 + the rest = 140; every other form as readNumberWords. The caller checks
// that a tempo unit follows. "a hundred [and] N" is 100 + N (and "a hundred" 100).
std::optional<std::pair<double, std::size_t>> readSpokenTempoWords(std::string_view text, std::size_t i);

}  // namespace mg::ai
