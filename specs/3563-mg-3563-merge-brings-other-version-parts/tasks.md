# Tasks: A merge brings the other version's song-wide parts, or names each one it leaves out

**Input**: Design documents from `specs/3563-mg-3563-merge-brings-other-version-parts/`
**Tests**: requested by the acceptance (planted cases).

## Phase 1: Setup

- [X] T001 Register the check program `merge_song_parts_check` and the test `ws.merge_song_parts` (PASS_REGULAR_EXPRESSION `merge_song_parts_check: OK`) in tests/workspace_alternatives.cmake

## Phase 2: Foundational

- [X] T002 Add `struct MergeLeftOut {std::string part, reason;}` and `std::vector<MergeLeftOut> leftOut` (sorted by part) to `StagedMerge` in include/midigenesis/workspace/selective_merge.h, with the contract comment

## Phase 3: User Story 1 - tempo, key and motifs come along (P1)

- [X] T003 [US1] In src/workspace/selective_merge.cpp `mergeEnvelopes`, after constraints: three-way compare tempo (tempo changes + tempo declared), key (key + key declared + key changes) and each motif by id; take tempo and key when only the other version changed, the scope is the whole song and a trial copy passes `orch::lockViolations` and `orch::checkHeardAsBefore` against the current version; take motifs when only the other version changed; add `tempo`, `key`, `motif:<name>` to `applied`
- [X] T004 [US1] Planted cases in tests/core_standalone/merge_song_parts_check.cpp: tempo, key with a key change, an added and a changed motif are in the merged song and in `applied`; a track-only merge names tempo and key `outside_scope`

## Phase 4: User Story 2 - every part not taken is named (P1)

- [X] T005 [US2] In src/workspace/selective_merge.cpp: name `metre` (`metre_not_merged`), `region_lock:<id>` (`lock_not_merged`), `both_changed` and `locked` cases, and after `setTrackFacts` each `engine_record:<track>` lost (`engine_record_lost`) for tracks taken from the other version; sort the list
- [X] T006 [US2] Planted cases in tests/core_standalone/merge_song_parts_check.cpp: metre and a new region lock named (the merge stages and the merged song keeps the current locks); tempo on both sides `both_changed`; a key change over a locked section `locked`; no change gives an empty list and an unchanged result
- [X] T007 [US2] Report `left_out` in src/workspace/merge_action.cpp; plain text line `  left out <part>: <reason>` in src/cli_ws/ws_cli.cpp; schemas in src/cli/studio/studio_branch.cpp and src/mcp/tools/song_workspace_tools.cpp; status line in src/gui/merge_dialog.cpp
- [X] T008 [US2] Report case in tests/core_standalone/merge_song_parts_check.cpp: `mergeActionReport` carries `left_out` with the planted parts

## Phase 5: Polish

- [X] T009 Build Release through the build token; run the new test and the merge, promotion, workspace, studio branch and MCP song tests; then `ctest --preset agent-ninja-product`

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008 → T009.

## Implementation strategy

MVP: US1 (T001-T004). US2 adds the naming and the doors.

## Converge (2026-12-18)

Assessed the code against spec, plan, contracts and tasks after the final build: every functional requirement is built and
covered by its planted cases; no unbuilt work remains, so no task is appended. Product guards on the branch: 2374/2377
before the last fixes; the journey goldens and the diagnostic registry and quality reports were then regenerated and those
tests pass. The one remaining failure, `core.r7_linux_build_part1` (std::errc needs <system_error> in
src/export/production_midi.cpp:1277), is present at the branch base 73240b667 and is outside this group.
