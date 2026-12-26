// MG-3538: tunings below standard E, which a person can choose for a song. Without a choice nothing here is used and the
// lowest bass note stays E1. Part of mg_core: no Qt, no network.
#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/theory/theory.h"

namespace mg::theory {

struct LowTuning {
    std::string id;     // drop_d | drop_c_sharp | drop_c
    std::string title;  // "Drop D"
    InstrumentProfile bass;    // drop_d_bass: its range starts at the open lowest string
    InstrumentProfile guitar;  // drop_d_guitar
};
const std::vector<LowTuning>& lowTunings();           // from the highest to the lowest
const LowTuning* findLowTuning(std::string_view id);  // nullptr when unknown

// The tuning whose bass or guitar has this instrument name. findInstrument knows these names; instruments() does not list
// them, so that every choice made from that list stays as it was. nullptr for every other name.
const LowTuning* tuningOfInstrument(std::string_view name);

// The bass or guitar of the tuning; nullptr without a tuning and for every other role.
const InstrumentProfile* tunedInstrument(const LowTuning* tuning, TrackRole role);

// The key of the composition metadata written by the MGL compile when a track uses such an instrument; its value is the
// id of the tuning, the lowest one when the plan names several.
inline constexpr const char* kLowTunedMetadata = "mgl.low_tuned";
const LowTuning* tuningOfSong(const Composition& song);  // nullptr = standard tuning

// The range of a track in a song of this tuning: a bass or guitar has the range of its tuning, whatever its program is. Every
// other role except drums and percussion, when it sounds with the tuned bass or guitar (its program), may go down to the same
// lowest string and keeps its upper end. nullptr = the tuning changes nothing for this track.
const InstrumentProfile* tunedRange(const LowTuning* tuning, TrackRole role, int program);

// MG-3549: the tuning that the notes of basses and guitars (by their programs) need: the fourth lowest note of a part decides,
// so up to three stray notes change nothing. nullptr: standard tuning is enough.
const LowTuning* tuningOfNotes(const Composition& song);
// Gives a song that was just read from a file its tuning. Returns a remark for the person, "" when nothing was set.
std::string setTuningFromNotes(Composition& song);

inline constexpr const char* kStandardTuning = "standard";
// The choice of the person: the id of a tuning, or kStandardTuning to remove it. Notes stay as they are.
// Errors: tuning.unknown, tuning.no_change.
Status setSongTuning(Composition& song, std::string_view id);

// The notes a track of this role may have in its song: tunedRange, else the usual range of the role (MG-3547). In a song read
// from a file a synth sound in the role of a bass has no strings and may go down to B0 (MG-3549).
const InstrumentProfile& roleRangeInSong(const Composition& song, TrackRole role, int program);

// instrumentForTrack, but with the ranges described above.
ResolvedInstrument instrumentInSong(const Composition& song, TrackRole role, int program);

// MG-4131: the range for judging the notes of an answer. The usual range of the program and the range in this song
// (instrumentInSong) may differ at either end; the wider end counts, so a song with a tuning never refuses a note that the same
// song without it accepts. The name is that of the instrument in this song. nullopt: drums and programs without an entry of
// their own, whose notes are not judged.
struct NoteRange {
    std::string name;
    int low = 0, high = 127;
};
std::optional<NoteRange> noteRangeInSong(const Composition& song, TrackRole role, int program);

// MG-4139: the instrument the hard gate's range check (version 2) judges a track by. As instrumentInSong, except that a
// program catalogued only under another role is judged by that instrument (a cello in the bass role is a cello), with
// source Program. Only the range check uses it: the lookup that makes or moves notes is instrumentInSong, unchanged.
ResolvedInstrument instrumentForRangeCheck(const Composition& song, TrackRole role, int program);
// The same lookup for a plan that is not a song yet (the MGL lint, T025): the tuning given, then the program's own entry,
// then the program catalogued under another role, then the role default. A plan has no opened synth bass.
ResolvedInstrument instrumentForRangeCheck(const LowTuning* tuning, TrackRole role, int program);

}  // namespace mg::theory
