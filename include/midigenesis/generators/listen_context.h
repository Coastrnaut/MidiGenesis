#pragma once
// MG-3560: the listening steps of selective regeneration (opt-in, RegenSpec::listen and RegenSpec::songMotif). Fresh notes
// of one track fit the tracks it listens to: no clash (1 or 11 semitones modulo 12) with a note of a listened-to track
// sounding at the same time. The song's motif for the track (its notes in the first bar with at least two onsets) opens
// every section start of the region, shifted as a whole by the smallest shift that fits. Pure functions; Qt-free.
// Contract: specs/3560-mg-3560-setting-listens-to-other-tracks/contracts/listening-settings.md.
#include <vector>

#include "midigenesis/core/score.h"

namespace mg::edit {

// 1 or 11 semitones modulo 12.
bool isClash(int pitchA, int pitchB);

// The tracks `track` listens to: every other track that is not drums or percussion and not muted.
std::vector<const Track*> listenedTracks(const Composition& song, StableId track);

// Notes of `notes` that clash with a note of a listened-to track sounding at the same time ([start, end) overlap).
int countClashes(const std::vector<Note>& notes, const std::vector<const Track*>& listened);

struct ListenApplication {
    int moved = 0;    // fresh notes moved to a pitch without a clash
    int leftOut = 0;  // fresh notes with no pitch within 6 semitones and [low, high] that fits
};

// Moves each clashing fresh note to the nearest pitch within 6 semitones and [low, high] without a clash (the lower one on a
// tie), else leaves it out. Notes whose index is in `keep` (placed motif notes) are never moved.
ListenApplication fitToOtherTracks(std::vector<Note>& fresh, const std::vector<const Track*>& listened, int low, int high,
                                   const std::vector<bool>& keep = {});

// The track's notes in the first bar of `song` that holds at least two of its onsets, in onset order (empty when none).
std::vector<Note> songMotif(const Composition& song, StableId track);

struct SongMotifApplication {
    int placed = 0;    // starts opened with the motif
    int leftOut = 0;   // starts where no shift fits
    std::vector<Tick> starts;  // every start considered, in order
};

// Opens every section start in [begin, end) (every four bars from `begin` when the song has no sections) with `motif`:
// its rhythm (onset offsets, lengths) and its pitches shifted as a whole by the first of 0, -1, +1, ... -11, +11 that keeps
// every note in [low, high] and free of clashes. A statement is cut at the next start or `end`; fresh notes starting
// inside a placed statement are replaced. `placedMask` (same size as `fresh` after the call) marks the motif notes.
SongMotifApplication placeSongMotif(std::vector<Note>& fresh, std::vector<bool>& placedMask, const std::vector<Note>& motif,
                                    const Composition& song, Tick begin, Tick end, int low, int high,
                                    const std::vector<const Track*>& listened);

}  // namespace mg::edit
