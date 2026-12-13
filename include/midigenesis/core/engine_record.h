#pragma once
// MG-2232: the metadata entry in which the plan language module keeps the engines of a track (mgl/engine_coverage.h).
#include <string>

#include "midigenesis/core/score.h"

namespace mg {

inline std::string engineRecordKey(StableId track) { return "engines.bars." + std::to_string(track); }

}  // namespace mg
