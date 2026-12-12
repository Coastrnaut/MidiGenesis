#pragma once
// The places the accept prompt lists when a draft was written over chords that have changed since (MG-1240).
#include <QString>
#include <vector>

#include "midigenesis/workspace/merge_conflicts.h"

namespace mg::gui {

inline constexpr int kMaxNoticeTracks = 5;     // tracks named in the prompt; the rest are counted
inline constexpr int kMaxNoticeBarRanges = 6;  // bar ranges named per track; the rest are counted

// "Bass (bars 3-4, 7); Keys (bar 5); and 2 more tracks". Translatable; empty for no findings.
QString interferencePlacesText(const std::vector<ws::HarmonicInterference>& findings);

}  // namespace mg::gui
