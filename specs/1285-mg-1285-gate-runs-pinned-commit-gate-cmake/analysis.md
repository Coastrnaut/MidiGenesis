# Analysis: MG-1285

## Before implementation (speckit-analyze, 2026-12-21)

| ID | Category | Severity | Finding | Resolution |
| --- | --- | --- | --- | --- |
| C1 | Coverage | LOW | FR-009 had no task of its own | It is a rule for T003 and T006; the test uses its own repository, worktree and no token folder |

Requirements 9, tasks 10, coverage 100%, constitution conflicts 0, unmapped tasks 0.

## Results (Windows x64, Release)

- `governance.gate_pinned_script`: 18 checks pass, all in planted repositories.
- `mg_repo_check gate-evidence selftest`: 34 planted defects detected (two new); `--self-test`: 31 cases pass. An earlier run
  without the hash keeps its verdict.
- `governance.gate_*`, `governance.r6_gate_*` and `governance.cmake_script_policy`: pass.

## Planted faults (SC-003)

| Fault | Caught by |
| --- | --- |
| no hand-over | the marker step is unknown and the hash is the caller's |
| guard ignored | more than one hand-over line |
| manifest without the hash, or a malformed one | the self-test cases "new run without the gate script hash", "malformed gate script hash" |

The first two are planted by the test itself on every run.

## Found on the way

The mirrored manifest in the calling checkout could miss the last step of a run whose steps end within one second of each
other: the copy skips a file whose time differs by less than a second. The manifest is now always copied.
