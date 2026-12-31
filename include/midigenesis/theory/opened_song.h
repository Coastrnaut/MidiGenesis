// MG-3552 and MG-3549: what a song that was just read from a file does not say itself. Part of mg_core: no Qt, no network.
#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/preview_sound.h"
#include "midigenesis/core/score.h"

namespace mg::theory {

struct NamedSound {
    int program = 0;  // General MIDI, counted from 0; for a drum track the number of the kit
    TrackRole role = TrackRole::Other;
};

// The sound that the words of a track name ask for: "09 Picked bass", "Guitar right chug", "Choir". nullopt: no word is known.
std::optional<NamedSound> soundOfName(std::string_view name, bool drums);

// Chooses sounds and roles for the tracks whose file names no program (`withoutProgram`, MG-3552), then gives the song the
// tuning that its lowest notes need (MG-3549). Notes stay as they are. Returns the remarks for the person.
// MG-4868: `file` (ImportReport::sounds) gives such a part the sound that another track of the file sets for its channel; a part
// whose first program comes later keeps no invented one. Roles are the same with and without it.
std::vector<std::string> completeOpenedSong(Composition& song, const std::vector<StableId>& withoutProgram, const FileSounds* file = nullptr);

}  // namespace mg::theory
