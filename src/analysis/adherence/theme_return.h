// MG-2376 cross-instrument theme return (private to the adherence units; not installed). Contract:
// specs/2376-mg-2376-extends-mg-214-form-specialist/contracts/form-extensions.md.
#pragma once

#include <string>

#include "midigenesis/core/score.h"

namespace mg::analysis::adherence_detail {

struct ThemeReturn {
    bool met = false;
    std::string source;     // track name in the earlier section
    std::string carrier;    // track name in the returning section
    double similarity = -1;  // 4 decimals; -1 unknown
    bool exact = false;      // absolute pitches equal on the best pair
    std::string reason;      // "no pitched notes" when either section has no pitched note
};

// Best (source, carrier) pair of pitched tracks between `source` and `target` under the MG-214 event rule (bar index in
// the section, offset in the bar, pitch minus the track's lowest pitch in the section) over the shared bars; Jaccard per
// pair; ties go to the lower source index, then the lower carrier index. Met at similarity >= 0.8.
ThemeReturn crossTrackReturn(const Composition& c, const Section& source, const Section& target);

}  // namespace mg::analysis::adherence_detail
