#pragma once
// MG-1063 (Round 8 F18-a): the kick/bass accent relationship of actual notes over a span. Shared = bass onsets equal
// to a kick onset; complementary = bass onsets at no kick onset; an accented kick (on a beat, or velocity >= 100)
// whose nearest bass onset is 1..(half beat - 1) ticks away with none exactly on it gives a hard
// `rhythm.accent_displaced` finding; equal onset sets give an advisory `rhythm.identical_rhythm`. Findings use the
// MG-1054 record. Read-only, deterministic, Qt-free.
#include <vector>

#include "midigenesis/analysis/findings.h"

namespace mg::analysis {

struct KickBassRelationship {
    int kickOnsets = 0;
    int kickAccents = 0;
    int bassOnsets = 0;
    int shared = 0;
    int complementary = 0;
    bool identical = false;
    std::vector<Finding> findings;
};

// kickTrack / bassTrack index Composition::tracks (kick notes = pitch 35 or 36 of the kick track); span half-open.
KickBassRelationship kickBassRelationship(const Composition& c, int kickTrack, int bassTrack, Tick spanStart, Tick spanEnd);

}  // namespace mg::analysis
