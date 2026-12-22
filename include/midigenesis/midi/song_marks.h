// Song marks: the chords and the part roles of a song as marked text events in a MIDI file, so that a later import gets them
// back (MG-1527, MG-1532). Opt-in on export; a file without marks is read exactly as before. Qt-free.
//   "mg:chord {...}"          first track, at the chord's start: {"bass","length","notes","roman","root","symbol"},
//                             and "estimated":true for a chord that was guessed from the notes
//   "mg:role <channel> <role>" part track, tick 0; the channel counts from 1
//   "mg:declare <name> <value>" first track, tick 0 (MG-2421): the analysis declarations tensions, swing and style
//                             (song metadata analysis.tensions, analysis.swing, analysis.style); value 1..64 characters, no
//                             control characters; the first mark of a name wins
#pragma once

#include <optional>
#include <string>

#include "midigenesis/midi/smf.h"

namespace mg::midi {

// `f` is compositionToSmf(c): track 0 is the conductor track, track i + 1 is c.tracks[i].
void addSongMarks(const Composition& c, SmfFile& f);

// True for an mg:chord or mg:role text event.
bool isSongMark(const RawEvent& e);

// The role that a mark of this file track gives to `channel` (counted from 0). None when there is no mark for it, or when two
// marks disagree.
std::optional<TrackRole> markedRole(const RawTrack& track, int channel);

// Reads every mg:chord mark into c.chords, in time order. A mark that is no valid chord is left out with the warning
// import.chord_text_ignored.
void readChordMarks(const SmfFile& f, Composition& c, ImportReport& report);

// MG-2421: reads every valid mg:declare mark into c.metadata. An unknown name, an empty, too long or control-character
// value, or a repeated name is left out with the warning import.declaration_text_ignored.
void readDeclarationMarks(const SmfFile& f, Composition& c, ImportReport& report);

}  // namespace mg::midi
