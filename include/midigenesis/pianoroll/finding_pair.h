#pragma once
// MG-1565 (CAP-0198 AC-1): the two notes a located voice-leading finding (MG-742 theory::Finding) is about, resolved against
// the song as it is now. For each of the finding's two tracks (composition track indexes, voice order): the note starting
// at the finding's tick, else the note sounding at it (start < tick < end); ties by lowest pitch, then lowest note id.
// Selection only: nothing in the song changes. Qt-free, part of mg_core.
// Contract: specs/1565-mg-1565-piano-roll-musician-interact-part-3-of-4/contracts/finding-pair.md.
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/pianoroll/edit.h"
#include "midigenesis/theory/checkers.h"

namespace mg::roll {

// Exactly two targets, in the finding's track order. Errors: pianoroll.finding_not_pair (not exactly two distinct
// tracks), pianoroll.finding_track_missing (a track index outside the song), pianoroll.finding_note_missing (a voice has
// no note at the tick); every message names "bar B beat b".
Result<std::vector<NoteTarget>> findingNotePair(const Composition& song, const theory::Finding& finding);

// "<rule id>, bar B beat b: <voice> and <voice>" (subtype appended to the rule id as "rule/subtype" when present).
std::string describeFinding(const theory::Finding& finding);

}  // namespace mg::roll
