# Tasks: An older version that cannot be read is named (MG-4930)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/unread-versions.md](contracts/unread-versions.md)

A task is ticked only from a build or test log. Nothing is built on this branch before the shared build.

## Phase 1: Setup

- [ ] T001 Register `cli.mg4930.unread_version` in `tests/cli/studio/reports/reports.cmake`

## Phase 2: User Story 1 - the search goes on (P1)

**Independent test**: `cli.mg4930.unread_version`

- [ ] T002 [US1] Mode `unread_version` in `tests/cli/studio/reports/changed_since_draft_check.cpp`: a damaged version in the middle, by MCP and the studio command
- [ ] T003 [US1] The search goes on with the record's parent in `src/workspace/changed_since_draft.cpp`

## Phase 3: User Story 2 - the answer does not claim more than it saw (P1)

**Independent test**: the same mode

- [ ] T004 [US2] In the same mode: the draft's own version damaged, for a promotion and a merge; a draft that takes nothing out
- [ ] T005 [US2] The field and the sentence in `include/midigenesis/workspace/changed_since_draft.h` and `src/workspace/changed_since_draft.cpp`; the schemas in `src/mcp/tools/song_workspace_tools.cpp` and `src/cli/studio/studio_branch.cpp`
- [ ] T009 [US2] FR-003 in the same mode: the record of the draft's own version, or of the version before a damaged one, is lost; `loseRevisionForTest` of the memory store in `src/workspace/store.cpp`
- [ ] T006 [US2] The window's sentence in `src/gui/promotion_notice.cpp`, compared with the shared one in `tests/gui/test_mg4929_merge_window.cpp`

## Phase 4: Polish

- [ ] T007 The planted fault (the search ends at the damaged version without a word; a patch outside the repository) turns T002, T004 and T009 red; taken back, green
- [ ] T008 Run the promotion, merge and lineage suites

## Dependencies

T003 before T005. Both stories share one test mode.

## Implementation strategy

US1, then US2; they are one change in one function.
