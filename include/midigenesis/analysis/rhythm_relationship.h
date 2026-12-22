#pragma once
// MG-1063 (Round 8 F18-a): the kick/bass accent relationship of actual notes over a span. Shared = bass onsets equal
// to a kick onset; complementary = bass onsets at no kick onset; an accented kick (on a beat, or velocity >= 100)
// whose nearest bass onset is 1..(half beat - 1) ticks away with none exactly on it gives a hard
// `rhythm.accent_displaced` finding; equal onset sets give an advisory `rhythm.identical_rhythm`. Findings use the
// MG-1054 record. Read-only, deterministic, Qt-free.
#include <string>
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
    int version = 1;  // MG-1687: 2 for kickBassRelationshipV2
};

// kickTrack / bassTrack index Composition::tracks (kick notes = pitch 35 or 36 of the kick track); span half-open.
KickBassRelationship kickBassRelationship(const Composition& c, int kickTrack, int bassTrack, Tick spanStart, Tick spanEnd);

// MG-1687 kick rule (specs/1687-mg-1687-studio-window-musician-measure-part-5/contracts/kick-rule.md). The song metadata
// `analysis.kick_keys` declares the kit's kick keys ("24" or "24,25": whole numbers 0..127, comma-separated); an invalid
// list is ignored as a whole (invalid = true). A kick-named track has the word "kick" or "kicks" among the lower-case
// words of its name or group. Kick notes of a track: every note of a kick-named track, else the declared keys, else GM
// 35 and 36.
struct KickRule {
    bool declared = false;
    bool invalid = false;
    std::vector<int> keys;  // sorted, unique
};
KickRule kickRuleOf(const Composition& c);
bool isKickNamedTrack(const Track& t);
bool isKickNote(const Track& t, const Note& n, const KickRule& rule);
std::string kickRuleText(const KickRule& rule);  // "declared keys 24", "GM 35/36" (with the ignored-declaration note)
// Version 2 of the check: as kickBassRelationship, with the kick track's kicks found by the kick rule; version = 2.
KickBassRelationship kickBassRelationshipV2(const Composition& c, int kickTrack, int bassTrack, Tick spanStart, Tick spanEnd);

// MG-1064 (F18-b): independent articulation oracle over the notes of one track before and after a transform, matched
// by note id. Codes: articulation.hanging_note (two notes of one pitch overlap in the after state),
// articulation.boundary_drift (a start or pitch changed, a note missing, a note outside [spanStart, spanEnd) changed,
// or an in-span note ending after spanEnd that did not before), articulation.nonpositive_duration. It does not call
// the transform code.
struct ArticulationViolation {
    std::string code;
    StableId noteId = 0;
    Tick tick = 0;
};
std::vector<ArticulationViolation> articulationOracle(const std::vector<Note>& before, const std::vector<Note>& after, Tick spanStart,
                                                      Tick spanEnd);

}  // namespace mg::analysis
