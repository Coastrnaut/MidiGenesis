#pragma once
// MG-768 (R6-103): the autonomous album loop. One album run:
//  1. splits the album budget per track in plan order (equal shares, the remainder to the last) and records the split;
//  2. pass 0 runs the MG-758 song loop for every track on its own draft branch;
//  3. runs the album checks with the existing functions, never a copy: palette and harmonic signature (MG-695
//     checkAlbumConstraints), near-duplicate guard (MG-746 albumDuplicates), motif map coverage over chance (MG-703
//     albumMotifMap), key, tempo and seam relations (MG-759 relationsReport) and sequencing (MG-765 albumSequence, a
//     measured percentile, not a pass or fail check). The checks that pass after the first album check are `held`;
//  4. each pass locates the first repairable album fault with the MG-763 album codes (classifyAlbum). A seam fault
//     goes to the later track, or to the earlier one when the later one is locked, else `lock`. Seam metric bands are
//     never repair targets: the seam metrics are held-out guards. The pass then repairs only that track by
//     re-running its song loop on a new branch with seed = seed + 1000 * pass + track index, and re-checks the album.
//     The repair is reverted (`held_broken`) when a held check fails, and (`not_better`) when neither the located
//     fault cleared nor the album improved; otherwise it is `accepted`.
// Album stop rules in order: satisfied, budget_*, patience, max_album_passes, cancelled; `no_tracks` without track
// plans. One MG-762 decision log on the album session covers the run: the budget split, one record per track loop
// (its branch and log run), the album check per pass and every repair with its fault code and reason.
// Branches: the album session's draft `auto-album/run-N`, the tracks' drafts `auto-album/run-N/<id>` and each repair
// attempt `auto-album/run-N/<id>/p<pass>`. Every branch is a draft. The album loop never promotes and never changes
// main. MG-1111 (owner 2026-12-10, "Auto album saves an album"): when the run has tracks it stores its album as the
// next album revision of the workspace (ws::AlbumService, on top of the current head, as the person): the brief's album
// with each track naming the branch it ended on, so the album commands read the album the run made; the result and the
// album_stop record carry its token and number. Deterministic: no wall-clock value in results or records. Offline: plan texts, or the mock
// provider scripts of mg.auto.mock_script/1 for repairs; nothing is sent anywhere, 0 USD. Part of mg_core: no Qt, no
// network, no file I/O.
// Contract: specs/768-mg-768-autonomous-album-production-loop/contracts/auto-album.md.
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/composer/album.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/autonomous_mode.h"
#include "midigenesis/orchestration/key_recheck_rule.h"  // MG-4237
#include "midigenesis/orchestration/autonomy_log.h"
#include "midigenesis/orchestration/autonomy_loop.h"
#include "midigenesis/orchestration/autonomy_stop.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/service.h"

