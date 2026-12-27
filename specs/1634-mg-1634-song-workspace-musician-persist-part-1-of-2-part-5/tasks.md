# Tasks: MG-1634 promote refuses a stale revision (CAP-0254 AC-1)

**CTest regex**: `^backlog\.cap_0254\.ac01_promote_refuses_stale_revision$`
**Area regex**: `^(backlog\.cap_0254|mcp\.r6_promote_merge|cli\.r6_ws_promote_merge|mcp\.)`

**Planted faults** (local, reverted before any commit; each must make the test fail):
- `planted-no-base`: in `mergeOrPromote` (src/mcp/tools/song_workspace_tools.cpp:310) pass main's current token instead
  of `base` for promote -> the stale apply goes through and main moves.
- `planted-base-optional`: drop the `apply && base.empty()` refusal (:299-300) -> the missing-base case is not refused.
- `planted-wrong-code`: map the stale refusal to another code in `refusedWith` -> the "ws.service.stale" check fails.

## Phase 1: Setup

- [ ] T001 Merge main into the slot branch; build Release (target r6_mcp_promote_merge_check, mg_core_tests) with the build token

## Phase 2: User Story 1 - A promote never lands on a version the person did not review (P1)

**Independent test**: `r6_mcp_promote_merge_check stale_promote` refuses the stale apply and the missing base, writes
nothing, then the apply with the new base works.

- [ ] T002 [US1] tests/core_standalone/r6_mcp_promote_merge_check.cpp: add `int checkStalePromote()` after `checkPromote`
  (header comment "MG-1634 backlog.cap_0254.ac01_promote_refuses_stale_revision"): `Harness h(Fixture::Candidate, true)`;
  preview `song.promote` (no apply, not an error); `t0 = h.mainToken()`; `commitScore(*h.svc, "main", song(0, 3, 0,
  false))` (the person's edit in a part the candidate leaves alone); `head = h.mainHead()`, `count = h.revisionCount()`;
  apply with `t0` -> `refusedWith(..., "ws.service.stale")`, head and count unchanged; apply with the "idea" branch's token (`h.svc->snapshot("idea").take().token.str()`) -> `refusedWith(...,
  "ws.service.stale")`, nothing written; apply without base_revision ->
  `refusedWith(..., "mcp.song.base_required")`, head and count unchanged; apply with `h.mainToken()` -> not an error and
  `h.mainHead() != head`
- [ ] T003 [US1] same file: `MG_TEST_MAIN` -> `MG_TEST_MAIN_ARGS(r6_mcp_promote_merge_check, int argc, char** argv)`; no
  argument: every check including `checkStalePromote`, then "r6_mcp_promote_merge_check: OK" (unchanged line);
  `stale_promote`: only `checkStalePromote`, then "r6_mcp_promote_merge_check: OK (stale_promote)"; any other argument:
  usage line, return 2
- [ ] T004 [US1] tests/cli/CMakeLists.txt after line 1639: `add_test(NAME backlog.cap_0254.ac01_promote_refuses_stale_revision
  COMMAND mg_core_tests r6_mcp_promote_merge_check stale_promote)` and `set_tests_properties(... PROPERTIES
  PASS_REGULAR_EXPRESSION "r6_mcp_promote_merge_check: OK \\(stale_promote\\)" TIMEOUT 300)`

## Phase 3: Polish

- [ ] T005 Re-run the configure preset; run the CTest regex and the area regex through the test token and
  `ctest --preset agent-ninja-product` (tests/ changed); apply each planted fault, confirm failure, revert
- [ ] T006 Report: song tool route already on main (MG-654, tests/workspace_qt/test_r6_ws_promote_merge.cpp:480-486,
  cli.r6_ws_promote_merge); the AC test name is a lead ruling

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006.

## Strategy

About 1 h. Test only; Qt-free; offline; tool calls from the test host, no model, no spend. Song kinds: workspace songs.
