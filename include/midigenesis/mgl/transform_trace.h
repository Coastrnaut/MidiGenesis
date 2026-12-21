#pragma once
// MG-3832 (extends MG-670): what was done to the material of a plan, kept after the compile. One step per part and
// section (and one per patch and part): where the notes come from, what was done to them and how many there are. Read
// from the compile result (source map, theme statements, engine fallbacks, pad and bass repairs); nothing is guessed from
// the notes. The trace is rebuilt from the plan each time and never written into a song. Contract:
// specs/3832-mg-3832-reproduce-identities-and-trace/contracts/reproduce-report.md. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"

namespace mg::mgl {

struct CompileResult;

struct TraceStatement {
    int statement = 1;  // in the section, from 1
    int bar = 1;        // score bar, from 1
    std::string operation;
    std::size_t notes = 0;
    bool operator==(const TraceStatement&) const = default;
};

struct TraceFallback {
    std::string requested, used, code;
    bool operator==(const TraceFallback&) const = default;
};

struct TraceStep {
    std::string track, section;  // section empty for a patch
    int bar = 1;                 // of the first note, from 1
    std::string origin;          // "engine:<id>", "theme:<name>", "phrase:<name>", "patch", "base_lock" or "unattributed"
    std::string operation;       // what was done, in words
    std::size_t notes = 0;       // > 0; the steps add up to the notes of the song
    std::vector<TraceStatement> statements;  // theme and phrase steps
    std::optional<TraceFallback> fallback;   // another engine wrote the section
    std::vector<std::string> repairs;        // reasons of the pad and bass guard
    bool operator==(const TraceStep&) const = default;
};

struct TransformTrace {
    std::vector<TraceStep> steps;
    std::size_t notes = 0;  // of the compiled song
    bool operator==(const TransformTrace&) const = default;
};

// Empty when the plan did not compile.
TransformTrace transformTrace(const CompileResult& compiled);
Json transformTraceJson(const TransformTrace& trace);

}  // namespace mg::mgl
