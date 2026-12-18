# Tasks: Every question of the merge window has a command option

**Input**: Design documents from `specs/3564-mg-3564-merge-questions-by-command/`
**Tests**: requested by the acceptance (one case per window question).

## Phase 1: Foundational

- [X] T001 Add to `MergeActionRequest` in include/midigenesis/workspace/merge_action.h: `std::optional<StableId> track`, `std::optional<std::pair<int, int>> bars`, `std::vector<std::pair<std::string, ConflictChoice>> answers`, `std::optional<ConflictChoice> answerRest`; declare `parseMergeBars` and `parseMergeAnswers` with the formats of data-model.md ("bars from 1, both included; swapped when reversed"; "KEY=CHOICE[,KEY=CHOICE...]", CHOICE in keep_current, take_incoming, take_base, `*` once)
- [X] T002 Implement the parsers in src/workspace/merge_action.cpp (usage error code `ws.merge.options`)

## Phase 2: User Story 1 - merge a part of the song (P1)

- [X] T003 [US1] In src/workspace/merge_action.cpp `runMergeAction` (merge only): refuse `track` with `bars` (`ws.merge.options`); build the scope as the window does (track: `{track}`; bars: ticks from the target's time map, `[barToTick(min-1), barToTick(max))`, chords and sections) and pass it to `stageMerge`
- [X] T004 [US1] Options `--track` and `--bars` on `studio branch merge` in src/cli/studio/studio_branch.cpp (schema and request) and on `midigenesis_ws merge` in src/cli_ws/ws_cli.cpp; usage errors map to `studio.usage.merge_options` (exit 2) and `ws.cli.usage`
- [X] T005 [US1] Cases in tests/cli/studio/branch/studio_branch_core_check.cpp: `--track` takes the Lead change; `--bars 2-2` takes the bar-2 change, `--bars 3-3` none; `--track` with `--bars` is a usage error with nothing written

## Phase 3: User Story 2 - answer the conflicts (P1)

- [X] T006 [US2] In src/workspace/merge_action.cpp: after staging, when answers are given, refuse unknown and duplicate keys with `ws.merge.resolution`; when every conflict has an answer (named or `*`), resolve with `resolveConflicts`; add `answered` (KEY=CHOICE in the conflicts' order) to the report
- [X] T007 [US2] Option `--answers` on both commands (src/cli/studio/studio_branch.cpp, src/cli_ws/ws_cli.cpp)
- [X] T008 [US2] Cases in tests/cli/studio/branch/studio_branch_core_check.cpp: a named `take_incoming` answer stores the branch's note and lists `answered`; `*=keep_current` stores the current note; an unknown key gives `ws.merge.resolution` with nothing written; a dry run with answers writes nothing

## Phase 4: User Story 3 - both command lines agree (P2)

- [X] T009 [US3] Case in tests/cli/studio/branch/test_r6_studio_branch.cpp: the conflict fixture answered through `studio branch merge` and through `midigenesis_ws merge --apply` stores the same score hash

## Phase 5: Polish

- [X] T010 Build Release through the build token; run `r6_studio_branch`, the studio catalogue and option tests, the MCP merge test and the CLI reference checks; update generated CLI references if a test compares them; then `ctest --preset agent-ninja-product`

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008 → T009 → T010.

## Implementation strategy

MVP: US1 and US2 through `studio branch merge`; US3 adds the second command line's case.

## Converge (2026-12-18)

Assessed the code against spec, plan, contracts and tasks after the final build: every functional requirement is built and
covered by its planted cases; no unbuilt work remains, so no task is appended. Product guards on the branch: 2374/2377
before the last fixes; the journey goldens and the diagnostic registry and quality reports were then regenerated and those
tests pass. The one remaining failure, `core.r7_linux_build_part1` (std::errc needs <system_error> in
src/export/production_midi.cpp:1277), is present at the branch base 73240b667 and is outside this group.
