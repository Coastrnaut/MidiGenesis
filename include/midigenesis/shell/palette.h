#pragma once
// Studio 2.0 command palette search (MG-401). Qt-free, network-free (mg_core).
// Contract: specs/401-mg-401-command-palette/contracts/palette-contract.md.
//
// Entries are the window's commands (the MG-527 keyboard action map's window commands plus the studio2 shell commands),
// built by the studio at open time with their current availability. searchPalette() ranks them deterministically for a
// query (label, music-term aliases, menu path, in-order letters); available entries always come before unavailable
// ones. MG-2789: an optional PaletteHistory (recent ids and use counts, kept by the studio in its per-user settings and
// written only when an entry runs) adds recency and use ranking; with an empty history the order is the MG-401 order.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace mg::shell {

struct IaCatalogue;
struct IaItem;

// MG-598: what an entry opens. Commands run a window command; panels open a catalogued panel through the panel route;
// settings open a settings place through the settings route.
enum class PaletteKind : std::uint8_t { Command, Panel, Setting };
std::string_view paletteKindId(PaletteKind k);  // command | panel | setting

struct PaletteEntry {
    std::string id;        // command id (action object name), e.g. "actionUndo"
    std::string label;     // "Undo"
    std::string menuPath;  // "Edit > Undo"
    std::string keyPath;   // "Ctrl+Z or Alt+E, U"
    std::vector<std::string> aliases;
    bool available = true;
    std::string reason;    // why not available (empty when available)
    std::size_t order = 0; // menu order
    // MG-598 (catalogue palette; MG-401 entries keep the defaults: a command with no description).
    PaletteKind kind = PaletteKind::Command;
    std::string category;     // top menu name ("Edit"), "Open panel" or "Settings"
    std::string description;  // catalogue help text of the owner item (verbatim); empty when uncatalogued
    std::string catalogueId;  // owner item id ("action:actionUndo", "tab:dockComposer/approvals"); empty when uncatalogued
    std::string section;      // settings section id (Setting entries)
    std::vector<std::string> commandIds;  // inventory command ids this entry reaches
};

// A window command as the studio sees it at open time (from its QAction and the keyboard action map).
struct LiveCommand {
    std::string id;        // action object name
    std::string label;     // menu text without access keys
    std::string menuPath;  // "Edit > Undo"
    std::string topMenu;   // "Edit"
    std::string keyPath;   // keyboard path from the key map (may be empty)
    bool available = true;
    std::string reason;    // why not available
};

// The catalogue palette of one shell.
struct CataloguePalette {
    std::vector<PaletteEntry> entries;
    std::vector<std::string> missing;       // inventory commands of the shell no entry reaches
    std::vector<std::string> uncatalogued;  // live commands without a catalogue owner (listed without description)
};

inline constexpr std::string_view kCategoryPanel = "Open panel";
inline constexpr std::string_view kCategorySettings = "Settings";
inline constexpr int kScoreDescription = 300;

// Returns why a panel cannot be opened now ("" = it can).
using PanelReason = std::function<std::string(const IaItem&)>;

// Transient dialogs (QFileDialog, QMessageBox, QInputDialog items): never palette entries.
bool isTransientDialog(const IaItem& item);

// Builds the palette entries of `shell` from the catalogue and the live commands (contract "Building"):
// commands absorbed by their panel owner, settings-homed commands as Settings entries, one entry per panel and per
// non-transient settings dialog; `missing` lists unreachable inventory commands.
CataloguePalette buildCataloguePalette(const IaCatalogue& catalogue, std::string_view shell, const std::vector<LiveCommand>& live,
                                       const PanelReason& panelReason);

enum class MatchField : std::uint8_t { All, Label, Alias, Menu, Letters, Description };
std::string_view matchFieldId(MatchField f);  // all | label | alias | menu | letters | description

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

// MG-2789: what the person ran from the palette. Ids only (never song content).
inline constexpr std::size_t kPaletteRecentCap = 10;
inline constexpr int kPaletteUseCap = 9999;
inline constexpr std::size_t kPaletteUseIdCap = 200;
struct PaletteHistory {
    std::vector<std::string> recent;        // most recent first, unique, at most kPaletteRecentCap
    std::map<std::string, int, std::less<>> uses;  // 1..kPaletteUseCap, at most kPaletteUseIdCap ids
};
// Letters, digits and _:/.- only, not empty (entry and catalogue ids).
bool isPaletteHistoryId(std::string_view id);
// Moves `id` to the front of recent and counts one use; ids that fail isPaletteHistoryId are ignored.
void recordPaletteUse(PaletteHistory& h, std::string_view id);
// "v1;r=<id>,<id>;u=<id>:<n>,<id>:<n>"; decode returns an empty history for any invalid text.
std::string encodePaletteHistory(const PaletteHistory& h);
PaletteHistory decodePaletteHistory(std::string_view text);
// History-aware ranking (contract specs/2789-.../contracts/palette-history-contract.md). Empty query: available first,
// then recent order, then use count descending, then menu order. Non-empty query: available first, then score
// descending, then use count descending, then menu order.
std::vector<PaletteMatch> searchPalette(const std::vector<PaletteEntry>& entries, std::string_view query, const PaletteHistory& history);

// Music-term and familiar-word aliases by command id (lowercase).
const std::map<std::string, std::vector<std::string>, std::less<>>& paletteAliases();
std::size_t paletteAliasTermCount();
// The aliases of `id` (empty when none).
std::vector<std::string> aliasesFor(std::string_view id);
// MG-1650: one line naming an entry and exactly what Enter does: "<label> (<menu path>), keys <keys>|no keys: runs the
// command <id> | opens the panel <catalogue id> | opens the setting <section> (<catalogue id>)[; unavailable: <reason>]".
std::string paletteTargetText(const PaletteEntry& e);
// MG-2469: a palette list describes the song revision it was built at. Running an entry after the song moved on is
// refused (code palette.stale_revision): nothing runs, nothing is sent, and the studio rebuilds the list.
inline constexpr std::string_view kPaletteStaleCode = "palette.stale_revision";
struct PaletteRunRefusal {
    std::string code;
    std::string reason;  // "the song changed since this list was built (built at <A>, now <B>); the list was refreshed, choose again"
};
// nullopt when `builtAt` is empty (no song when built) or equal to `current`; otherwise the refusal (<B> "none" when
// `current` is empty).
std::optional<PaletteRunRefusal> paletteRunCheck(std::string_view builtAt, std::string_view current);
// Menu text without access-key ampersands and a trailing "..." ("&Open..." -> "Open").
std::string cleanMenuText(std::string_view text);

}  // namespace mg::shell
