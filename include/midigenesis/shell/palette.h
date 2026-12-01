#pragma once
// Studio 2.0 command palette search (MG-401). Qt-free, network-free (mg_core).
// Contract: specs/401-mg-401-command-palette/contracts/palette-contract.md.
//
// Entries are the window's commands (the MG-527 keyboard action map's window commands plus the studio2 shell commands),
// built by the studio at open time with their current availability. searchPalette() ranks them deterministically for a
// query (label, music-term aliases, menu path, in-order letters); available entries always come before unavailable
// ones. Nothing is stored: no history, no usage ranking.
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace mg::shell {

struct PaletteEntry {
    std::string id;        // command id (action object name), e.g. "actionUndo"
    std::string label;     // "Undo"
    std::string menuPath;  // "Edit > Undo"
    std::string keyPath;   // "Ctrl+Z or Alt+E, U"
    std::vector<std::string> aliases;
    bool available = true;
    std::string reason;    // why not available (empty when available)
    std::size_t order = 0; // menu order
};

enum class MatchField : std::uint8_t { All, Label, Alias, Menu, Letters };
std::string_view matchFieldId(MatchField f);  // all | label | alias | menu | letters

struct PaletteMatch {
    std::size_t index = 0;  // into the entries
    int score = 0;
    MatchField field = MatchField::All;
};

inline constexpr int kScoreExact = 1000;
inline constexpr int kScoreLabelPrefix = 800;
inline constexpr int kScoreWordPrefix = 600;
inline constexpr int kScoreAliasExact = 550;
inline constexpr int kScoreAliasPrefix = 500;
inline constexpr int kScoreMenuWord = 400;
inline constexpr int kScoreLetters = 100;  // 100..199

// Score of one entry for a query (0 = no match; an empty query matches everything with score 1).
PaletteMatch scoreEntry(const PaletteEntry& e, std::string_view query);
// Matches ordered: available first, then score descending, then menu order.
std::vector<PaletteMatch> searchPalette(const std::vector<PaletteEntry>& entries, std::string_view query);

// Music-term and familiar-word aliases by command id (lowercase).
const std::map<std::string, std::vector<std::string>, std::less<>>& paletteAliases();
std::size_t paletteAliasTermCount();
// The aliases of `id` (empty when none).
std::vector<std::string> aliasesFor(std::string_view id);
// Menu text without access-key ampersands and a trailing "..." ("&Open..." -> "Open").
std::string cleanMenuText(std::string_view text);

}  // namespace mg::shell
