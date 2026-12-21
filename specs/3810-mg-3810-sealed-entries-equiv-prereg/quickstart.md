# Quickstart: MG-3810

Everything below runs on planted roots. Never start E43 or E63 on the repository to try this.

```text
cmake --build --preset agent-ninja-release --target mg_evidence mg_evidence_poll
ctest --preset agent-ninja-release -R "^evidence\.sealed_"
```

Expected: `evidence.sealed_equiv_run_refused`, `evidence.sealed_prereg_entry_refused` and
`evidence.sealed_prereg_script_refused` pass. Existing tests to run beside them:
`evidence.r7_equiv_refuses_registered`, `evidence.status_guard_*` and the operator tests that run a planted prereg.

## Fail-check

With the two guard calls taken out of `equiv run` and the two out of the prereg run (one build, restored afterwards):

| Test | Result without the guard |
|---|---|
| `evidence.sealed_equiv_run_refused` | fails, 20 of 22 checks |
| `evidence.sealed_prereg_entry_refused` | fails, 31 of 35 checks (the stand-in run.py starts) |
| `evidence.sealed_prereg_script_refused` | fails, 26 of 30 checks (the stand-in run.py starts) |

Only the stand-ins of the scratch roots started; no entry of the repository was reachable.

## Checks run

2026-12-21, Windows x64 Release, all passed: the three tests above, `evidence.status_guard_*` (5),
`evidence.r7_equiv_refuses_registered`, `evidence.r7_equiv_compare`, `evidence.r7_run_entry`, `evidence.r7_preflight`,
`governance.r7_skills_executables`, `governance.r6_experiment_scaffold`, `governance.r6_experiment_script_lint`,
`governance.gate_core_step_dropped_list` and its selftest, `governance.r7_tests_no_holdout_names`,
`core.r7_linux_build_part1`, `_part2`, `core.unspecified_order`.
