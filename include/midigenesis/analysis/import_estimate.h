#pragma once
// MG-1602: a first guess of the sections and chords of a song that has none, for files of other programs. Made only when the person
// asks; every chord it makes is marked (ChordEvent::estimated). Method:
// specs/1602-mg-1602-song-import-musician-create-cap-0220-part-3/research.md.
#include <string>

#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr int kEstimateMaxBars = 1024;  // the section limit of the plan language
inline constexpr int kEstimateMinSectionBars = 4;

struct ImportEstimate {
    int sections = 0;
    int chords = 0;
    std::string whyNoSections, whyNoChords;  // set when none were made
};
// Fills `sections` when it is empty and `chords` when it is empty, and returns how many of each were made. Notes, and sections and
// chords that exist, are not changed. A song without notes or with more than kEstimateMaxBars bars stays as it is.
ImportEstimate estimateImportedForm(Composition& song);

}  // namespace mg::analysis
