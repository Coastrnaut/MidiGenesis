# MG-858 (R6-283) verification summary

- Revision: 143d0cc1676c0e727f23c3c2166af83d029f0da1 (merge of main b46d56b32 into feat/mg-858-release-tools-gate-quality; reconfigured after the merge).
- Release build: `cmake --build --preset windows-msvc-release -j 8` at below-normal priority: exit 0.
- Full Release suite: `ctest --preset windows-msvc-release -j 8` (below normal): 1328/1330 passed, 2 failed;
  log sha256 7670646c1466edf3f4c454f9f2354e952cb43c2dfd323d9e5282a9e082be0371 (out/mg858/full-release.log, not committed).
  - governance.reconcile_no_side_effects: "git tags or HEAD changed", caused by this agent's own converge commit
    made in the slot while the suite ran. Rerun alone: Passed 14.89 s (log sha256 f1a2980c32ed79c2c7f2d53bb1cd1b984c213691dcaf5e568e6d582d7b324df9).
  - governance.r6_premerge_freshness: timing case repository_slot_hook_args took 42 s (budget 10 s) under machine load.
    Rerun alone: Passed 52.19 s (log sha256 0b45b2f53816d428fae328ead9e0d389e6892fe43b6a24cd34cb5b1509347f9c). Same test as gate AD's known-flaky entry; not touched here.
  - Counts: first run 1328 passed / 2 failed; after the reruns 1330/1330.
- Named tests and neighbours (`ctest -R "^governance[.](gate_evidence|gate_evidence_negative|quality_gate|
  quality_gate_negative|r6_repo_check_batch_parity|r6_repo_check_helpers|final_reconcile.*)$" -j 8`): 11/11 passed
  (log sha256 846a9b19ee639f2078244889a3d9af8ca9b0f92a10a92b2c48ce1a602a9a68b8). Alone: governance.quality_gate 3.15 s, governance.quality_gate_negative 3.50 s.
- ctest -N names: 1330 before and after, empty diff (ctest-names-before.txt, ctest-names-after.txt, ctest-names.diff).
- Parity: 58/58 cases equal (parity.md, tests/repo_check/parity/r6-283.json).
- Core presets: skipped (B6, the lead's gate covers them).

## Final merge (main cc70b92e2, MG-857 merged; clean merge, no new callers of the deleted files)

- Revision: e47d16fae346fb18e83a3b96ab2f54b1cd5f1b22; reconfigured, `cmake --build --preset windows-msvc-release -j 8` (below normal): exit 0.
- Full Release suite `ctest --preset windows-msvc-release -j 8` (below normal): 1329/1330 passed; log sha256 2823897e35e37f457d7653f10f2f70d5c4f1efe0f45ebd8a9eed478647e2218c.
  - governance.r6_premerge_freshness: timing cases repository_head_fast 13 s and repository_slot_hook_args 12 s
    (budget 10 s) under load. Rerun alone with the five MG-858 tests: 6/6 passed (log sha256 f81331b83d929be0d404be604d8ba11ca992ae6c9333f091a9fef3a61e816f89).
  - Counts: first run 1329 passed / 1 failed; after the rerun 1330/1330.
- Wall-time note: governance.quality_gate and _negative take 3-5 s on an idle machine and reached 90-118 s in two
  parallel runs while other slots were building (the Python versions were profiled at 119.8 s / 88.5 s under gate
  load in RP-172); the steps measured alone under the same load stayed at 0.2 s (git log) and 3.6 s (check).
