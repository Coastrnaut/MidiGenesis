# Contract: spend guards (MG-1375)

## Tool loop input growth

Before every send (first, later, final-without-tools), with `maxInputMultiple > 0`:
`sent` = sum over sent or replayed turns of (reported input + cache creation + cache read, or the turn's
`estimateInputTokensUpperBound` when not reported); `first` = the first turn's value; `next` =
`estimateInputTokensUpperBound(request)`. The first request is always allowed. Later: `sent + next > multiple x first` →
stop before the journal and the provider with `tool.input_growth_exceeded`. Nothing is resent or switched.

## Outside material (existing, MG-655)

`WorkspaceService::commit` with a declared scope refuses any added, removed, moved or altered note outside it with
`ws.service.out_of_scope` (ids listed), stores nothing. Covers workspace-service commits that declare a scope; classic
`.mgproj` hand edits are not covered (region locks for them: MG-3928).

## CLI `studio budget overruns` (read, new)

`studio budget overruns --input <song> --session <label> --json` → exit 0 with `mg.budget.overruns/1` (data-model.md);
unknown session → exit 2 `ws.budget.no_session`; missing `--session` → `studio.usage`. Reads only; no provider; no write.
