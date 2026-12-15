#pragma once
// MG-3594 (design v2 F5): the MG Chart format preview, diff only. On request it names each non-canonical reading of a
// chart (the funk builder's three lenient readings and two whitespace normalisations), builds the canonical text by
// replacing only those byte spans, and proves that the canonical text expands to the same score (design v2 equality:
// the canonical SMF listing mid-canon/1 plus the score's note event IDs). A change that would alter the music is a
// proposal, never applied. Nothing is written: the result is a change list, a unified diff and two hashes. One
// implementation for the core, `studio chart format` and MCP `chart.format_preview` (toJson). Qt-free, offline, no file
// access. Diagnostics, codes and the blocking answer are F1 chart_check's (MG-3593), never redefined here.
// Spec: specs/3594-mg-3594-chart-format-preview/.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_check.h"

namespace mg::chart {

// A change of the rules gets a new version (FR-004).
inline constexpr const char* kFormatRules = "mgchart-format/1";
inline constexpr const char* kFormatSchema = "mg.chart.format/1";

struct FormatChange {
    int line = 0;    // from 1
    int col = 0;     // byte column from 1 (MG-3570 spans)
    int endCol = 0;  // exclusive
    std::string kind;     // normalisation | variant | kept | proposal
    std::string rule;     // funk.n_bracket_chord/1 | funk.m_mark_after_length/1 | funk.drum_o/1 | text.trailing_space/1 | text.inner_space/1
    std::string oldText;  // exact bytes
    std::string newText;  // empty for kept
    std::string reason;   // proposals only: mark_ignored_by_builder | expansion_changed
    std::string effect;   // proposals only: one plain sentence
};

struct FormatPreview {
    Dialect dialect = Dialect::Industrial;
    std::string verdict = "refused";  // identical | refused
    std::string sourceSha256, formattedSha256;
    std::vector<FormatChange> changes;  // sorted by line, then column
    std::string diff;                   // unified diff source -> formatted ("" when equal)
    std::string formatted;              // the formatted text (equals the source when no change applies); not in toJson
    ChartCheck check;                   // F1's check of the source: its findings are the preview's diagnostics
    std::vector<std::string> refusals;  // F1 error codes, chart.format.nothing, chart.format.encoding
};

// Never fails for chart content: refusals are a verdict. Errors only for internal faults.
Result<FormatPreview> previewFormat(std::string_view text, Dialect dialect);
// The mg.chart.format/1 object all three surfaces return.
Json toJson(const FormatPreview& preview);

namespace detail {
// Test seam (US2 scenario 2): `planted` candidate changes (kind normalisation or variant) are proved like the rules'
// own; a planted rewrite that alters the score must come back as a proposal (expansion_changed). Not a surface.
Result<FormatPreview> previewFormatPlanted(std::string_view text, Dialect dialect, const std::vector<FormatChange>& planted);
}  // namespace detail

}  // namespace mg::chart
