// MG-4310, MG-5030: the metre a request states in words, the one rule of every route from reading 4 on (internal to src/ai).
// The table of words and results: specs/4310-mg-4310-metre-in-words-is-read-or-warned/contracts/words.md.
#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <utility>

namespace mg::ai::detail {

struct MetreWords {
    std::optional<std::pair<int, int>> meter;
    std::string text;            // the words that gave the metre, as written
    bool genreWord = false;      // "waltz"
    std::string unread;          // the first words that speak of a metre but give none, as written ("in seven")
    std::string refused;         // "not a waltz"
    std::size_t refusedAt = 0;   // where `refused` starts
};
MetreWords metreWords(const std::string& prompt);

// Whether a fraction with upper number 1 that ends at `end` is a metre: "time", "metre", "meter" or "signature" follows directly
// and no "feel" after it ("in 1/4 time", not "1/16 synth line" and not "1/2 time feel").
bool oneBeatMetreAt(const std::string& prompt, std::size_t end);

}  // namespace mg::ai::detail
