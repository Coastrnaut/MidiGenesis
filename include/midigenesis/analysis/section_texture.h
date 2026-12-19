#pragma once
// MG-1467 section texture trace (and the carried MG-1505 AC-1 part trajectories). For each section: the number of roles
// sounding and, beside it, the roles that entered and left since the previous section; for each part (track): one
// sounding flag per section with its entry and drop sections. A role sounds in a section when a note of a part with that
// role overlaps the section's ticks (a zero-length note sounds where it starts). Read-only, deterministic, Qt-free.
// Contract: specs/1467-mg-1467-evaluation-form-and-tension-musician-measure/contracts/section-texture.md
#include <string>
#include <vector>

#include "midigenesis/core/score.h"

namespace mg::analysis {

struct SectionTexture {
    std::string label;
    int startBar = 0;
    int bars = 0;
    int count = 0;                     // == roles.size()
    std::vector<TrackRole> roles;      // sounding here, TrackRole order
    std::vector<TrackRole> entered;    // sounding here, not in the previous section (first section: all roles)
    std::vector<TrackRole> exited;     // sounding in the previous section, not here
    bool operator==(const SectionTexture&) const = default;
};

struct PartTrajectory {
    std::string part;                  // track name
    TrackRole role = TrackRole::Other;
    std::vector<bool> sounding;        // one flag per section
    std::vector<std::string> enters;   // section labels of silent-to-sounding changes (the song starts silent)
    std::vector<std::string> drops;    // section labels of sounding-to-silent changes
    bool operator==(const PartTrajectory&) const = default;
};

std::vector<SectionTexture> sectionTexture(const Composition& song);
std::vector<PartTrajectory> partTrajectories(const Composition& song);
// "<label> (bar <start+1>, <bars> bars): <count> roles | in: +a +b | out: -c" per section ("none" for an empty list).
std::string sectionTextureText(const std::vector<SectionTexture>& rows);
// "<part> (<role>): <# sounding, . silent per section> | enters: <labels> | drops: <labels>" per part.
std::string partTrajectoryText(const std::vector<PartTrajectory>& rows);

}  // namespace mg::analysis
