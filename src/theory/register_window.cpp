// MG-2009 register window of a track role (see register_window.h).
#include "midigenesis/theory/register_window.h"

#include "midigenesis/theory/theory.h"

namespace mg::theory {

std::string bandText(const RegisterBand& b) { return b.valid() ? midiPitchName(b.low) + ".." + midiPitchName(b.high) : std::string(); }

RegisterBand roleWindow(TrackRole role) {
    switch (role) {
        case TrackRole::Bass: return {28, 52};
        case TrackRole::Lead:
        case TrackRole::Winds:
        case TrackRole::Brass: return {55, 81};
        case TrackRole::Pad:
        case TrackRole::Strings: return {45, 91};
        case TrackRole::Arpeggio: return {52, 91};
        default: return {45, 79};
    }
}

bool isPitchedTrack(const Track& t) { return t.role != TrackRole::Drums && t.role != TrackRole::Percussion; }

}  // namespace mg::theory
