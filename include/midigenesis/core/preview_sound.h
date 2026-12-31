#pragma once
// MG-3552: a track whose file names no program gets a sound only so that the app can play it. Such a track is marked in the
// metadata of the song (`preview.sound.<track id>` = the program the app chose), and MIDI files leave the program out again,
// because in a DAW it would fight with the instrument on the track. Whoever chooses a sound for a track, a person or an AI,
// takes the mark away, also when it is the sound that was heard already. Qt-free.
#include <string>
#include <vector>

#include "midigenesis/core/score.h"

namespace mg {

// The name of the mark in the metadata of the song.
std::string previewSoundKey(StableId track);

// Marks the program that the track has now as chosen by the app: it is heard here and not written to MIDI files.
void markPreviewSound(Composition& song, const Track& track);
void forgetPreviewSound(Composition& song, const Track& track);

// The choice of a person or an AI. Every function that sets the instrument of a track uses this one.
void chooseSound(Composition& song, Track& track, int program);

// True while nobody has chosen a sound for this track. A program other than the marked one was chosen by somebody.
bool hasOnlyPreviewSound(const Composition& song, const Track& track);

// MG-4868: what a MIDI file as a whole says about the sounds of parts that name none themselves at tick 0.
struct FileSound {
    StableId track = 0;
    int program = -1;  // the last program at tick 0 on the part's port and channel; -1: none, the part's first program comes later
};
struct FileSounds {
    bool named = false;  // a track of the file has a program change
    std::vector<FileSound> parts;
};

}  // namespace mg
