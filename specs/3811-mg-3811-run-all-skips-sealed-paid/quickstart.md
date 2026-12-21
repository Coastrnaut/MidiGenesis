# Quickstart: MG-3811

All on planted roots. Do not start a full run on the repository to try this.

```text
cmake --build --preset agent-ninja-release --target mg_evidence mg_evidence_poll mg_core_tests
ctest --preset agent-ninja-release -R "^evidence\.run_all_"
```

Expected: `evidence.run_all_skips_sealed`, `evidence.run_all_skips_paid`, `evidence.run_all_named_sealed_refused`,
`evidence.run_all_dependent_of_skipped_not_run` and `evidence.run_all_skipped_counts_reported` pass. Beside them:
`evidence.status_guard_*`, `governance.r6_pipeline_*`, and the journal, self-check, bundle, reproduce and release tests.

## Fail-check

Two builds with rules taken out, restored afterwards. Only planted entries started.

| Rule taken out | Failing test and checks |
|---|---|
| the skip set of a full run is empty | `evidence.run_all_skips_sealed` (2 of 6), `evidence.run_all_skips_paid` (2 of 5), `evidence.run_all_dependent_of_skipped_not_run` (6 of 15), `evidence.run_all_skipped_counts_reported` (11 of 17) |
| the refusal of a named entry | `evidence.run_all_named_sealed_refused` (8 of 10) |
| the refusal of a resume with an older record | `evidence.run_all_dependent_of_skipped_not_run` (RSK-036, RSK-037) |
| the self-check line, the comparison of run entries only, the blank release rows | `evidence.run_all_skipped_counts_reported` (RSK-043; RSK-046, RSK-047; RSK-051) |

## Checks run

2026-12-21, Windows x64 Release, all passed: the five tests, `evidence.status_guard_*` (5), `governance.r6_pipeline_*`
(4), `governance.r6_bundle_*` (3), `evidence.r7_run_all`, `r7_selfcheck`, `r7_cleanroom`, `r7_reproduce`,
`r7_reproduce_tracks`, `r7_release`, `r7_run_entry`, `run_preflight_selftest`, `ai.untrusted_text_boundary`,
`governance.gate_core_step_dropped_list` and its selftest, `governance.r7_test_oracle_allowlist`,
`governance.qt_free_core`, `core.r7_linux_build_part1`, `_part2`, `core.unspecified_order`. No expected output of an
existing test changed, except the full-set case of `evidence.status_guard_sealed` (MG-2084 AC-1, replaced here).
