#pragma once
// MG-3649: the directive-to-occurrence edit trace (mg.edit.trace/1) of one lane and section of a chart edit. It joins
// the four note id schemes: the extraction scope index, the MG-3595 note trace key, the `events` MIDI id of the before
// and after bytes, and (through scope_sha256 and scope_index) the review evidence event id. The occurrence id is the
// `events` id, so no new scheme is made. Qt-free, offline, deterministic. Contract: specs/3649-mg-3649-edit-trace.
#include <array>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/mgl/chart.h"

namespace mg::chart {

inline constexpr const char* kEditTraceSchema = "mg.edit.trace/1";

struct TraceRequest {
    Dialect dialect = Dialect::Funk;
    std::string lane;            // lane code
    int section = 1;             // 1-based
    std::string before, after;   // chart sources ("" before: nothing existed)
    std::string scopeSha256;     // the extraction scope digest, "" when none
    Json directives = Json::array();  // [{op, request_index, generator?}]; lane, section and index are filled in
    // MG-3692: a directive's `generator` object is copied onto it, and every occurrence of that directive carries
    // `generator` "strategy@version". afterDirective assigns added and changed occurrences by their after note
    // (section-relative {start, duration, pitch, velocity}, each entry used once); a directive whose generator has
    // basis "declared" gets traced_notes, the number of its entries found. Nothing is added when no directive has one.
    std::vector<std::pair<std::array<int, 4>, int>> afterDirective;
    // Index mode (chart-morph): per before scope index (from 1), the note it became, section-relative
    // {start, duration, pitch, velocity}; nullopt when it was removed. Without it the `events` pairing is used.
    bool indexed = false;
    std::vector<std::optional<std::array<int, 4>>> afterOf;  // [i-1] for scope index i
    std::map<int, int> directiveOf;                           // scope index -> directive (default 0)
    std::map<int, std::string> removedReason;                 // scope index -> omission reason
    std::map<int, Json> reverted;                             // scope index -> {to, reason}
    std::map<int, Json> trimmed;                              // scope index -> {duration_before, duration_after}
    int addedDirective = 0;                                   // directive of notes with no before
};

// The trace (schema, dialect, lane, section, begin_tick, end_tick, scope_sha256, before_sha256, after_sha256,
// directives, occurrences, counts). Fails only when a source does not compile or the lane or section is unknown.
Result<Json> editTrace(const TraceRequest& request);

}  // namespace mg::chart
