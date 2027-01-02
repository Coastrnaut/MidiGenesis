#pragma once
// Durable critique-revision loop (MG-374, owner amendment 2026-12-01). Contract:
// specs/374-mg-374-critique-revision-loop/contracts/durable-critique.md; records: data-model.md of the same feature.
// Runs the MG-219 bounded critique -> revise rounds one round at a time and persists every evaluated round - kept or
// rolled back - as an append-only workspace event (target finding with its cited measured values and exact bars,
// load and target deviation before/after, the exact MG-202 transaction as a patch blob, decision and reason), every
// kept round's cumulative version as one candidate on its own draft branch (MG-329 saveCandidate; never main), and one
// stop record. The loop is event sourced: resuming replays the kept transactions on the base and continues at the
// first round without a record with the same seeds, so an interrupted loop ends exactly like an uninterrupted one; a
// kept round whose candidate was stored before a crash finds that candidate again instead of storing it twice.
// Findings cite measured values that are recomputed before they are saved; values are symbolic measurements, never
// judgements of quality or taste. The critique and revision roles may consult three read-only evaluation tools bound to
// the loop's own versions (metric vector, metric localization, version comparison). Part of mg_core: no Qt, no network.
#include <functional>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/toolloop.h"
#include "midigenesis/core/result.h"
#include "midigenesis/generators/engine_swap.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/orchestration/critique_check_consistency.h"
#include "midigenesis/orchestration/critique_iteration.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kCritiqueRoundEvent = "critique.round";
inline constexpr const char* kCritiqueStoppedEvent = "critique.stopped";
inline constexpr const char* kCritiqueRoundSchema = "mg.critique.round/1";
inline constexpr const char* kCritiqueStoppedSchema = "mg.critique.stopped/1";
inline constexpr std::size_t kMaxReclassifiedBars = 64;  // MG-2707
inline constexpr const char* kMeasurementBasis =
    "Symbolic measurements of registered metrics; not a judgement of musical quality or taste.";

struct CritiqueCitation {
    std::string tool;    // "critic" (MG-216 finding) or a tool name (evaluate_diagnose)
    std::string metric;
    std::string kind;    // bar | track | phrase
    std::string track;   // track name for track slices, else ""
    int bar = 1;         // first bar, 1-based
    int bars = 1;
    double value = 0, typical = 0, deviation = 0;
    // MG-2672: false when the round's target finding was not in the measured critique (or had no bar): the record says
    // "located": false and carries no bar or bars, and the citation check refuses it. Contract:
    // specs/2672-mg-2672-extends-mg-701-frozen-critique-statement-generator-for-check/contracts/critique-round-citation.md.
    bool located = true;
    bool operator==(const CritiqueCitation&) const = default;
};

// MG-2301: a bar range the person wrote against the measured norm on purpose. A round whose measured revision changes,
// adds or removes a note starting in it (judged against the loop's base) is not kept. Contract:
// specs/2301-mg-2301-extends-mg-067-ai-critic/contracts/critique-exceptions.md.
struct CritiqueException {
    int bar = 1;          // first bar, 1-based, >= 1
    int bars = 1;         // >= 1; bar + bars - 1 <= the song's bars
    std::string reason;   // 1..200 bytes
    bool operator==(const CritiqueException&) const = default;
};
inline constexpr std::size_t kMaxCritiqueExceptions = 16;

// MG-2725: one note change of a round in MG-498 order (kind added | removed | modified).
struct RoundNoteChange {
    std::string kind;
    std::string track;  // shown track name (<= 64 bytes)
    int bar = 1, beat = 1;
    std::vector<std::string> fields;  // modified only, in MG-498 enum order (track | start | pitch | duration | velocity)
    struct Side {
        std::int64_t start = 0, duration = 0;
        int velocity = 0, pitch = 0;
        bool operator==(const Side&) const = default;
    };
    std::optional<Side> before, after;
    bool operator==(const RoundNoteChange&) const = default;
};
// changes <= 64 in MG-498 order, cut when more; counts equal notesAdded/notesRemoved/notesModified.
struct RoundNoteDiff {
    std::vector<RoundNoteChange> changes;
    bool cut = false;
    int added = 0, removed = 0, modified = 0;
    bool operator==(const RoundNoteDiff&) const = default;
};
inline constexpr std::size_t kRoundNoteChangesMax = 64;
// SHA-256 of the exported MIDI bytes before and after the round. error = orch.critique.render => hashes empty, changed false.
struct RoundRenderedChange {
    std::string beforeHash, afterHash;
    bool changed = false;
    std::string error;
    bool operator==(const RoundRenderedChange&) const = default;
};
// The rendered change of one round. `fingerprint` (empty = SHA-256 of the exported MIDI bytes) is a test seam: any
// exception it throws is recorded as error orch.critique.render with empty hashes and changed false (FR-003).
using MidiFingerprint = std::function<std::string(const Composition&)>;
RoundRenderedChange roundRenderedChange(const Composition& before, const Composition& after, const MidiFingerprint& fingerprint = {});

