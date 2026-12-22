#pragma once
// MG-634: deterministic prompt-word -> preset alias table with an announced fallback (research EP-13). Qt-free, pure.
//
// Normalisation: ASCII lowercase; '&' becomes 'n' ("r&b" -> "rnb", "drum & bass" -> "drum n bass"); every other byte
// that is not [a-z0-9] separates words. A phrase matches a run of whole prompt words. The phrase starting at the
// earliest word wins; at the same start the phrase with more words wins. Every other matched preset is reported as
// "also matched". When nothing matches, the fallback preset is used and the announcement says so (never silent).
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace mg::gen {

inline constexpr const char* kPromptFallbackPreset = "progressive_trance";

struct PresetAlias {
    std::string phrase;  // normalised words joined by one space; unique in the table
    std::string preset;  // catalogued preset id
    std::string origin;  // "id", "name" or "synonym"
};

struct PresetResolution {
    std::string preset;         // chosen preset (matched or fallback); always catalogued
    std::string matchedPhrase;  // empty iff fallback
    std::size_t wordIndex = 0;  // start word of the match
    bool fallback = false;
    std::vector<std::string> alsoMatched;  // distinct presets, first-appearance order, never `preset`
    std::string announcement;              // always non-empty
    // MG-3743: on a fallback only, the first genre word of the prompt that names no preset (from a fixed, documented
    // list), the catalogued presets suggested for it, and the later such words. Empty when no listed word appears.
    std::string unmatchedGenre;
    std::vector<std::string> suggestions;
    std::vector<std::string> otherUnmatched;
};

// Normalised words of `text` joined by single spaces.
std::string normalizePromptWords(std::string_view text);
// The alias table, sorted by phrase: every preset id and display name plus curated synonyms.
const std::vector<PresetAlias>& presetAliases();
// Resolve the genre of a prompt.
PresetResolution resolvePromptPreset(std::string_view prompt);
// MG-1442: the genre profiles whose id, name or prompt word contains `text` ("Lo-Fi", "lofi" and "lo fi" are the same
// text; empty = every profile) and whose metre is `meter` (as written: 6/8 is not 3/4), in the order of the full list.
std::vector<std::string> findPresetIds(std::string_view text, std::optional<std::pair<int, int>> meter);
// MG-3841: the cultural-scope statement of the prompt words (one fixed paragraph): what the alias table covers and what
// happens to every other word. Shown by `midigenesis aliases --scope` and on the generated alias page.
std::string_view promptWordScope();

}  // namespace mg::gen
