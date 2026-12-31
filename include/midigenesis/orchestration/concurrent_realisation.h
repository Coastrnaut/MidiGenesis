#pragma once
// Concurrent role realisation experiment (MG-1276; contract specs/1276-mg-1276-concurrent-role-realisation-from-one-
// mgl-plan/contracts/concurrent-realisation.md). One MGL plan is compiled and its notes cleared; the concurrent arm
// realises it with one role job per track in one MG-373 parallel batch, the single arm with one whole-song job. Both
// arms are scored per track (notes, chord-tone share, outcome) and merge-checked with the MG-745 semantic findings
// against the plan. Offline only: a provider that is not a mock is refused before any send, as are plans that do not
// compile or have no pitched track. A dry plan lists the calls each arm would make and sends nothing. Part of mg_core:
// no Qt, no network.
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/orchestration/result_ingestion.h"

namespace mg::orch {

struct RealisationOptions {
    bool dryPlan = false;
    int workers = 4;
    // MG-4768 test seam: what the task of a part declares. Empty = the part, for the whole song.
    std::function<IngestScope(const Track& part, const IngestScope& scope)> declaredScope;
};

struct TrackScore {
    std::string track;
    std::string role;
    std::string outcome;                  // concurrent: the track job's MG-373 outcome; single: the whole-song job's
    std::size_t notes = 0;
    std::optional<double> chordToneTime;  // absent for percussion tracks
};

struct MergeCheckResult {
    bool ran = false;
    std::size_t findings = 0;
    std::vector<std::string> keys;  // sorted semantic finding keys
};

struct ArmReport {
    std::string arm;  // concurrent | single
    int plannedCalls = 0;
    int calls = 0;
    std::vector<TrackScore> tracks;  // plan track order
    MergeCheckResult mergeCheck;
};

struct RealisationReport {
    std::string planHash;  // SHA-256 of the plan text
    bool dryPlan = false;
    ArmReport concurrent;
    ArmReport single;
    std::string digest() const;  // SHA-256 of realisationReportJson
};

Json realisationReportJson(const RealisationReport& report);

// Errors (all before any send): orch.realise.not_offline, orch.realise.plan, orch.realise.no_tracks; then workspace or
// MG-373 batch errors.
Result<RealisationReport> runConcurrentRealisation(std::string_view mglPlan, ai::ModelProvider& provider,
                                                   const RealisationOptions& options = {});

}  // namespace mg::orch
