#pragma once
// Change footprints (MG-206), split out of coordinator.h (MG-362) so that modules which only need footprints do not
// pull in the coordinator's session types (which share names with the MG-359 session service). Definitions live in
// src/orchestration/coordinator.cpp; coordinator.h includes this header, so existing users are unchanged.
// Part of mg_core: no Qt, no network.
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/mgl/transaction.h"

namespace mg::orch {

struct Footprint {
    bool whole = false;                            // plan revision / revert
    std::set<std::pair<std::string, int>> cells;   // (track, 1-based bar)
    std::set<std::string> tracks;                  // whole-track changes (track properties)
    std::set<int> chordBars;                       // 1-based bars of changed chords
    std::set<std::string> planPaths;               // changed plan pointers, section and constraint keys
    bool empty() const { return !whole && cells.empty() && tracks.empty() && chordBars.empty() && planPaths.empty(); }
    std::vector<std::string> describe() const;     // "*" | "TRACK@bar" | "track:TRACK" | "chord@bar" | "plan:/p"
};
// Footprint of everything that differs between two projects.
Footprint footprintBetween(const mgl::Project& before, const mgl::Project& after);
// Overlapping cells in describe() form; empty when disjoint.
std::vector<std::string> overlapCells(const Footprint& a, const Footprint& b);

}  // namespace mg::orch
