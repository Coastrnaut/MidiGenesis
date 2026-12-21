#pragma once
// MG-3039: is everything the plan promised really in the song? One line per planned part and section: notes sound there, the plan
// keeps the part silent there, or a gap with a reason. Counts notes only: no audio, no judgement of quality.
// Contract: specs/3039-mg-3039-cap-evaluation-metrics-completeness-check-eng/contracts/song-completeness.md. Qt-free, read-only.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/ast.h"

namespace mg::analysis {

struct PlannedSection {
    std::string name;
    int startBar = 0;  // 1-based bar in the song; 0 when the song does not have the section
    int bars = 0;      // in the song; the plan's length when the section is missing
    bool present = false;
    bool operator==(const PlannedSection&) const = default;
};

struct PlannedPlace {
    std::string part, role, section;
    int sectionIndex = 0;  // 0-based, in plan order
    std::string state;     // sounding | gap | planned_rest
    std::string reason;    // only for a gap: section_missing | part_missing | part_muted | no_notes
    int notes = 0;         // notes of the part (velocity above 0, part not muted) that sound inside the section
    bool operator==(const PlannedPlace&) const = default;
};

struct CompletenessReport {
    std::string outcome;  // complete | gaps | no_plan
    std::vector<PlannedSection> sections;
    std::vector<PlannedPlace> places;     // part order, then section order: parts x sections lines
    std::vector<std::string> extraParts;  // parts of the song that the plan does not name
    int count(const std::string& state) const;
};

// `plan` empty: outcome no_plan and no lines. Fails with completeness.plan when the plan has errors.
Result<CompletenessReport> checkCompleteness(const std::optional<mgl::Document>& plan, const Composition& song);
// Looks up every line again, one place at a time. Codes: completeness.places, .state, .reason, .count, .outcome; the message names
// the part and the section.
Status verifyCompleteness(const CompletenessReport& report, const std::optional<mgl::Document>& plan, const Composition& song);
Json completenessJson(const CompletenessReport& report);

}  // namespace mg::analysis
