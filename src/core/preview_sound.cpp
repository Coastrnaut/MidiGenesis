// MG-3552: see include/midigenesis/core/preview_sound.h.
#include "midigenesis/core/preview_sound.h"

#include <string>

namespace mg {

namespace {

std::string keyOf(const Track& track) { return "preview.sound." + std::to_string(track.id); }

}  // namespace

void markPreviewSound(Composition& song, const Track& track) { song.metadata[keyOf(track)] = std::to_string(track.program); }

void forgetPreviewSound(Composition& song, const Track& track) { song.metadata.erase(keyOf(track)); }

bool hasOnlyPreviewSound(const Composition& song, const Track& track) {
    const auto mark = song.metadata.find(keyOf(track));
    return mark != song.metadata.end() && (track.program == 0 || mark->second == std::to_string(track.program));
}

}  // namespace mg
