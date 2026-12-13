#pragma once
// MG-2009: the register window of a track role, its text and the pitched-track rule (from the MG-638 register planner,
// unchanged). They live in theory so that the arrange register planner and the analysis findings share one definition
// without including each other; arrange/register_planner.h names them again in mg::arrange. Pure, Qt-free.
// Contract: specs/2009-mg-2009-build-gate-and-release-system-persist-part-2/contracts/register-window.md.
#include <string>

#include "midigenesis/core/score.h"

namespace mg::theory {

struct RegisterBand {
    int low = 0, high = -1;  // inclusive MIDI pitches
    bool valid() const { return low <= high; }
    bool operator==(const RegisterBand&) const = default;
};
std::string bandText(const RegisterBand& b);  // "C3..G4" (sharps); "" when invalid

// Where a role's median pitch may sit after an octave move (musical guard so a move that only dodges collisions does
// not put keys under the bass or a lead in the whistle register): Bass E1..E3, Lead/Winds/Brass G3..A5,
// Piano/Chords/Guitar/Other A2..G5, Pad/Strings A2..G6, Arpeggio E3..G6.
RegisterBand roleWindow(TrackRole role);

bool isPitchedTrack(const Track& t);  // same rule as the analysis metric: not Drums/Percussion role

}  // namespace mg::theory
