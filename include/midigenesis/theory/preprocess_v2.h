#pragma once
// MG-877 theory definitions version 2 preprocessing on voice note lists (contracts/theory-definitions-v2.md):
//  - sep/1 (V7): a voice with overlapping notes becomes monophonic lines. Each note's line is its rank by pitch (highest
//    first, equal pitches in note order) among the voice's notes sounding at its onset; line k is named "<voice>.<k>";
//    inside a line a note ends where the line's next note begins. A voice without overlaps is returned unchanged.
//    Shared with MG-890 (realised-notes cadence scope).
//  - pre/1 (V13): onsets and ends move to the nearest PPQ/4 or PPQ/6 grid point within PPQ/16 ticks (PPQ/4 first on a
//    tie, snapOnsetPre1 of MG-885); a note keeps at least one grid step (PPQ/4 when its start is on the PPQ/4 grid, else
//    PPQ/6); a rest shorter than PPQ/4, or an overlap of at most PPQ/16 made by snapping, between consecutive notes is
//    closed by moving the earlier note's end to the next onset. Notes still off the grid are reported by onset.
// Pure, Qt-free, no I/O.
#include <vector>

#include "midigenesis/theory/checkers.h"

namespace mg::theory {

inline constexpr const char* kSeparationSep1 = "sep/1";
inline constexpr const char* kPreprocessingPre1 = "pre/1";

// True when two of the voice's notes sound at the same time.
bool hasOverlaps(const std::vector<VoiceNote>& notes);

// sep/1. `voice.notes` must be sorted by onset. Lines keep the voice's track and range.
std::vector<PassageVoice> separateSep1(const PassageVoice& voice);

struct Pre1Result {
    std::vector<VoiceNote> notes;
    std::vector<Tick> offGridOnsets;  // sorted, unique: snapped onsets whose note starts or ends off the grid
};

// pre/1 over one note list sorted by onset.
Pre1Result applyPre1(const std::vector<VoiceNote>& notes, int ppq);

}  // namespace mg::theory
