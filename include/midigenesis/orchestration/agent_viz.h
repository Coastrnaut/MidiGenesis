#pragma once
// Agent contribution visualization, shared cues (MG-467..MG-471). Contract: specs/467-mg-467-role-catalog-view/contracts/
// role-catalog.md (cue table). Every status the agent views show is carried by a word and a symbol in addition to a
// colour (WCAG 2.2 SC 1.4.1), and the colour is a named MG-312 design token of the current theme (light, dark,
// high-contrast), read from the token file embedded in the build. Views show stored states and exact counts only:
// `containsPercentOrEstimate` is the shared guard the tests run over every text they produce. Part of mg_core: no Qt.
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace mg::orch {

struct VizCue {
    std::string_view word;        // the status word shown and spoken, e.g. "assigned"
    std::string_view symbol;      // UTF-8 glyph shown before the word (never the only cue)
    std::string_view colorToken;  // MG-312 theme colour name, e.g. "statusAccepted"
    std::string_view icon;        // MG-312 icon id or "" (icons never carry meaning alone)
};

// Cue of a status word (role catalog, task states, progress map, provenance kinds). Unknown words get the "unknown"
// cue (symbol "?", statusUncertain) with the word itself kept by the caller.
VizCue vizCue(std::string_view word);
// Every word of the cue table, table order (tests check that no two words share a symbol).
std::vector<std::string_view> vizCueWords();
// "#RRGGBB" of `token` in theme "light" | "dark" | "high-contrast" of the embedded design tokens; nullopt when the
// theme or token does not exist.
std::optional<std::string> vizThemeColor(std::string_view theme, std::string_view token);
// True when `text` holds a percent sign, a "% done"-style figure or an estimate word ("ETA", "remaining", "estimated
// time", "almost done"). Shared test guard: agent views never show fake progress.
bool containsPercentOrEstimate(std::string_view text);

}  // namespace mg::orch
