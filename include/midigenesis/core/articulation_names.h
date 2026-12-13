#pragma once
// The names of articulations (in the order of the enum) and keys in the files of the export and of a lane layout. Header only;
// the names stay in mg::exporter, where the export and the layout use them.
#include <algorithm>
#include <string>

#include "midigenesis/core/score.h"

namespace mg::exporter {

inline constexpr int kArticulationCount = 6;  // Normal, Staccato, Legato, Accent, Tenuto, Marcato
inline constexpr const char* kArticulationNames[kArticulationCount] = {"normal", "staccato", "legato", "accent", "tenuto", "marcato"};
inline std::string articulationName(Articulation a) { return kArticulationNames[static_cast<int>(a)]; }

// keyName(60, 4) == "C4"; Ableton convention keyName(60, 3) == "C3"
inline std::string keyName(int pitch, int middleCOctave) {
    static const char* const kPc[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    const int p = std::clamp(pitch, 0, 127);
    return std::string(kPc[p % 12]) + std::to_string(p / 12 - 5 + middleCOctave);
}

}  // namespace mg::exporter
