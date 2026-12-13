#pragma once
// The names the articulations have in the files of the export and of a lane layout, in the order of the enum. Header only;
// the names stay in mg::exporter, where the export and the layout use them.
#include <string>

#include "midigenesis/core/score.h"

namespace mg::exporter {

inline constexpr int kArticulationCount = 6;  // Normal, Staccato, Legato, Accent, Tenuto, Marcato
inline constexpr const char* kArticulationNames[kArticulationCount] = {"normal", "staccato", "legato", "accent", "tenuto", "marcato"};
inline std::string articulationName(Articulation a) { return kArticulationNames[static_cast<int>(a)]; }

}  // namespace mg::exporter
