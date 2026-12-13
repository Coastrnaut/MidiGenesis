#pragma once
// Fair A/B pair (MG-1384). Contract: specs/1384-mg-1384-a-b-player-musician-interact-part-3/contracts/fair-ab.md.
// The person asks for two candidates that differ in one setting only, made on one track, the same bars, starting version
// and seed. "Fits the other tracks" is compared with the plain offline regeneration (MG-594 action); "repeats the motif"
// needs the fitting as well, so it is compared with "fits the other tracks" (MG-457 variant jobs on the same task). Both seeds are read back from the stored job records, never from the request,
// so "fair" is a statement about what was recorded. Offline only; the branch is never written. Part of mg_core: no Qt,
// no network.
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/task_lifecycle.h"
#include "midigenesis/orchestration/variant_jobs.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

// The one setting that side B has and side A doesn't.
enum class FairSetting { FitsTracks, FitsTracksMotif };
std::string_view fairSettingName(FairSetting s);   // fits-tracks | fits-tracks-motif
std::string_view fairSettingWords(FairSetting s);  // "fits the other tracks" | "fits the other tracks and repeats the song's motif"

struct FairPairRequest {
    StableId track = 0;
    int fromBar = 0, toBar = 0;  // 1-based inclusive; 0 and 0 = the whole song
    std::uint64_t seed = 1;      // 0..2^53-1
    FairSetting setting = FairSetting::FitsTracks;
};

struct FairPair {
    ws::TaskId task;
    std::string a, b;        // MG-363 candidate record hashes
    std::string plain;       // FitsTracksMotif: the plain candidate made on the way, kept as an ordinary one; else empty
    std::uint64_t seed = 0;  // recorded, equal for both
    bool sameNotes = false;  // the setting changed nothing; the store keeps equal notes once, so a == b then
};

// The way a side was made; Other = a model or a label that isn't one of ours.
enum class SideMethod { Other, Plain, FitsTracks, FitsTracksMotif };

// How one stored candidate was made, as far as its records say.
struct CandidateOrigin {
    bool recorded = false;  // a variant job record names this candidate
    std::uint64_t seed = 0;
    std::vector<std::string> tracks;
    bool wholeSong = false;
    int fromBar = 0, toBar = 0;
    std::string baseRevision;
    SideMethod made = SideMethod::Other;
    std::string method;  // in words: "plain generation", a setting in words, or the recorded model label
    // "A: seed 7, track Lead, whole song, plain generation" | "B: no seed recorded"
    std::string text(std::string_view side) const;
};

struct FairVerdict {
    bool fair = false;
    std::vector<std::string> differences;  // plain sentences without a full stop
    std::string text() const;  // "Fair pair: ..." | "Not a fair pair: the seeds differ."
};

// Makes the pair on the head of `branch` as the person. Errors: fair_ab.track (no such track), fair_ab.track_name (two
// tracks have that name; the records name tracks by name), fair_ab.bars (outside the song), fair_ab.side_a, fair_ab.side_b (that side could not be made; the reason follows; a stored side A stays an
// ordinary candidate), ctx.*, orch.variant.*, ws.*.
Result<FairPair> makeFairPair(ws::WorkspaceService& song, SessionService& sessions, std::string_view branch, const FairPairRequest& request,
                              const TaskActor& actor, ws::IdGenerator& ids = ws::processIdGenerator(), VariantJobService::Clock clock = {});

// Reads the records of a stored candidate. A candidate that no variant job made gives recorded = false, not an error.
Result<CandidateOrigin> candidateOrigin(ws::WorkspaceService& song, SessionService& sessions, std::string_view recordHash);

// The same for two sides that are compared. Versions with equal notes are stored once, so one candidate can be the
// result of several jobs: of all its records the two that make a fair pair are returned, else the first of each side.
Result<std::pair<CandidateOrigin, CandidateOrigin>> pairOrigins(ws::WorkspaceService& song, SessionService& sessions, std::string_view recordA,
                                                                std::string_view recordB);

// Fair only when seed, tracks, bars and starting version of both are recorded and equal and the methods differ in
// exactly one setting: plain and FitsTracks, or FitsTracks and FitsTracksMotif, in either order.
FairVerdict judgeFairness(const CandidateOrigin& a, const CandidateOrigin& b);

}  // namespace mg::orch
