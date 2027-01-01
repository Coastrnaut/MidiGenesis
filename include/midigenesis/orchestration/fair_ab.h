#pragma once
// Fair A/B pair (MG-1384). Contract: specs/1384-mg-1384-a-b-player-musician-interact-part-3/contracts/fair-ab.md.
// The person asks for two candidates that differ in one setting only, made on one track, the same bars, starting version
// and seed. "Joins the bars around it" (MG-1061: the track's held note and the chords at the edges) is compared with the plain
// offline regeneration (MG-594 action); "repeats the motif of the bar before" (MG-1062) needs the joining as well, so it is
// compared with that (MG-457 variant jobs on the same task). Neither listens to the other tracks; until amendment 001 the
// names said so, and records made before it carry the old names. Both seeds are read back from the stored job records, never from the request,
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
// MG-3560: Listens ("fits the other tracks": no new note clashes with another pitched track sounding at the same time) is
// compared with the plain version; ListensMotif (that, and every section start opens with the song's motif) with Listens.
// Both work on bars or the whole song. Contract: specs/3560-mg-3560-setting-listens-to-other-tracks/contracts/listening-settings.md.
enum class FairSetting { JoinsBars, JoinsBarsMotif, Listens, ListensMotif };
// "joins the bars around it" | "joins the bars around it and repeats the motif of the bar before" | "fits the other tracks" |
// "fits the other tracks and repeats the song's motif"
std::string_view fairSettingWords(FairSetting s);

struct FairPairRequest {
    StableId track = 0;
    int fromBar = 0, toBar = 0;  // 1-based inclusive; 0 and 0 = the whole song
    std::uint64_t seed = 1;      // 0..2^53-1
    FairSetting setting = FairSetting::JoinsBars;
};

struct FairPair {
    ws::TaskId task;
    std::string a, b;        // MG-363 candidate record hashes
    std::string plain;       // JoinsBarsMotif, ListensMotif: the plain candidate made on the way, kept as an ordinary one; else empty
    std::uint64_t seed = 0;  // recorded, equal for both
    std::string motifReport; // JoinsBarsMotif: what the motif step did on side B (edit::motifReportText); else empty
    bool sameNotes = false;  // the setting changed nothing; the store keeps equal notes once, so a == b then
};

// The way a side was made; Other = a model or a label that isn't one of ours.
enum class SideMethod { Other, Plain, JoinsBars, JoinsBarsMotif, Listens, ListensMotif };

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
    // "A: seed 7, track Lead, bars 5-8, plain generation" | "B: no seed recorded". A record from before amendment 001 that has a
    // setting on the whole song says as well that the setting changed nothing there.
    std::string text(std::string_view side) const;
};

struct FairVerdict {
    bool fair = false;
    std::vector<std::string> differences;  // plain sentences without a full stop
    std::string text() const;  // "Fair pair: ..." | "Not a fair pair: the seeds differ."
};

// Whether this pair can be made from this song: fair_ab.track (no such track), fair_ab.track_name (two tracks have that name;
// the records name tracks by name), fair_ab.bars (outside the song), fair_ab.no_bars_around (nothing to join: the whole song,
// or both neighbouring bars are empty), fair_ab.no_motif (no bar before, or fewer than two notes of the track in it). MG-3560
// settings: fair_ab.drum_track (drums have no pitch to fit), fair_ab.no_other_tracks (no other pitched, unmuted track plays in
// the chosen bars), fair_ab.no_motif (ListensMotif: the track has no bar with two notes). Reads
// only. The panel asks it to grey out what can't work, and makeFairPair asks it before anything is stored.
Status checkFairRequest(const Composition& song, const FairPairRequest& request);

// Makes the pair on the head of `branch` as the person. Errors: those of checkFairRequest, fair_ab.side_a, fair_ab.side_b (that side could not be made; the reason follows; a stored side A stays an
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
// exactly one setting: plain and JoinsBars, JoinsBars and JoinsBarsMotif, plain and Listens, or Listens and ListensMotif,
// in either order.
FairVerdict judgeFairness(const CandidateOrigin& a, const CandidateOrigin& b);

}  // namespace mg::orch
