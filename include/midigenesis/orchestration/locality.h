#pragma once
// Locality measure (MG-1938, contract specs/1938-mg-1938-song-workspace-researcher-measure/contracts/measures.md): the
// number of notes outside an edit's declared tracks and bars that differ from the base, with the number of outside
// notes as the denominator. A secondary by-construction measure, never a quality or user-outcome claim.
// Part of mg_core: no Qt, no network.
#include <cstddef>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/orchestration/result_ingestion.h"

namespace mg::orch {

inline constexpr std::size_t kMaxLocalityExamples = 20;

struct LocalityExample {
    std::string track;
    int bar = 0;        // 1-based start bar (base position when the note is in the base, else result position)
    std::string what;   // added | removed | changed
};

struct LocalityCount {
    std::size_t changed = 0;  // outside notes that differ from the base
    std::size_t outside = 0;  // denominator: notes (base and result, by stable id) outside every declared scope
    std::vector<LocalityExample> examples;  // at most kMaxLocalityExamples
};

// Notes are matched by stable id. A note's position is (track name, 1-based start bar) in its own song. It is outside
// when no position it has (base, result) is covered by a scope: whole song, or the bar inside [fromBar, toBar] and the
// scope's track list empty or naming the track. Changed: only in one song, or a different track or any note field.
LocalityCount measureLocality(const Composition& base, const Composition& result, const std::vector<IngestScope>& scopes);

// "locality: C of N notes outside the declared scope changed (secondary by-construction measure, not a quality or
// user-outcome claim)".
std::string localityReportLine(const LocalityCount& count);

}  // namespace mg::orch
