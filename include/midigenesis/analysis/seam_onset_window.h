// MG-1983 (CAP-0416): the frozen MG-756 seam measures read with an onset window. A copy of the song is made in which
// every note whose onset lies within `window` ticks of a section boundary (a section start after tick 0) starts at
// that boundary (the nearest one, the earlier on a tie), its duration kept; the frozen measures then read the copy.
// So a humanised onset that crossed a boundary by at most the window reads like its grid onset. The frozen measure
// files, the frozen E17 scoring and its unhumanised realisation are unchanged (E17 is not rerun); window 0 is the plain
// reading. Advisory, read-only, Qt-free, deterministic.
#pragma once

#include <string>
#include <vector>

#include "midigenesis/analysis/seam_metrics.h"
#include "midigenesis/core/early_note.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kOnsetWindowSchema = "mg.seam_onset_window/1";
inline constexpr int kOnsetWindowMax = 480;
// The humaniser's maximum onset shift (HumanizeOptions{}.maxOffsetTicks), from the same constant.
inline constexpr int kOnsetWindowDefault = kMaxEarlyTicks;

struct OnsetWindowReading {
    int window = kOnsetWindowDefault;
    int moved = 0;
    std::vector<int> movedPerBoundary;  // per report boundary
    SeamReport report;                  // the frozen measures on the windowed copy
};

// The song with onsets near the boundaries moved (moved counts per boundary in `moved`, same order as the
// boundaries of the plain reading).
Composition onsetWindowSong(const Composition& song, int window, std::vector<int>* moved = nullptr);

// Errors: studio.usage.onset_window (window outside 0..480).
Result<OnsetWindowReading> onsetWindowReading(const Composition& song, int window);
Json onsetWindowReadingJson(const OnsetWindowReading& r);

}  // namespace mg::analysis
