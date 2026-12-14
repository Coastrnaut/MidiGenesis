#pragma once
// MG-2232: which engine wrote which bars of a track. A track that was never changed follows its plan. When the plan tools
// change the engine or write some bars again, or bars are regenerated elsewhere, a short record in the song says so
// (core/engine_record.h).
// Qt-free, offline, deterministic.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/engine_record.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/ast.h"

namespace mg::mgl {

using mg::EngineBars;
using mg::overlayEngineBars;

// What the plan says for the track of this name; sections without an engine, or in which it does not play, are left out.
std::vector<EngineBars> plannedEngineBars(const Document& plan, const std::string& track);

// The record of the track, else the plan. nullopt: the record cannot be read.
std::optional<std::vector<EngineBars>> engineBars(const Document& plan, const Composition& song, const Track& track);

// True when the plan has no track of this name and no complete record stands in for it, as after a track was renamed: then nobody
// knows which engine wrote its bars.
bool planLost(const Document& plan, const Composition& song, const Track& track);

// Keeps `bars` as the record of the track; without a record when the plan says the same.
void setEngineBars(const Document& plan, Composition& song, const Track& track, const std::vector<EngineBars>& bars);

// [{engine, bars: [{from, to}]}] in the order of their first bar; nullopt when one engine wrote the track and the track
// names it, when the record cannot be read, or when the
// sections of the song are no longer those of the plan.
std::optional<Json> engineListJson(const Document& plan, const Composition& song, const Track& track);
const char* engineListSchema();

}  // namespace mg::mgl
