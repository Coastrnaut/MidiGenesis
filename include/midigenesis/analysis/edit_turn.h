#pragma once
// MG-3350 (DRAFT-03f): each edit turn is judged on the property it requested, before against after on the realised song.
// "Notes changed" and the changed region are reported beside the status and never decide it. Qt-free, read-only.
// Contract: specs/3350-mg-3350-full-review-group-draft-03f/contracts/turn-status.md.
#include <string>
#include <vector>

#include "midigenesis/core/score.h"

namespace mg::analysis {

enum class TurnProperty { Pitch, Tempo, Dynamics, Structure, Timing };
enum class TurnStatus { Met, NotMet, Unknown };

struct TurnRequest {
    TurnProperty property = TurnProperty::Pitch;
    TrackRole role = TrackRole::Bass;  // pitch and dynamics: the part, by role (every track of the role)
    int fromBar = 1, toBar = 1;        // 1-based, inclusive (tempo: fromBar only)
    int direction = 1;                 // pitch: +1 up, -1 down; dynamics: +1 louder, -1 softer
    double value = 0;                  // tempo: BPM (within 0.01); structure: bar count
};

struct TurnResult {
    TurnStatus status = TurnStatus::Unknown;
    std::string evidence;      // measured values before and after, or the reason for unknown
    bool notesChanged = false; // a note tuple (track, start, duration, pitch, velocity) on one side only
    int changedFromBar = 0, changedToBar = 0;  // 1-based bars of the changed notes; 0 = none
    std::string text() const;  // "met: ...; notes changed: yes; changed region: bars 5-8"
};

std::string turnStatusName(TurnStatus s);  // met | not met | unknown
TurnResult turnStatus(const Composition& before, const Composition& after, const TurnRequest& request);
// One result per turn: turn n compares songs[n] with songs[n + 1]; songs has one more entry than requests (else empty).
std::vector<TurnResult> editLoopStatus(const std::vector<Composition>& songs, const std::vector<TurnRequest>& requests);

}  // namespace mg::analysis
