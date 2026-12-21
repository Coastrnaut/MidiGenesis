#pragma once
// MG-1270: do the notes tagged with a theme really play it? For every recorded motif and every section the tagged notes
// are compared with the scale steps of the motif. `taggedRecurrence` is the share of sections holding a tagged note, the
// rule of the metric longform.theme_recurrence (which is unchanged); `realisedRecurrence` is the share of sections whose
// tagged notes play the theme. A section below kThemeRealisedShare gives one advisory finding `theme.not_realised`.
// MG-2589 separates the two kinds of recurrence the statements show: within-section repeats (statements beyond the first
// inside one section) and cross-section returns (sections holding a statement, after the first). Only intervals are compared, not rhythm. Not a quality judgement. Read-only, deterministic, offline, Qt-free. Contract:
// specs/1270-mg-1270-theme-check-verifies-that-tagged-notes-realise-the-theme/contracts/theme-check.md.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/findings.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kThemeCheckSchema = "mg.theme_check/1";
inline constexpr double kThemeRealisedShare = 0.5;  // a convention that leaves planned development unflagged; uncalibrated

struct ThemeSection {
    int section = 0;  // index into Composition::sections
    std::string label;
    int taggedNotes = 0;    // highest tagged note per onset and track
    int realisedNotes = 0;  // of these, notes inside a statement of the theme
    int statements = 0;
    double share = 0.0;
    bool realises = false;  // share >= kThemeRealisedShare
    int withinRepeats = 0;  // MG-2589: max(0, statements - 1)
};

struct ThemeResult {
    std::string theme;
    int themeNotes = 0;
    bool checkable = false;
    std::string reason;                  // why it is not checkable
    std::vector<ThemeSection> sections;  // sections holding a tagged note; empty when not checkable
    // MG-2589 (empty when not checkable): sum of the sections' withinRepeats; sections with two or more statements;
    // sections with a statement minus one (0 when none); returns / (song sections - 1), empty for a one-section song.
    std::optional<int> withinSectionRepeats;
    std::optional<int> sectionsWithRepeats;
    std::optional<int> crossSectionReturns;
    std::optional<double> crossSectionReturnShare;
};

struct ThemeCheckReport {
    bool checked = false;
    std::string reason;  // why nothing was checked
    std::string mainTheme;
    int sectionCount = 0;
    std::optional<double> taggedRecurrence;
    std::optional<double> realisedRecurrence;  // empty when the main theme is not checkable
    std::optional<int> mainWithinSectionRepeats;  // MG-2589: of the main theme; empty when it is not checkable
    std::optional<int> mainCrossSectionReturns;
    std::vector<ThemeResult> themes;           // recorded themes that tag a note, recorded order
    std::vector<Finding> findings;             // theme.not_realised
};

ThemeCheckReport themeCheck(const Composition& c);
Json themeCheckJson(const ThemeCheckReport& report);

}  // namespace mg::analysis
