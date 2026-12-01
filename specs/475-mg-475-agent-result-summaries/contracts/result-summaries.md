# Contract: result summaries (`midigenesis/orchestration/result_summaries.h`, namespace `mg::orch`)

- `Result<ResultSummary> buildResultSummary(ws::WorkspaceService&, SessionService&, const ws::SessionId&)` — errors
  orch.session.*, ws.*; damaged records become notes; stores nothing.
- `Result<std::size_t> verifyArtifacts(ws::WorkspaceService&, const ResultSummary&)` — loads every referenced candidate
  record with all hashes verified; returns the count; errors cand.*, ws.blob.*.
- `outputOutcomeName` -> accepted | rejected | revision requested | withdrawn | waiting; `withdrawnCauseName` -> none |
  superseded | conflict | stale | task cancelled.
- Texts: reasons only from records ("no reason recorded" when empty); recorded result summaries only after
  `kRationaleHeading` with `kRationaleDisclaimer`; never "chain of thought", "thinking" or "reasoning trace".

## Panel (`src/gui/result_summary_panel.h`)
Object names `resultSummaryPanel`, `resultSummaryCounts`, `resultSummaryTable`, `resultSummaryText`, `resultSummaryStatus`.
