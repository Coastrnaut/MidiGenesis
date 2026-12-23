# Quickstart: MG-1353 (validation only; planted lanes, no provider)

Build the one target through the build token (see CLAUDE.md), then run the six tests:

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_evidence
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.cap_0067\."
```

Expected: six tests pass, each printing `lane cell ac0N: OK`.

| Case | Scenario | Expected |
|---|---|---|
| ac01 | record attempt 1 (HTTP 400 credit refusal) and attempt 2 (ok, served model differs) of one cell; record attempt 1 again | two outcome files, attempt 1 bytes unchanged, `wrong_model` true on attempt 2, third write exit 7 `attempt_exists` |
| ac02 | lane of 3 cells: ok, credit-refused, not started | resume lists `rerun` (attempt 2) and `run`; ok cell `done` |
| ac03 | rerun of a refused cell; planted rerun spec with a new seed and with row 4 compared | 2 fields differ (attempt, key_label); 429 refused; last key exit 5 `no_next_key`; streak-stopped lane refused |
| ac04 | fence key-4 to P1; frozen ledger lists key-4 live; two lanes share a ledger | fence + lane-log line written; fence-check 7 `fenced_key_live`, 7 `two_writers`; fixed setup OK |
| ac05 | three zero-token rc 3 attempts; an `ok` in between | third returns 5 `zero_token_streak`; interleaved ok resets |
| ac06 | post-run sweep: mocked 400 attempt 1 → resume → rerun → mocked ok attempt 2 | 2 outcome files, 2 ledger lines, same row/brief/seed/settings/order |

The fixtures are mock-made shapes of the paid client's `wire.jsonl` and `result.json` (`mock: true`); no test starts
mg_real_run, a CLI or a provider.
