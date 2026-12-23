#pragma once
// MG-2232: which engine was asked for which bars of a track, as a short text in the metadata of the song, under
// "engines.bars.<track id>" (another engine may have played: generators/engine_swap.h, MG-4278):
//   "1-4=bass_root_fifth;5-8=bass_walking"   these bars, and nothing is known about the others
//   "plan;5-8=bass_walking"                  as the plan of the song says, except these bars
// Bars count from 1, both ends included, in order, without overlap. The plan language module reads it together with the plan
// (mgl/engine_coverage.h). Qt-free.
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/score.h"

namespace mg {

struct EngineBars {
    std::string engine;
    int from = 1, to = 1;
    bool operator==(const EngineBars&) const = default;
};

// Adds a span at the end; one that continues the last span of the same engine makes it longer.
void appendEngineBars(std::vector<EngineBars>& bars, const EngineBars& span);
// `bars` after from..to were written again as `written` says (which holds only bars inside from..to).
std::vector<EngineBars> overlayEngineBars(const std::vector<EngineBars>& bars, int from, int to, const std::vector<EngineBars>& written);

struct EngineRecord {
    bool exceptPlan = false;  // the plan counts for all other bars
    std::vector<EngineBars> bars;
};
std::optional<EngineRecord> readEngineRecord(std::string_view text);  // nullopt: it cannot be read
std::string engineRecordText(const EngineRecord& record);

inline std::string engineRecordKey(StableId track) { return "engines.bars." + std::to_string(track); }

// A song that was made from a plan has this metadata entry.
inline constexpr const char* kPlanCompilerMetadata = "mgl.compiler";

// Notes made by `engine` outside the plan tools, for bars from..to. A song without plan and record needs no record: its
// track names its engine. A record that cannot be read is left alone.
void noteEngineBars(Composition& song, StableId track, int from, int to, const std::string& engine);

}  // namespace mg