namespace mg::composer {

inline constexpr const char* kAlbumBriefSchema = "mg.auto.album_brief/1";
inline constexpr const char* kAlbumScriptsSchema = "mg.auto.album_scripts/1";
inline constexpr const char* kAlbumRunSchema = "mg.auto.album_run/1";
inline constexpr const char* kAlbumBranchPrefix = "auto-album/run-";

struct AlbumBudget {
    std::int64_t evaluations = 64;  // >= 1
    std::int64_t requests = 40;     // 0..10,000
    std::int64_t seconds = 3600;    // 1..604,800
    std::int64_t costMicros = 0;    // must be 0
};

struct AlbumRunOptions {
    album::Album album;                                    // bible, relation plan, tracks (album order)
    std::vector<std::string> trackPlans;                   // MGL plan text per album track (album order)
    std::map<std::string, orch::MockScript> mockScripts;   // track id -> mock script used for that track's repairs
    std::set<std::string> lockedTracks;                    // tracks never repaired (`lock`)
    std::string provider = "offline";                      // offline | mock (mock: repairs of scripted tracks)
    AlbumBudget budget;
    orch::StopRules stop;                                  // song-loop stop rules per track
    int maxAlbumPasses = 3;                                // 1..10
    int albumPatience = 1;                                 // >= 1
    std::uint64_t seed = 1;
    // Chore C57 (E32): the MG-746 near-duplicate guard inside the album loop. Unset: the guard runs (the behaviour before
    // the switch; nothing extra is recorded, so results and records are byte-identical). true (`--guard on`): the guard
    // runs and the setting is recorded. false (`--guard off`): albumDuplicates is not called, so no duplicate item or
    // fault exists and no track is repaired for a duplicate; the setting is recorded. Recorded in the run's `guard` and
    // in the album_budget decision record.
    std::optional<bool> duplicateGuard;
    bool guardPadBass = false;  // MG-1544: orch::LoopOptions::guardPadBass of every track
    orch::KeyRecheckRule keyRecheck = orch::KeyRecheckRule::EstimateV1;  // MG-4237: orch::LoopOptions::keyRecheck of every track
};
// orch.auto.album.options (passes, patience, plan count, unknown locked or scripted track), orch.auto.budget_cap.
Status validateAlbumRunOptions(const AlbumRunOptions& o);
// MG-4262: compiles every track's song text before a run writes anything. orch.auto.loop.plan names each track whose text
// gives no song, with the line and the compiler's message. Whoever starts a run calls it; run() itself does not.
Status checkTrackPlans(const AlbumRunOptions& o);

struct AlbumRepair {
    int pass = 0;
    std::string track;
    std::string code;      // MG-763 album code of the located fault
    bool accepted = false;
    std::string reason;    // accepted | held_broken | lock | not_better
    std::string branch;    // the repair attempt's branch ("" for lock)
    // MG-3016: the album score (satisfied album checks, located faults) before the repair, and of the candidate song when
    // the track's loop realised one that the album checks measured (accepted, held_broken, not_better with a song).
    struct Score {
        int satisfied = 0;
        std::size_t faults = 0;
    };
    Score before;
    std::optional<Score> after;
    // The decision log's album_repair step (unchanged by MG-3016: record chains and hashes stay the same).
    Json toJson() const;
    // MG-3016: the entry of the run result's `repairs`: toJson() plus `name` (the code's meaning in the frozen failure
    // taxonomy mg-763/1, only with a code), `score_before`, and with a candidate `score_after`, `score_difference`
    // (after minus before) and `kept` ("after" only for accepted, else "before").
    Json resultJson() const;
};

// MG-1111: the album revision a run stored.
struct AlbumStored {
    std::string token;         // "a<number>-<hash>"
    std::uint64_t number = 0;  // 1, 2, ...
    // MG-4154 (research reading 2): one line per track whose song values the album cannot hold, so they were not stored
    // (the album lists them from the song). JSON album.notes, only when there is one.
    std::vector<std::string> notes;
};

// MG-4262: a track that ended the run without a song, and why its last song loop stopped.
struct AlbumMissingTrack {
    std::string track, title;
    std::string code;  // the code of the stop, for example plan_malformed:mgl.syntax.chord, else the loop's outcome
};
// MG-4262: what the compiler said about the song a track ended with.
struct AlbumTrackWarnings {
    std::string track;
    std::vector<std::string> warnings;  // orch::LoopRun::songWarnings
    std::vector<gen::EngineSwap> engineSwaps;
};

struct AlbumRun {
    std::string outcome;  // satisfied | tracks_missing | patience | max_album_passes | budget_* | cancelled | no_tracks
    int passes = 0;       // repair passes run (pass 0, the track loops, not counted)
    std::vector<int> trackRuns;          // decision-log run number of each track's pass-0 loop (album order)
    std::vector<std::string> trackBranches;  // current draft branch of each track (album order); "" for a missing one
    std::vector<AlbumMissingTrack> missingTracks;    // MG-4262: "missing_tracks" and "track_warnings", only when there are any
    std::vector<AlbumTrackWarnings> trackWarnings;
    Json budgetSplit;
    Json checks;                         // album check results per check round (0 = after pass 0)
    std::vector<std::string> held;       // check ids satisfied after the first album check (sorted)
    std::vector<AlbumRepair> repairs;
    int run = 0;                         // MG-1137: album run number (the N of auto-album/run-N)
    std::string branch;                  // the album session's draft branch
    std::string finalRevision;           // sha256 over the tracks' final song revisions (album order)
    int logRun = 0;                      // decision-log index inside the album session, not a run number
    int evaluations = 0;
    int providerRequests = 0;
    // MG-4237, never serialised: the hint of each track-loop re-check step refused only for brief.key under estimate_v1.
    std::vector<std::string> keyHints;
    std::optional<bool> duplicateGuard;  // chore C57: the options' setting when given ("guard": "on"|"off"), else omitted
    std::optional<AlbumStored> album;    // MG-1111: "album": {"revision", "number"}; absent for no_tracks
    std::vector<std::string> notes() const;  // MG-4262: the sentences about missing tracks and warnings, for a person
    Json toJson() const;                 // schema mg.auto.album_run/1; also the album_stop record body (unchanged by MG-3016)
    Json resultJson() const;             // MG-3016: toJson() with each `repairs` entry as AlbumRepair::resultJson()
};

// Parses an album brief: {"schema": mg.auto.album_brief/1, "album": mg.album/1 with tracks, "plans": {id: MGL text},
// "locked": [ids]} into options (plans in album order). Errors: orch.auto.album.brief.
Result<AlbumRunOptions> albumRunOptionsFromBrief(const Json& brief);
// {"schema": mg.auto.album_scripts/1, "tracks": {id: mg.auto.mock_script/1}}. Errors: orch.auto.album.scripts.
Result<std::map<std::string, orch::MockScript>> albumScriptsFromJson(const Json& j);

// The album checks of one album state (scores parallel to album.tracks): {"constraints", "duplicates", "motif_map",
// "relations", "sequence"} as the MG-695/746/703/759/765 reports, plus "items" {check id: true|false}. Chore C57:
// duplicateGuard false skips the MG-746 guard; "duplicates" is then {"guard": "off"} (no pairs, so no duplicate item).
Result<Json> albumCheckReport(const album::Album& a, const std::vector<const Composition*>& scores, std::uint64_t seed,
                              bool duplicateGuard = true);

class AutonomousAlbum {
public:
    // The services must share one store and outlive the album loop. log: the album session's decision log; trackLog: a
    // second log object for the track loops' own sessions (one DecisionLog object follows one session at a time). Either
    // may be null (no records; track runs then report log run 0).
    AutonomousAlbum(ws::WorkspaceService& song, orch::SessionService& sessions, orch::AutonomousMode& autonomy, orch::AutonomyLoop& loop,
                    orch::DecisionLog* log, orch::DecisionLog* trackLog = nullptr);
    // Creates the album run's branches and sessions, runs the album loop and (MG-1111) stores the run's album. Errors
    // (before anything is written): orch.auto.album.options, orch.auto.budget_cap; ws.* (including the album store's
    // ws.album.*) and orch.* of the services afterwards.
    Result<AlbumRun> run(const AlbumRunOptions& options);
    // The run number the next run gets (branches auto-album/run-N).
    Result<int> nextRunNumber();

private:
    ws::WorkspaceService* song_;
    orch::SessionService* sessions_;
    orch::AutonomousMode* autonomy_;
    orch::AutonomyLoop* loop_;
    orch::DecisionLog* log_;
    orch::DecisionLog* trackLog_;
};

}  // namespace mg::composer
