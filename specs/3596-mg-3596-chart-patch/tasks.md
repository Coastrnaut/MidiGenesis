# Tasks: chart_patch and the two-round repair loop (MG-3596)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md),
[contracts/chart-patch.md](contracts/chart-patch.md)

**Tests**: test-first per story (constitution V). Test names: `core.chart_patch`, `core.chart_repair`,
`cli.studio.chart_patch`, `mcp.chart_patch`.

## Phase 1: Setup

- [x] T001 Add the header include/midigenesis/orchestration/chart_patch.h with the request, result and repair types of
  data-model.md. Add an empty src/orchestration/chart_patch.cpp and src/orchestration/chart_repair.cpp, wired into the
  orchestration sources. Register `core.chart_patch` and `core.chart_repair` for tests/mgl/chart_patch_check.cpp in
  tests/mgl/CMakeLists.txt.

## Phase 2: Foundational

- [x] T002 Implement and test the core helpers in src/orchestration/chart_patch.cpp, with checks in
  tests/mgl/chart_patch_check.cpp:
  - block location (plan decision 1: header-word rule, trailing blank and comment lines left out, exact bytes and
    SHA-256);
  - the request reader `patchFromJson`: "at least one" lane and field, begin < end, and placement with iteration only
    together, else `chart.patch.request`.

## Phase 3: User Story 1 - Stage a one-block change (P1) MVP

**Independent test**: import a fixture chart, stage a velocity-only patch (staged), then one planted patch per refusal
code.

- [x] T003 [US1] Write the staging cases in tests/mgl/chart_patch_check.cpp: one staged case and every refusal of
  contracts/chart-patch.md except the Apply ones, including a swapped error, each with "song unchanged and no candidate
  kept".
- [x] T004 [US1] Implement `stagePatch` in src/orchestration/chart_patch.cpp: head and hash checks, `source_stale`,
  splicing in the new block with the source's line ending, F1 error keys, carry-over (plan decision 3), the whole-score
  comparison and permitted fields (decisions 4-5), no-op, `checkLocksBeforeSaving`, and keeping the candidate with
  `CandidateFlow::keep`.

## Phase 4: User Story 2 - One pass of a loop (P1)

- [x] T005 [US2] Write the cases in tests/mgl/chart_patch_check.cpp: changing pass 2 alone is staged with pass 2's
  ticks; also changing pass 3 is `out_of_scope`; an unknown placement or an iteration past the last pass is `scope`.
- [x] T006 [US2] Implement pass ticks (plan decision 6) in src/orchestration/chart_patch.cpp.

## Phase 5: User Story 3 - Apply by the person (P1)

- [x] T007 [US3] Write the cases in tests/mgl/chart_patch_check.cpp: Apply commits one version whose kept source is the
  patched text and whose score equals the stored result; a lock added after staging is refused; a moved head is refused;
  an agent caller gets `candidate.person_only`.
- [x] T008 [US3] Implement `applyPatch` in src/orchestration/chart_patch.cpp (plan decision 9).

## Phase 6: User Story 4 - Repair loop (P2)

- [x] T009 [US4] Write the 8 captured-reply scenarios of Story 4 in tests/mgl/chart_patch_check.cpp (`core.chart_repair`
  mode), each counting requests (at most 2, no resend).
- [x] T010 [US4] Implement `repairChart` in src/orchestration/chart_repair.cpp (plan decision 10).

## Phase 7: Surfaces

- [x] T011 [P] Add `studio chart patch` and `studio chart repair` in src/cli/studio/studio_chart.cpp, with the
  `cli.studio.chart_patch` test in the studio CLI suite (exits 0/2/3; the printed JSON equals the core's).
- [x] T012 [P] Add MCP `chart.patch` (propose only, `project_id`, no path) in src/mcp/tools/mgl_tools.cpp, with the
  `mcp.chart_patch` test (result equal to the core's). Regenerate the MCP tools/list goldens and the tool count in docs.

## Phase 8: Polish

- [x] T013 Regenerate the shared outputs: the command catalog, the parity map entries for the two commands, the action
  audit, studio.py and the CLI reference (cmake/regen_generated.cmake). Add the test-audit rows of the four tests to
  tests/test-audit.tsv.
- [ ] T014 Run the checklist review (checklists/review.md, every item checked against spec and plan), then the targeted
  tests and `ctest --preset agent-ninja-product`.

## Dependencies

T001 → T002 → US1 (T003-T004) → US2 and US3 (both need staging) → US4 (needs staging) → T011/T012 (parallel) → T013 →
T014.

## Parallel examples

T011 and T012 touch different files. Within a story, the test task comes first, then the implementation.

## Implementation strategy

MVP is US1: staging alone gives a safe, checked proposal path. Then US2 and US3, then the loop, then the surfaces.
