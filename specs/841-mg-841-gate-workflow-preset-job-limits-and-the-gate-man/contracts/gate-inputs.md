# Contract: gate inputs and outputs

`cmake --workflow --preset gate` reads:
| Variable | Meaning | Old runner |
|---|---|---|
| MG_GATE_FEATURE | feature id, required | -Feature |
| MG_GATE_STEPS | comma list; default the six owner steps | -Steps |
| MG_GATE_RESUME | run id to resume | -Resume |
| MG_GATE_COMMIT | commit to pin (implies worktree mode) | -Commit |
| MG_GATE_WORKTREE | `ON` (default path .claude/worktrees/gate) or a path | -GateWorktree / -Worktree |
| MG_GATE_TEST_REGEX | `-R` for test steps | -TestRegex |
| CMAKE_BUILD_PARALLEL_LEVEL | build jobs (default 24) | fixed -j 24 |

Direct form: `cmake -DGATE_ACTION=run -DGATE_FEATURE=MG-NNN [-DGATE_STEPS=a,b] [-DGATE_RESUME=id]
[-DGATE_COMMIT=rev] [-DGATE_WORKTREE=ON|path] [-DGATE_TEST_REGEX=rx] -P cmake/gate.cmake`.

Console lines: `[run ] <command>`, `[skip] <step> already passed in run <id>`, `[ ok ] <step> exit=0 (<s>s)`,
`[FAIL] <step> exit=<n> (<s>s)`, `[resume] run <id> steps: <list>`, the resume hint and, in worktree mode,
`Record: python -I scripts/ledger.py record <feature> <manifest>`. Refusals (exit non-zero): `is not a commit`,
`tracked changes`, `Resume refused: ... (stale source)`, `Resume refused: run <id> was started with steps '<a>' but
steps is '<b>'`, `Unknown step`.
