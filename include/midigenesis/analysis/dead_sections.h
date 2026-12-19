#pragma once
// MG-1649: dead sections. A bar is dead only when no note of any unmuted part (velocity above 0) sounds anywhere in it,
// so a rest in the lead while the accompaniment plays is never a dead section. Each run of dead bars, from bar 1 to the
// bar holding the last sounding tick, is one advisory `song.dead_section` finding in the shared findings form.
// Read-only, deterministic, Qt-free. Contract: specs/1649-mg-1649-studio-song-cli-musician-measure-part-2/contracts/.
#include <vector>

#include "midigenesis/analysis/findings.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kDeadSectionCode = "song.dead_section";

struct DeadSections {
    int barsExamined = 0;
    std::vector<Finding> findings;
};

DeadSections deadSections(const Composition& c);
// findingsJson(findings) plus bars_examined, outcome (dead_sections | none) and note.
Json deadSectionsJson(const DeadSections& d);

}  // namespace mg::analysis
