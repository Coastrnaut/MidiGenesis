# Contract: `mg_evidence entry` for E29 (MG-933)

Shared shape: MG-930 contracts/entry-e02.md.

| command | arguments | output |
|---|---|---|
| `entry describe` | `--entry E29` | constants: SONGS, SIDECARS, SONG_IDS, BUDGET 12, TRACE_BUDGET 24, N_O 12, STOP_D, STOP_TRACE, ARMS, ARM_FLAG, PLAN_FIELDS, GUARD_IDS, CASES 48, CENSUS_MIN 5, RERUN_EVERY 10, NI_MARGIN -0.05, RULES; deviations (the five DEVIATIONS notes); methods wilcoxon_signed_rank_exact, sign_test, hodges_lehmann, percentile_bootstrap, mcnemar_exact, holm (input) |
| `entry analyze` | `--entry E29 --run DIR [--test-overrides FILE]` | result |

Overridable (test mode only): SONG_IDS. Refusal and exit codes as MG-930. Result not_estimable reasons: no binaries
for configuration release, no `studio auto run`, incomplete briefs, census k < 5.

## Keys read (condition 9)
auto run: `result.run`, `result.branch`, `result.outcome`, `error.code`; auto log: `result.records[].step.kind`,
`step.evaluation.checks[].id|satisfied`, `step.evaluation.revision|satisfied_hard|failed_distance|guard_flagged|seams`,
`step.fault.code`; auto log --trace: `result.trace.evaluations[]`, `trace[].share`, `anytime_auc`, `first_full`,
`stop_at`, `by_construction.plan_ok_at_first`; auto curve: `result.points`.
