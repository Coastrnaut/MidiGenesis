# MG-357 Task lifecycle - evidence

Worktree agent run, 2026-11-30, on the main branch after merging the provider persistence work (migrations 0002..0004).
MG-356 is the sequencing predecessor, but it was not used. This feature is a self-contained Qt-free contract built in parallel (autocreator.md section 7); the divergence is recorded in the spec and plan.

## Logs

| File | What it shows |
|---|---|
| `red-phase-build.log` | `test_task_lifecycle` failed to link (LNK2019 on every `mg::orch` lifecycle symbol). The header and tests existed, but `src/orchestration/task_lifecycle.cpp` did not yet. |
| `configure.log`, `build-release.log` | Full Release build (/W4 /WX), with 0 compiler warnings. Debug was not built in the worktree (lead rule of 2026-11-30). |
| `ctest-release-targeted.log` | 84/84 passed: `test_task_lifecycle`, `test_task_dag`, every `core.*` check, every `test_orch*` suite and `test_role_routing`. |
| `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log` | Qt-free core preset: 252/252 tests passed, including `core.orchestration_tasks`. |

These logs were taken on the tree that also contains MG-358 (same run). `ctest-core-debug.log` and `ctest-release-targeted.log` cover both features.

## What is tested

- All 81 (from, to) pairs: the 23 allowed pairs are accepted and the other 58 are refused with `orch.task.transition`.
- The 7 user-only moves are refused for the system and for agents (`orch.task.actor`). Cancel is never allowed for an agent.
- Actor labels: unknown agent roles are refused.
- The restart rule over 9 states × {dispatch intent, none}: only the running state changes.
- Transition records: reason bounds, control characters, sequence 0 and a null task.
- History replay: gap, mismatched `from`, another task's record, a forged agent approval, an unknown actor, an illegal pair, and a move after a final state.
- The projection onto the MG-319 `tasks.status` vocabulary and its reverse mapping, including `rejected` and `skipped`.
- Deterministic JSON output.

## Limits

- No persistence: MG-359 stores states and transitions.
- No GUI.
- No provider is involved.
