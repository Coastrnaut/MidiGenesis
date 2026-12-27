# Implementation Plan: Promote refuses a stale revision (CAP-0254 AC-1)

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Both routes already share one promotion path that passes the reviewed base to the service, which refuses a moved
target. This feature adds the missing assistant-route check (stale base on song.promote, then the retry with the new
base, and a missing base) and registers it under `backlog.cap_0254.ac01_promote_refuses_stale_revision`. No product
code change is expected.

## Technical Context

**Language/Version**: C++20 (test only) | **Primary Dependencies**: mg_mcp (links only mg_core) | **Storage**: in-memory
workspace store | **Testing**: CTest, existing Qt-free check program | **Target Platform**: Windows x64 (CI Linux, macOS)
| **Constraints**: the existing mcp.r6_promote_merge run unchanged in meaning | **Scale/Scope**: about 1 h

## Code read

- src/mcp/tools/song_workspace_tools.cpp:290-319 `mergeOrPromote`: refuses a wrong `into` (mcp.song.merge_target), an
  apply without `base_revision` (mcp.song.base_required), then `ws::runMergeAction` with `req.baseToken = base`; a
  refusal with a report goes through `refusedWith` (stale, conflicts, locked); :320-321 `promoteTool` = promote true;
  :422-437 tool registration (base_revision optional in the schema, apply needs it).
- tests/core_standalone/r6_mcp_promote_merge_check.cpp: `Harness(Fixture, grant)` (:74-150, in-memory store, main and
  "idea", Fixture::Candidate saves an assistant candidate "assistant/c" from main's head), `commitScore` (:60),
  `mainHead`, `mainToken`, `revisionCount` (:153-155), `refusedWith(Json, code)`; `checkPromote` (:310-350): preview,
  wrong hash refused, apply works; the merge stale case at :243; `MG_TEST_MAIN` (:354-360) runs every check.
- tests/workspace_qt/test_r6_ws_promote_merge.cpp:476-486 (song tool route, evidence): promote with another version's
  token refused ws.service.stale, state unchanged.
- tests/cli/CMakeLists.txt:1633-1639 registration of mcp.r6_promote_merge.

## Design

- r6_mcp_promote_merge_check.cpp: new `int checkStalePromote()`: `Harness h(Fixture::Candidate, true)`; preview
  `song.promote` without apply; `t0 = h.mainToken()`; the person's edit on main with `commitScore(*h.svc, "main",
  song(0, 3, 0, false))` (a part the candidate does not change, as Fixture::Clean's main edit); record `head`,
  `count`; apply with `t0`: `refusedWith(..., "ws.service.stale")`, `mainHead() == head`, `revisionCount() == count`;
  apply without base: `refusedWith(..., "mcp.song.base_required")`, nothing written; apply with `h.mainToken()`:
  not an error, `mainHead()` changes. `MG_TEST_MAIN` becomes `MG_TEST_MAIN_ARGS`: no argument runs every check
  (including the new one) and prints "r6_mcp_promote_merge_check: OK" as before; argument `stale_promote` runs only
  `checkStalePromote` and prints "r6_mcp_promote_merge_check: OK (stale_promote)".
- tests/cli/CMakeLists.txt after :1639: `add_test(NAME backlog.cap_0254.ac01_promote_refuses_stale_revision COMMAND
  mg_core_tests r6_mcp_promote_merge_check stale_promote)`, PASS_REGULAR_EXPRESSION
  "r6_mcp_promote_merge_check: OK \\(stale_promote\\)", TIMEOUT 300.
- If the stale apply is not refused on main, the fix is in `mergeOrPromote` (pass the base before staging); recorded
  as a deviation, not expected (the merge twin passes through the same lines).

## Constitution Check

Test only; Qt-free program; offline; the tool calls come from the test host, no model or provider, no spend; no metric
rows. Song kinds: workspace songs (branches and candidates). PASS; post-design PASS.

## Project Structure

```text
tests/core_standalone/r6_mcp_promote_merge_check.cpp
tests/cli/CMakeLists.txt
```

## Complexity Tracking

About 1 h; no split.
