#pragma once
// MG-3552: a track whose file names no program gets a sound only so that the app can play it. Such a track is marked in the
// metadata of the song (`preview.sound.<track id>` = the chosen program), and MIDI files leave the program out again, because
// in a DAW it would fight with the instrument on the track. Qt-free.
#include "midigenesis/core/score.h"

namespace mg {

// Marks the program that the track has now as chosen by the app.
void markPreviewSound(Composition& song, const Track& track);

// True while the track still has the marked program, or the piano (program 0), which players use when a file names none.
// False once the person has chosen another instrument.
void forgetPreviewSound(Composition& song, const Track& track);
bool hasOnlyPreviewSound(const Composition& song, const Track& track);

}  // namespace mg
