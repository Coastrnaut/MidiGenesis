# Contract: autonomous album loop (MG-768, R6-103)

Library: `include/midigenesis/composer/autonomous_album.h` (mg_core composer, Qt-free, no file I/O).

```cpp
struct AlbumBudget { std::int64_t evaluations = 64, requests = 40, seconds = 3600, costMicros = 0; };
struct AlbumRunOptions { album::Album album; std::vector<std::string> trackPlans;
                         std::map<std::string, orch::MockScript> mockScripts; std::set<std::string> lockedTracks;
                         std::string provider = "offline"; /* offline|mock */ AlbumBudget budget; orch::StopRules stop;
                         int maxAlbumPasses = 3; /* 1..10 */ int albumPatience = 1; /* >= 1 */ std::uint64_t seed = 1; };
Status validateAlbumRunOptions(const AlbumRunOptions&);          // orch.auto.album.options, orch.auto.budget_cap
struct AlbumRepair { int pass; std::string track, code, reason, branch; bool accepted; Json toJson() const; };
struct AlbumRun { std::string outcome; int passes; std::vector<int> trackRuns; std::vector<std::string> trackBranches;
                  Json budgetSplit, checks; std::vector<std::string> held; std::vector<AlbumRepair> repairs;
                  std::string branch, finalRevision; int logRun, evaluations, providerRequests;
                  Json toJson() const; /* mg.auto.album_run/1 */ };
Result<AlbumRunOptions> albumRunOptionsFromBrief(const Json&);  // mg.auto.album_brief/1; orch.auto.album.brief
Result<std::map<std::string, orch::MockScript>> albumScriptsFromJson(const Json&);  // mg.auto.album_scripts/1
Result<Json> albumCheckReport(const album::Album&, const std::vector<const Composition*>&, std::uint64_t seed);
class AutonomousAlbum { public:
    AutonomousAlbum(ws::WorkspaceService&, orch::SessionService&, orch::AutonomousMode&, orch::AutonomyLoop&,
                    orch::DecisionLog* log, orch::DecisionLog* trackLog = nullptr);
    Result<AlbumRun> run(const AlbumRunOptions&); Result<int> nextRunNumber(); };
```

Album brief (`mg.auto.album_brief/1`): `{"album": mg.album/1 with tracks, "plans": {track id: MGL text},
"locked": [track ids]}`. Album scripts (`mg.auto.album_scripts/1`): `{"tracks": {track id: mg.auto.mock_script/1}}`.

Branches (all drafts, main never changes): album session `auto-album/run-N`, track `auto-album/run-N/<id>`, repair
attempt `auto-album/run-N/<id>/p<pass>`. Decision records on the album session, in order: `album_budget`, one
`album_track` per track, `album_check` per check round, `album_locate` and `album_repair` per pass, `album_stop`.

Outcomes (exit 0): `satisfied`, `patience`, `max_album_passes`, `budget_requests`, `budget_seconds`, `budget_cost`,
`budget_evaluations`, `cancelled`, `no_tracks`. Repair reasons: `accepted`, `held_broken`, `lock`, `not_better`.
Located codes: the MG-763 album codes `auto.album.palette`, `auto.album.duplicate`, `auto.album.motif_coverage`,
`auto.album.relation`; seam metric bands (`album.seam.*`) are guards and never repair targets.

CLI: `midigenesis_ws studio auto album --project P --album-brief FILE [--scripts FILE] --provider offline|mock
[--budget JSON] [--stop JSON] [--passes N] [--album-patience N] [--seed N] --json`; side effect write (album
drafts); handler in src/cli/studio_auto.cpp. Exits: `studio.usage.*` 2 (passes, album_patience, provider/scripts
mismatch, missing brief), `studio.io.*` 3, `studio.parse.album_brief` / `studio.parse.scripts` / `studio.parse.budget`
/ `studio.parse.stop` 4, `orch.auto.provider_refused` 7, `orch.auto.budget_cap` 9; never promotes.
