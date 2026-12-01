# Contract: stage history (`midigenesis/orchestration/stage_history.h`, namespace `mg::orch`)

- `Result<StageHistory> buildStageHistory(ws::WorkspaceService&, SessionService&, const ws::SessionId&)` — errors
  orch.session.*, ws.*; malformed events become notes; stores nothing; deterministic.
- `stageStatusName` -> completed | current | skipped | not reached; `timelineKindName` -> created | stage | mode | status |
  decision | checkpoint | other.
- `StageHistory::text()` renders every time with `ws::formatUtc`; never contains estimates ("about", "estimated", "ago").

## Panel (`src/gui/stage_history_panel.h`)
Object names `stageHistoryPanel`, `stageHistoryStages`, `stageHistoryTimeline`, `stageHistoryText`, `stageHistoryStatus`.
