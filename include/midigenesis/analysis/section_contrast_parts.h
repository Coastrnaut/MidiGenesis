#pragma once
// MG-3040: the contributions behind section contrast, each listed on its own. For every consecutive pair of measured
// segments of song.section_contrast (declared sections, or the 8-bar fallback blocks), the report gives onset (where in
// the bar notes start), voicing (how many pitched notes start together), dynamics (mean velocity), density (onsets per
// bar) and material (which pitch classes are used) as separate values in [0, 1], and flags every skipped segment. It
// is a read-only report beside the MG-2034 report: song.section_contrast and every other metric are unchanged.
// Qt-free. Contract: specs/3040-mg-3040-cap-evaluation-metrics-section-contrast-report-eng/contracts/section-contrast-parts.md.
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kSectionContrastPartsSchema = "mg.section_contrast_parts/1";
inline constexpr int kContrastOnsetGrid = 16;  // steps per bar for onset positions

struct ContrastPartsSegment {
    std::string label;
    int firstBar = 0;  // 0-based
    int bars = 0;
    int onsets = 0;
    bool skipped = false;
    std::string reason;  // "no onset" when skipped
};
struct ContrastPartsPair {
    std::string from, to;
    double onset = 0.0;                // half L1 distance of the onset-position histograms (16 steps per bar)
    std::optional<double> voicing;     // relative change of pitched notes per pitched onset
    double dynamics = 0.0;             // |mean velocity difference| / 127
    double density = 0.0;              // relative change of onsets per bar
    std::optional<double> material;    // half L1 distance of the pitch-class histograms
    std::map<std::string, std::string> reasons;  // why voicing or material is null
};
struct SectionContrastPartsReport {
    std::string source;  // declared | fallback_8_bar_blocks | none
    std::vector<ContrastPartsSegment> segments;
    std::vector<ContrastPartsPair> pairs;
    std::string reason;  // why there are no pairs
};

SectionContrastPartsReport sectionContrastPartsReport(const Composition& c);
Json sectionContrastPartsJson(const SectionContrastPartsReport& r);
// Completeness of a report JSON: every pair lists onset, voicing, dynamics, density and material apart (a number in
// [0, 1], or null with a reason); every segment without onsets is skipped with a reason. Errors: section.parts.field,
// section.parts.skipped, section.parts.schema.
Status checkSectionContrastParts(const Json& report);

}  // namespace mg::analysis