struct CritiqueRoundRecord {
    std::string loop;
    int round = 0;
    std::uint64_t seed = 0;
    std::string baseToken;
    bool kept = false;
    std::string reason;
    std::string findingId;
    CritiqueCitation citation;
    double loadBefore = 0, loadAfter = 0;
    std::size_t findingsBefore = 0, findingsAfter = 0;
    double deviationBefore = 0, deviationAfter = 0;  // target delta
    std::map<std::string, double> objectiveDelta;    // after - before per MG-219 objective
    int notesAdded = 0, notesRemoved = 0, notesModified = 0;
    std::string patchHash;      // blob (kind patch): canonical JSON of the MG-202 transaction
    std::string revisionAfter;  // mgl::revisionOf of the version after the round (kept) or before (rolled back)
    std::optional<std::string> candidateBranch, candidateRevision, candidateHash;  // kept rounds only
    // MG-2707: bars the round reclassified although their local value did not change (first kMaxReclassifiedBars, metric
    // then bar order) and how many there were; JSON fields written only when the total is above 0.
    std::vector<ReclassifiedBar> reclassified;
    std::size_t reclassifiedTotal = 0;
    std::vector<CritiqueException> exceptions;  // MG-2301: the loop's exceptions; JSON "exceptions" only when non-empty
    // MG-2725: what the round changed, for the person. Absent in MG-374-era records (readers accept that); JSON
    // revision_count, note_diff and rendered_change only when present. revisionCount = kept rounds up to and including
    // this one; the diff and fingerprint compare the version before the round with the version it evaluated.
    std::optional<int> revisionCount;
    std::optional<RoundNoteDiff> noteDiff;
    std::optional<RoundRenderedChange> renderedChange;
    bool operator==(const CritiqueRoundRecord&) const = default;
};

struct CritiqueStopRecord {
    std::string loop;
    std::string stop;    // max_rounds | no_findings | no_candidate | stagnation | budget | time | cancelled
    std::string detail;
    int rounds = 0, kept = 0;
    double finalLoad = 0;
    std::size_t finalFindings = 0;
    std::string baseToken;
    bool operator==(const CritiqueStopRecord&) const = default;
};

struct CritiqueLoopState {
    std::vector<CritiqueRoundRecord> rounds;  // round order
    std::optional<CritiqueStopRecord> stop;
};

struct CritiqueLoopConfig {
    std::string loop;    // [a-z0-9][a-z0-9_-]{0,47}
    ws::TaskId task;
    ws::Snapshot base;   // the version the loop revises (its branch is never written)
    std::optional<mgl::Document> plan;  // plan for MG-202 transactions; default: the base envelope's plan
    IterationOptions options;           // maxRounds, margin, patience, critic, revision, seed (offline)
    std::vector<CritiqueException> exceptions;  // MG-2301: 0..16; a resumed loop must pass the recorded ones
    // MG-4274: when set, the list of `base` on entry; each round this call keeps or replays writes its bars over in it. A loop
    // that had already stopped replays nothing and leaves the list as it is.
    std::vector<gen::EngineSwap>* engineSwaps = nullptr;
    // MG-3028: asked before each new round; yes stops the loop as cancelled, and the rounds already kept stay. Empty = never.
    std::function<bool()> cancelRequested;
};

class DurableCritiqueLoop {
public:
    explicit DurableCritiqueLoop(ws::WorkspaceService& service);
    // Runs at most `maxNewRounds` new rounds (resuming after the last record). Errors: orch.critique.loop,
    // orch.critique.options, orch.critique.base (the loop was recorded with another base), orch.critique.stale (the
    // base branch head moved), orch.critique.replay (stored records do not reproduce), ws.service.read_only, ws.*.
    // MG-2301: invalid exceptions, or exceptions different from the recorded ones on resume: orch.critique.options.
    Result<CritiqueLoopState> run(const CritiqueLoopConfig& config, int maxNewRounds = kMaxIterationRounds,
                                  const std::atomic<bool>* cancel = nullptr);
    Result<CritiqueLoopState> state(const ws::TaskId& task, const std::string& loop);

private:
    ws::WorkspaceService* service_;
};

// Recomputes the MG-216 critique of `score` and requires a finding equal on metric, kind, track, bar, bars, value,
// typical and deviation. Error orch.critique.citation names the first mismatching field.
Status verifyFindingCitation(const Composition& score, const CritiqueCitation& citation,
                             const std::vector<IntentConstraint>& constraints = {}, const CriticOptions& options = {});
// Recomputes the MG-272 localization of the cited metric and requires a slice of that kind and bar range (and track)
// with equal value and deviation. Error orch.critique.citation.
Status verifyToolCitation(const Composition& score, const CritiqueCitation& citation);

// The loop's versions the evaluation tools read; both must outlive the tools.
struct CritiqueToolContext {
    const Composition* current = nullptr;
    const Composition* previous = nullptr;  // optional; evaluate_compare refuses without it
};
// evaluate_metrics {family?}, evaluate_diagnose {metric, max_flagged?}, evaluate_compare {metric?}: strict, read-only,
// JSON results with "aesthetic_judgement": false and the measurement basis.
std::vector<ai::ClientTool> critiqueClientTools(const CritiqueToolContext& context);

// MG-2672: the citation a round record stores for the target finding `findingId` of the measured critique `before`:
// that finding's citation when it is there with a bar, otherwise an unlocated citation (located false; tool critic,
// the round's metric and track).
CritiqueCitation roundCitation(const CriticReport& before, const std::string& findingId, const std::string& metric, const std::string& track);

Json critiqueRoundToJson(const CritiqueRoundRecord& r);
Result<CritiqueRoundRecord> critiqueRoundFromJson(const Json& j);  // orch.critique.record
Json critiqueStopToJson(const CritiqueStopRecord& s);
Result<CritiqueStopRecord> critiqueStopFromJson(const Json& j);  // orch.critique.record

}  // namespace mg::orch
