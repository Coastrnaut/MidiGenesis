// MG-3595 (design v2 F8, minimum stage): score -> chart as a source-preserving refresh. A chart version (MG-3573)
// keeps its exact MG Chart text; after a person edits the score, refreshFromScore rebuilds the base score from that
// text on the import path, compares it with the current score under design v2 equality and returns either the saved
// text unchanged (verdict "unchanged"), the saved text plus an exact note and control delta bound to the source
// SHA-256 and the stable note ids (verdict "delta", proved by applying it back), or a refusal naming the first
// mismatch (verdict "refused"). Nothing is rewritten, flattened or stored. Qt-free, offline, deterministic.
#pragma once

#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/chart.h"

namespace mg::ws::chartproj {

inline constexpr const char* kRefreshSchema = "mg.chart.refresh/1";
inline constexpr const char* kDeltaSchema = "mg.chart.delta/1";

struct NoteDelta {
    std::string kind;  // insert | delete | replace
    int lane = 0;
    std::string laneName;
    StableId id = 0;
    std::optional<Note> before, after;
    std::optional<chart::NoteTrace> trace;  // delete and replace: the base note's trace
    int fanOut = 0;                         // base notes made from the same (root) source event
};

struct ControlDelta {
    std::string kind;  // insert | delete | replace
    int lane = 0;
    std::string laneName;
    int at = 0;  // position in the base lane's control list (the insert point for inserts)
    std::optional<ControlEvent> before, after;
};

struct RefreshRefusal {
    std::string code, message;
};

struct RefreshResult {
    std::string verdict;  // unchanged | delta | refused
    std::string revision, dialect, timing, writer, sourceSha256;
    std::string text;  // the kept source, byte for byte (empty when there is none)
    std::vector<NoteDelta> notes;
    std::vector<ControlDelta> controls;
    bool reproduces = false;
    std::vector<RefreshRefusal> refusals;
    std::string mismatch;  // the first difference that cannot be carried (refused only)
    Json diagnostics = Json::array();  // F1 findings as F1 writes them
    std::vector<std::string> lockedLanes;
    std::vector<StableId> lockedNotes;
    std::vector<std::string> lockChanges, otherChanges;
    int baseNotes = 0, currentNotes = 0, traced = 0, traceCollisions = 0;
};

// Every verdict, refusals included, is a successful result; an error is an internal fault only.
// `revision` is echoed so the CLI and MCP objects name the version they read.
Result<RefreshResult> refreshFromScore(const Composition& score, const std::string& revision = {});
Json refreshJson(const RefreshResult& r);

namespace detail {
// Test seam: the base score with the delta applied (FR-007).
Composition applyDelta(const Composition& base, const RefreshResult& r);
// Test seam: the refresh with one trace of the rebuilt chart removed, to prove chart.refresh.untraced.
Result<RefreshResult> refreshDroppingOneTrace(const Composition& score, const std::string& revision);
}  // namespace detail

}  // namespace mg::ws::chartproj
