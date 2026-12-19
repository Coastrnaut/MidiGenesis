#pragma once
// MG-2034 (evaluation: form and tension, system: present): the details behind two section metrics, read-only.
// sectionContrastReport shows the segmentation song.section_contrast used (declared sections, or 8-bar blocks when the
// song declares fewer than two sections) and each consecutive pair's density, register and parts contributions; the
// mean of the pair contrasts equals the metric. sectionFitReport lists every declared section's strong-beat melody
// notes, the sections excluded from song.melody_fit_section_min (fewer than four strong-beat melody notes) and every
// section tied at its minimum. Both restate the metric rules of metric_song.cpp, which stays untouched; tests prove the
// values equal. Contract: specs/2034-mg-2034-evaluation-form-and-tension-system-present/contracts/section-present.md.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kSectionContrastReportSchema = "mg.section_contrast_report/1";
inline constexpr const char* kSectionFitReportSchema = "mg.section_fit_report/1";

struct ContrastSegment {
    std::string label;
    int firstBar = 0;  // 0-based
    int bars = 0;
    int onsets = 0;
    bool skipped = false;  // no onset: not measured
};
struct ContrastPair {
    std::string from, to;
    double density = 0.0;
    std::optional<double> registerShift;  // none when either side has no pitched onset
    double parts = 0.0;
    double contrast = 0.0;  // mean of the present contributions
};
struct SectionContrastReport {
    std::string source;  // declared | fallback_8_bar_blocks | none
    std::vector<ContrastSegment> segments;
    std::vector<ContrastPair> pairs;
    std::optional<double> value;  // mean pair contrast == song.section_contrast
    std::string reason;           // why value is absent
};

struct SectionFit {
    std::string label;
    int firstBar = 0;
    int strong = 0;  // strong-beat melody notes starting in the section
    int on = 0;      // of those, chord tones of the chord sounding at their onset
    std::optional<double> share;  // on / strong; none when excluded
    bool excluded = false;        // strong < 4
};
struct SectionFitReport {
    std::vector<SectionFit> sections;  // start-bar order
    std::optional<double> minimum;     // == song.melody_fit_section_min
    std::vector<std::string> tied;     // every qualifying section whose share equals the minimum
    std::string reason;
};

SectionContrastReport sectionContrastReport(const Composition& c);
Json sectionContrastReportJson(const SectionContrastReport& r);
SectionFitReport sectionFitReport(const Composition& c);
Json sectionFitReportJson(const SectionFitReport& r);

}  // namespace mg::analysis
