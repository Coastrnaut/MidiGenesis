#pragma once
// MG-2232: which engine wrote which bars of a track. A track that was never changed follows its plan. When the plan tools
// change the engine or write some bars again, the truth is kept in a short record in the song's metadata:
// "engines.bars.<track id>" = "1-4=bass_root_fifth;5-8=bass_walking" (bars from 1, both ends included, in order, no overlap).
// Qt-free, offline, deterministic.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/ast.h"

namespace mg::mgl {

struct EngineBars {
    std::string engine;
    int from = 1, to = 1;
    bool operator==(const EngineBars&) const = default;
};

// What the plan says for the track of this name; sections without an engine, or in which it does not play, are left out.
std::vector<EngineBars> plannedEngineBars(const Document& plan, const std::string& track);

// The record of the track, else the plan. nullopt: the record cannot be read.
std::optional<std::vector<EngineBars>> engineBars(const Document& plan, const Composition& song, const Track& track);

// Keeps `bars` as the record of the track; without a record when the plan says the same.
void setEngineBars(const Document& plan, Composition& song, const Track& track, const std::vector<EngineBars>& bars);

// `bars` after from..to were written again as `written` says (which holds only bars inside from..to).
std::vector<EngineBars> overlayEngineBars(const std::vector<EngineBars>& bars, int from, int to, const std::vector<EngineBars>& written);

// [{engine, bars: [{from, to}]}] in the order of their first bar; nullopt when the track has fewer than two engines or its
// record cannot be read.
std::optional<Json> engineListJson(const Document& plan, const Composition& song, const Track& track);
const char* engineListSchema();

}  // namespace mg::mgl
