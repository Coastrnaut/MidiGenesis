// MG-3552: see include/midigenesis/core/preview_sound.h.
#include "midigenesis/core/preview_sound.h"

namespace mg {

std::string previewSoundKey(StableId track) { return "preview.sound." + std::to_string(track); }

void markPreviewSound(Composition& song, const Track& track) { song.metadata[previewSoundKey(track.id)] = std::to_string(track.program); }

void forgetPreviewSound(Composition& song, const Track& track) { song.metadata.erase(previewSoundKey(track.id)); }

void chooseSound(Composition& song, Track& track, int program) {
    track.program = program;
    forgetPreviewSound(song, track);
}

bool hasOnlyPreviewSound(const Composition& song, const Track& track) {
    const auto mark = song.metadata.find(previewSoundKey(track.id));
    return mark != song.metadata.end() && mark->second == std::to_string(track.program);
}

}  // namespace mg
