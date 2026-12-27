#pragma once
// One-bar diff request (MG-2206). Contract: specs/2206-mg-2206-rs-003-residual-base-revision-and-stale-refusal-exist-a-mg-1/
// contracts/bar-diff-request.md. After the musician edits one bar, the next AI request carries only that bar (before and
// after the edit) and its available immediate neighbours (one bar each side, clamped at the song start and end), plus
// the base revision id the request was prepared against. The window is the MG-488 scoped context, so private tracks,
// metadata and names follow the same rules. A request whose base is no longer the branch head is refused as stale, at
// build time and again by the send gate, and then nothing is sent. Pure: no Qt, no network, no I/O; part of mg_core.
// The private tracks and regions of this file are those the calling code names. The private marks that a person sets are
// another thing: ai/private_gate.h keeps such a song away from every AI as a whole (MG-4338).
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/context_scope.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::ai {

inline constexpr const char* kBarDiffKind = "mg.bar_diff/1";

struct BarDiffInput {
    const Composition* base = nullptr;    // the song at baseRevision
    const Composition* edited = nullptr;  // the song after the musician's edit
    std::string baseRevision;             // "rev_..." (required)
    std::string headRevision;             // the branch head now; set and different from baseRevision: stale
    std::vector<StableId> privateTracks;  // never shared (MG-488)
    PrivacyPolicy policy;
    std::string model;
    std::string system;
    std::string instruction;  // the musician's sentence (redacted by the privacy layer when sent)
    int maxTokens = 1024;
};

struct BarDiffRequest {
    std::string baseRevision;
    int changedBar = 0, firstBar = 0, lastBar = 0;  // 1-based window
    bool beforeAvailable = false, afterAvailable = false;
    Json payload;        // kind, base_revision, window, context, changed_bar_before
    std::string text;    // compact JSON of payload (deterministic)
    StructuredRequest request;  // system + one user turn; no tools, no output schema, no grammar
};

// 1-based bars whose shared (non-private) notes or controller events differ, ascending and unique. Notes count by
// their onset bar (start, duration, pitch, velocity, articulation, locked); controller events by their tick. Tracks are
// matched by stable id; a track present on one side only counts for every bar where it has events.
std::vector<int> changedBars(const Composition& base, const Composition& edited, const std::vector<StableId>& privateTracks);

// Errors: ai.bar_diff.no_base, ai.bar_diff.no_change, ai.bar_diff.not_one_bar, ai.bar_diff.private_only,
// ai.bar_diff.stale, and the MG-488 context.* errors.
Result<BarDiffRequest> buildBarDiffRequest(const BarDiffInput& in);

// ai.bar_diff.stale when headRevision differs from the request's base revision.
Status checkBarDiffBase(const BarDiffRequest& r, std::string_view headRevision);

// Checks the base first; on a stale base returns the error and never calls provider.send.
Result<StructuredResponse> sendBarDiff(ModelProvider& provider, const BarDiffRequest& r, std::string_view headRevision);

}  // namespace mg::ai
