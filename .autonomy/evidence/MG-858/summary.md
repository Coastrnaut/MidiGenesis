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
