#pragma once
// MG-3782 (MG-1696 AC-6, AC-7): what the studio treats as an empty song, and the declared key next to the key the notes
// sound in. Qt-free, network-free (mg_core). Contract: specs/3782-mg-3782-studio-chord-only-key-mismatch/contracts/
// key-rows.md.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"

namespace mg::shell {

// True when any track has a note or the song has at least one chord (a chord sketch is not an empty song).
bool songHasContent(const Composition& song);
// MG-2585: true when a note or a chord starts inside the bars of section `sectionIndex`. An index without a section asks the
// whole song (songHasContent).
bool sectionHasContent(const Composition& song, int sectionIndex);

struct KeyRow {
    std::string span;                     // "Song" or the section label
    bool section = false;
    int startBar = 0;                     // 0-based
    int bars = 0;                         // 0 = to the end of the song
    KeySignature declared;                // the last key change at or before startBar, else song.key
    std::optional<KeySignature> estimated;  // empty = undefined
    std::vector<KeySignature> tiedKeys;   // every equally good key, the estimated one first; one key without a tie
    std::string reason;                   // "" | "empty" | "flat_distribution" (why undefined)
    bool mismatch = false;                // estimated defined and no tied key has the declared tonic and major/minor class
};

// The whole song first, then one row per section in song order. The estimate is the notes-only key estimate (default
// options) of the pitched notes (not Drums/Percussion role, not channel 10) that start inside the span.
std::vector<KeyRow> keyRows(const Composition& song);
// "Song: declared C major, estimated D major - MISMATCH", "Section intro (bars 1-4): declared C major, estimated
// undefined (no pitched note)"; a tie names every key: "estimated C major or A minor (tie)" (MG-2696).
std::string keyRowText(const KeyRow& row);
// Minor class of a scale name: minor, aeolian, dorian, phrygian, locrian and *minor* scales; everything else major.
bool minorScale(const std::string& scale);

}  // namespace mg::shell
