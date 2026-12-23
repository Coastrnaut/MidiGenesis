#pragma once
// Context compression (MG-220). Contract: specs/220-mg-220-context-compression/contracts/context-api.md.
// Deterministic, bounded symbolic summaries of a composition snapshot for provider requests: section anchors, track
// summaries, motif library, bar features at the most detailed level that fits the byte budget (every bar, runs of
// identical bars, or per-section aggregates), plus every lock and reference id (content revision, section labels,
// track names, motif names and identities, constraint ids), which are never dropped: if they cannot fit, the summary
// is refused (orch.ctx.budget_too_small) rather than truncated. Each role's needed information classes are kept at
// every detail level. Exact notes are retrieved on demand by track and bar range or by note id (bounded). The summary
// holds no title, no file paths and no secrets (MG-179 minimization); constraint values are redacted, and one over 120 bytes
// is cut and says so: "shortened_from_bytes" beside it holds its full size (MG-4314). Token
// counts are estimated as bytes / 4 (a stated approximation, not a tokenizer). Part of mg_core (ADR 0003).
// Last resort (chore C24): when even the per-section summary without every droppable class the role does not need is
// over budget, the per-section features leave out their section label (the sections list holds it, in the same order
// and with the same start bar as the feature's `from`); summaries that fit before are unchanged.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/orchestration/state.h"

namespace mg::orch {

inline constexpr std::size_t kMinContextBytes = 1024;
inline constexpr std::size_t kMaxContextBytes = 65536;
inline constexpr std::size_t kBytesPerTokenEstimate = 4;
inline constexpr std::size_t kMaxConstraintValueInContext = 120;
inline constexpr std::size_t kMaxRetrievedNotes = 1024;

enum class ContextDetail { Bars, Runs, Sections };
std::string contextDetailName(ContextDetail d);  // bars | runs | sections

// Information classes: locks, references, sections, tracks, chords, key, meters, density, registers, velocities,
// motifs, motif_notes, energy, constraints, constraint_values.
std::vector<std::string> roleContextNeeds(std::string_view role);

struct ContextOptions {
    std::string role;                       // role id whose needs are kept ("" = general)
    std::size_t maxBytes = 8192;            // 1024..65536
    std::optional<std::size_t> maxTokens;   // when set, the budget is min(maxBytes, 4 x maxTokens) (>= 256 tokens)
    int focusFromBar = 0, focusToBar = 0;   // optional 1-based window kept at bar detail (0 = none), at most 64 bars
};

struct ContextSummary {
    Json context;
    std::string text;  // compact canonical JSON of `context`
    std::size_t bytes = 0, budget = 0, estimatedTokens = 0;
    ContextDetail detail = ContextDetail::Bars;
    std::vector<std::string> needs;    // the role's information classes (all kept)
    std::vector<std::string> omitted;  // optional classes dropped to fit
    std::string error;                 // orch.ctx.bad_options | orch.ctx.budget_too_small
    bool ok() const { return error.empty(); }
};
ContextSummary compressContext(const Snapshot& snapshot, const ContextOptions& options = {});

// MG-2380: output headroom for the request preview. From the model's context window (absent or <= 0 = not stated; never
// guessed), the estimated input tokens (bytes / 4, labelled an estimate) and the requested output limit: the tokens left
// (max(0, window - input)), whether the requested output fits (unknown without a window or an output limit) and the
// shortfall. Pure: it never changes the context, so nothing is dropped to make room.
struct OutputHeadroom {
    std::optional<std::int64_t> window;
    std::int64_t estimatedInput = 0;
    std::int64_t requestedOutput = 0;
    std::optional<std::int64_t> left;
    std::optional<bool> fits;
    std::int64_t shortfall = 0;
    std::string line;
};
OutputHeadroom outputHeadroom(std::optional<std::int64_t> windowTokens, std::int64_t estimatedInputTokens, std::int64_t requestedOutputTokens);

struct NoteQuery {
    std::string track;           // required unless ids are given
    int fromBar = 1, toBar = 1;  // 1-based inclusive range by note start
    std::vector<StableId> ids;   // when non-empty: exactly these notes (any track)
    std::size_t maxNotes = 256;  // 1..1024
};
struct RetrievedNote {
    StableId id = 0;
    std::string track;
    int bar = 1;
    Tick start = 0, duration = 0;
    int pitch = 60, velocity = 90;
    bool locked = false;
    bool operator==(const RetrievedNote&) const = default;
};
struct NoteRetrieval {
    std::vector<RetrievedNote> notes;  // by track order, then start, pitch, id
    std::vector<StableId> missing;     // requested ids not found
    std::string revision;              // the snapshot content revision the notes belong to
    bool truncated = false;
    std::string error;                 // orch.ctx.bad_query
};
NoteRetrieval retrieveNotes(const Snapshot& snapshot, const NoteQuery& query);
Json retrievalToJson(const NoteRetrieval& r);

}  // namespace mg::orch
