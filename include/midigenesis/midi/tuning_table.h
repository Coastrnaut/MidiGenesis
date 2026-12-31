#pragma once
// MG-1424: a song in a tuning other than 12 equal semitones. The song's metadata names the tuning and the shift of each pitch class;
// compositionToSmf then moves every note to a MIDI channel that has the note's bend, so a synthesizer that follows pitch bend plays
// the tuning. Contract: specs/1424-mg-1424-audio-render-and-preview-musician-create/contracts/tuning.md. A song without the record is
// written as before. Not to be confused with the low guitar tunings of theory/low_tuning.h.
#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/midi/smf.h"

namespace mg::midi {

inline constexpr const char* kTuningMetadata = "mgl.tuning";
inline constexpr int kMelodicChannels = 15;          // all but the drum channel
inline constexpr double kLargestTuningShift = 200.0;  // cents

struct SongTuning {
    std::string name;
    std::array<double, 12> shift{};  // cents above the ordinary place of pitch class C to B
};

// `cents` above the tonic, one for each of `steps` (the semitones of the scale, first 0). A pitch class between two steps gets the
// value in proportion between its neighbours; the last neighbour is the octave.
SongTuning tuningFromTable(const std::string& name, const std::vector<double>& cents, const std::vector<int>& steps, int tonic);

std::string tuningText(const SongTuning& tuning);                      // "<name> <C> ... <B>", with a point in every locale
std::optional<SongTuning> tuningFromText(std::string_view text);       // nothing when it is not such a text
std::optional<SongTuning> tuningOfSong(const Composition& song);       // nothing without a record, or when it cannot be read

// MG-4818: do both songs sound in one tuning? The shifts count, not the name; no record is 12 equal semitones, a record that cannot
// be read equals only the same text.
bool sameTuning(const Composition& a, const Composition& b);
std::string tuningName(const Composition& song);  // "edo19", "12 equal semitones" or "a tuning that cannot be read"

// Melodic channels a MIDI file would need to play the song's tuning; more than kMelodicChannels do not fit. 0 without a tuning.
int tunedChannelsNeeded(const Composition& song);

// Called by compositionToSmf: file.tracks[i + 1] holds the events of song.tracks[i].
void applyTuning(SmfFile& file, const Composition& song, SmfExportReport* report);

}  // namespace mg::midi
