# Contract: autonomous album loop (MG-768, R6-103)

Library: `include/midigenesis/composer/autonomous_album.h` (mg_core composer, Qt-free).

```cpp
struct AlbumRunOptions { Json albumBrief; std::vector<std::string> trackPlans; std::optional<Json> mockScripts;
                         std::string provider; /* offline|mock */ orch::AutonomyLimits budget; Json stop;
                         int maxAlbumPasses = 3; /* 1..10 */ int albumPatience = 1; std::uint64_t seed = 1; };
struct AlbumRepair { int pass; std::string track; std::string code; bool accepted; std::string reason; };
struct AlbumRun { std::string outcome; int passes; std::vector<int> trackRuns; Json budgetSplit; Json checks;
                  std::vector<std::string> held; std::vector<AlbumRepair> repairs; std::string branch;
                  std::string finalRevision; int logRun; Json toJson() const; };
class AutonomousAlbum { public: Result<AlbumRun> run(const ws::SessionId&, const AlbumRunOptions&); };
```

Outcomes (exit 0): `satisfied`, `patience`, `max_album_passes`, `budget_requests`, `budget_seconds`, `budget_cost`,
`budget_evaluations`, `cancelled`, `no_tracks`. Repair reasons: `accepted`, `held_broken`, `lock`, `not_better`.

CLI: `midigenesis_ws studio auto album --project P --album-brief FILE [--scripts FILE] --provider offline|mock
--budget JSON --stop JSON [--passes N] --seed N --json`; side effect write (album draft); exit classes as the MG-767
group (`orch.auto.provider_refused` 7, `orch.auto.budget_cap` 9, `studio.parse.*` 4, `studio.usage.*` 2,
`ws.album.*` as their table); never promotes.
