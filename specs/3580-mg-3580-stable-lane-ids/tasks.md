# Tasks: Stable lane IDs (MG-3580)

**Input**: spec.md, plan.md, data-model.md, contracts/lane-reference.md, research.md, quickstart.md
**Tests**: required by constitution V; written and compiled, not run (BUILD-1000). Any task that would run a test carries "run deferred to the final test run".

## Phase 1: Setup

- [x] T001 Register the Qt-free check program `lanes_check` (`core.lanes`, pass text `lanes_check: OK`) beside `region_locks_check` in tests/arrangement.cmake

## Phase 2: Foundational

- [x] T002 Declare `findLane(const Composition&, std::string_view)` returning `Result<std::size_t>` and `laneLabel(const Composition&, std::size_t)` in include/midigenesis/core/lanes.h (Qt-free, namespace mg)
- [x] T003 Implement them in src/core/lanes.cpp: name first ("two or more tracks are named '<n>': ... ; name it as id:<n>", code `lane.ambiguous`); then `id:<n>` (digits only, no sign, no leading zero, fits 64 bits, non-zero; an ID held by more than one track is `lane.unknown`); otherwise `lane.unknown`

## Phase 3: User Story 1 - the right one of two same-named lanes (P1)

**Independent test**: two tracks with one name; the three tools by name and by `id:<n>`.

- [x] T004 [P] [US1] Write the core cases of contracts/lane-reference.md (every table row) in tests/core_standalone/lanes_check.cpp, section MG-3580 (written, not run)
- [x] T005 [US1] `evaluate.metrics` scope: use `findLane`, map `lane.ambiguous` to `mcp.evaluate.ambiguous_track`, keep `mcp.evaluate.unknown_track` in src/mcp/tools/evaluation_tools.cpp
- [x] T006 [US1] `score.notes`: use `findLane`, `mcp.inspect.ambiguous_track` / `mcp.inspect.unknown_track` in src/mcp/tools/inspection_tools.cpp
- [x] T007 [US1] `evolve.search`: resolve every gene before any work; ambiguous (by name or by ID of a shared name) → `mcp.evolve.ambiguous_track`; `id:<n>` of a unique name → gene track becomes the name; unknown unchanged, in src/mcp/tools/evolution_tools.cpp
- [x] T008 [US1] Qt test slots `laneReferenceByStableId` in tests/unit/test_mcp_evaluation.cpp (evaluate.metrics, score.notes) and `geneTrackByStableId` in tests/unit/test_mcp_evolution.cpp (evolve.search): rename one track to the other's name in the session song, then by name (refused, both IDs listed) and by `id:<n>` (answered) (written, not run)

## Phase 4: User Story 2 - unique names as before (P1)

- [x] T009 [US2] In lanes_check.cpp: unique-name lookup returns the same index the old loops did; unknown names refused (written, not run)

## Phase 5: User Story 3 - lock refusal says which lane (P2)

- [x] T010 [US3] Use `laneLabel` in `trackPart` and `notePart` of src/orchestration/lock_check.cpp
- [x] T011 [US3] In lanes_check.cpp: two "Bass" tracks, the second (locked) changed → text contains `track 'Bass' (id <n>) is locked`; locked note on it → `of track 'Bass' (id <n>)`; a unique name keeps `track 'Bass' is locked (` (written, not run)

## Phase 6: Polish

- [x] T012 Compile `mg_core`, the MCP tools library, `mg_core_tests` and `test_mcp_evaluation` with --target through cmake/build_token.cmake; report the .obj files built (built: mg_core, mg_mcp, the lanes_check object and test_mcp_evaluation/test_mcp_evolution objects; the mg_core_tests runner was not linked)
- [x] T013 Run `core.lanes`, `test_mcp_evaluation` and `test_mcp_evolution` (run deferred to the final test run) _[ran: core.lanes, test_mcp_evaluation, test_mcp_evolution Passed in gate 4 (MG-1000 run 20261215T024320Z, f9c3f0e7d) and gate 6 (MG-1000 run 20261215T072418Z, 9deed70b4) test-product.log; ticked by the ledger helper after checking both logs]_
- [x] T014 Tell the lead: the `track` field descriptions of the three tools should mention `id:<n>` (catalogue change, integration lane) (in the group report)

## Dependencies

T002-T003 before every story. US1, US2, US3 independent after that. T012 after all code; T013 at the one full test run.

## Parallel

T004, T009, T011 are one file, written in order; T005, T006, T007, T010 touch different files and can go in parallel.

## Strategy

MVP is US1 (the silent first-match is the defect). US3 adds the ID to refusals.
