# Quickstart: check MG-4287

From the slot root, after a configure (one new test file) and a build of `mg_studio_tests`:

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -R "^backlog\.mg_4287\."
```

1. On commit 28b475cefe (tests only): every test but `no_limit_runs_both` and `no_song_no_entry` fails. This proves the faults.
2. On the fix: every test passes, also `session_count_goes_on_in_song`, which came after it. The keys are invented and made at run time.

| Patch in C:/GIT/MidiGenesis-tmp/spec-handover | Must fail |
|---|---|
| planted-4287-session-counts-anew.patch (the count is not stored back) | `session_limit_over_runs`, `session_cancelled_run_counts`, `session_count_goes_on_in_song` |
| planted-4287-check-not-entered.patch (the status check adds no entry) | `status_check_entered`, `status_check_unwritable` |
| planted-4287-test-unlimited.patch (the connection test without limits and entry) | `connection_test_limited`, `connection_test_entered`, `connection_test_unwritable` |

Neighbours that must stay green: `test_mg4280_compose_limits`, `gui.r6_composer_respects_session_limits`, `gui.r6_cost_panel_shows_spend` (program `test_r6_spend_safety`), `test_provider_studio`, `test_provider_entrypoints`,
`test_composer_session*`, `test_cost_token_panel`, `test_batch_*`, `test_studio`, `test_shell_parity`, `backlog.mg_4286.*`.

See [contracts/limits-and-record.md](contracts/limits-and-record.md) for the texts.
