#pragma once
// MG-2135 (CAP-0511 AC-3): the start state of a new song. A song started from a brief holds zero notes, chords, motifs
// and tracks and only the brief's structure: tempo (brief, else 120 qpm; declared only when the brief gives one), meter
// (brief, else 4/4), the title briefTitle(prompt) and, when the brief gives a duration, one section "song" of
// ceil(duration x tempo / 60 / quarters-per-bar) bars (at least 1). The key is never declared. Contract:
// specs/2135-mg-2135-lab-tool-studio-lab-system-guard-part-1-of-2-part-2/contracts/song-start.md. Part of mg_core: no Qt,
// no I/O, deterministic.
#include <string>

#include "midigenesis/composer/brief.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::composer {

Composition songStartState(const SongBrief& brief);
// SHA-256 hex of toJson(song).dump().
std::string songStateHash(const Composition& song);
// Ok when `start` is exactly songStartState(brief). Errors: composer.start.carried_notes (the start state holds notes
// from a prior song, with the count), composer.start.carried_material (chords or motifs), composer.start.structure
// (anything else differs from the brief's start state).
Status checkSongStart(const Composition& start, const SongBrief& brief);

}  // namespace mg::composer
