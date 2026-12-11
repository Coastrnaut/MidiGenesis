# MG-1197 proof (slot-3, Release, Ninja, 2026-12-10 EST; a batch gate MG-1000 and paid runs were on the machine)

All runs through the test pool (`cmake/build_token.cmake -DPOOL=test`), `ctest --preset agent-ninja-release -j 24
--timeout 900`. Set = the converted tests plus the neighbour set (106 tests/gui studio tests that already ran in
parallel without RUN_SERIAL), one call per chunk.

## 20-repetition run (4 chunks x `--repeat until-fail:5`, 98 candidates + 106 neighbours = 204 tests)

| Chunk | Result | Failing test |
|---|---|---|
| 1 | 203/204 | test_review_hub (reachabilityByKeyboard: "page:history focus not in the action bar") |
| 2 | 203/204 | test_review_hub (same) |
| 3 | 203/204 | test_review_hub (same) |
| 4 | 201/204 | test_review_hub (same); usability.task_success_smoke (journey r4_local_detect timed out on its 10000 ms bound); test_responsive_layout_150 (hung in foldAndUnfoldEachArea until 300 s, normally ~7 s) |

Every other candidate and every neighbour passed all 20 repetitions. The failing candidates went back to RUN_SERIAL with
the observed failure as the reason (test_review_hub; usability.task_success_smoke; test_responsive_layout at 100/150/200%,
the same program). No retry, no timeout change. Final conversion: 93 tests.

## Confirmation on the final configuration

- 93 converted + 106 neighbours (199 tests), `--repeat until-fail:5 -j 24`: 100% passed (build/s3-1197-confirm.log).
- `^(governance|docs)\.` and `^build\.tier` (451 tests incl. fixtures, `-j 8`): 447/451 first run. governance.r6_readme_status,
  governance.r6_repo_check_helpers and governance.temp_leak failed on the README status count (1189 records; this branch
  allocated MG-1196 and MG-1197, so 1191 and 198 Round 8): README fixed, all three pass on rerun.
  governance.r6_evidence_build_record (EBR-007 build_input_after_freeze: cmake/build_timing.cmake etc. from MG-1008
  commit d37e32b22 in the fix/g-r8-1-census base) fails on the base branch as well; not caused by this change.
- test_review_hub alone (RUN_SERIAL, `--repeat until-fail:3`): fails on the first run with the same assertion, so it is a
  defect in the base, not load; it stays RUN_SERIAL and is reported to the lead (not fixed here: out of scope).

## Serial count and serial wall (CTestCostData averages of this slot, same file before and after)

| | RUN_SERIAL tests | serial wall (s) |
|---|---|---|
| All registered, before | 172 | 2702 |
| All registered, after | 79 | 2415 |
| Default tier (without tier_extended), before | 169 | 1236 |
| Default tier, after | 76 | 948 |

Saving: 93 tests and about 288 s (4.8 min) of serial wall leave the serial chain; they still run one at a time among
themselves under the qt-offscreen lock, beside the rest of the suite. The three big serial tests (535 s together) stay
serial (spec decision table) and are the next target (MG-1200). Cost-data sums are estimates, not a measured gate.
