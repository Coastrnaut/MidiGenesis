#pragma once
// Layered piano roll: deterministic large-score stress fixture (MG-430). Qt-free, part of mg_core.
// Seven tracks (drums on the percussion channel, bass, piano chords, lead, pad with a few whole-song pedal notes,
// strings, arpeggio) over `bars` bars of 4/4 at 480 PPQ with exactly `notes` notes; pitches follow each track's
// register, starts lie on a sixteenth grid, lengths are mixed. The same seed always produces the same song.
#include <cstddef>
#include <cstdint>

#include "midigenesis/core/score.h"

namespace mg::roll {

Composition stressSong(std::uint64_t seed, std::size_t notes = 100000, int bars = 160);

}  // namespace mg::roll
