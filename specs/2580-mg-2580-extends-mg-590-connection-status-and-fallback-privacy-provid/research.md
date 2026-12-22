# Research: MG-2580

## R1 Where the timeout loses its name
- Decision: `connectionConsequence` maps `FailureKind::Timeout` to `{Error, Timeout}`; `failed()` keeps the MG-2299
  local override (LocalSlow) which runs after it.
- Rationale: one mapping place; the local provider is untouched.
- Alternatives: a flag on the status (rejected: the cause is what the text and announcement read).

## R2 Expectations that change
- Decision: `tests/core_standalone/connection_status_check.cpp` row `{FailureKind::Timeout, ..., Network, "error (not
  reachable)"}` becomes `{..., Timeout, "error (no answer in time)"}`; `tests/core_standalone/local_request_status_check.cpp`
  "remote" loop keeps Network for Network and expects Timeout for Timeout. No golden file changes.
- Alternatives: leave them (rejected: they assert the very fault AC-1 removes).

## R3 Send count around Retry
- Decision: the studio test builds a chain through `w.providerFactory()` with a counting scripted adapter, sends once
  (timeout), presses Retry with an injected checker for the same provider, and checks the adapter's count is unchanged
  and the Claude checker was not used.
- Alternatives: checking only `resendsRequest == false` (rejected by AC-5/6: not a transport count).

## R4 AC-2..AC-4
- Decision: split. AC-4's Continue offline control is pressed in `test_ai_song_flow` and `test_ai_connection_e2e`
  (named for the split part).
