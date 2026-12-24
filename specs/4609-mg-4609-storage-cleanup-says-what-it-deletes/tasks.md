# Tasks: Storage cleanup says what it deletes (MG-4609)

**Tests**: required (FR-005, SC-002), written first and seen red. Boxes ticked by hand from the implementer's own logs.

## Phase 1: Setup

- [ ] T001 Search docs/guides and docs/cli/README.md for "nothing is ever deleted" and "Versions are not removed"; list every hit here
  (expected: docs/guides/professional.md:146, :164, :1037, :1117)

## Phase 2: User Story 1 - The guide says what cleanup removes (P1)

- [ ] T002 [US1] Add tests/core_standalone/workspace_cleanup_text_check.cpp: a scratch workspace with two assistant candidates on draft
  branches, a named version and a checkpointed branch; preview and clean one candidate; require its version, branch and content-only
  blob gone; require the named version and the checkpointed branch refused (`named`, `checkpoint`); then read
  docs/guides/professional.md (source folder passed by CMake) and require the new sentences and neither old phrase; see it red
  (FR-005, SC-002)
- [ ] T003 [US1] Register it in tests/workspace_alternatives.cmake beside :89 as `core.workspace_cleanup_text_matches` in
  mg_core_tests, with the source-folder definition
- [ ] T004 [US1] Replace the sentences at docs/guides/professional.md:146 and :1037 with the spec Clarifications wording (FR-001, FR-002)
- [ ] T005 [US1] Replace "Versions are not removed." at docs/guides/professional.md:164 and :1117 with the spec Clarifications wording;
  keep :1119-1120 (FR-001, FR-002)
- [ ] T006 [US1] Fix any other T001 hit the same way (FR-002, SC-001)

## Phase 3: User Story 2 - The dialog says it too (P2, owner)

- [ ] T007 [US2] Only after the owner's yes: add the proposed sentence after src/gui/storage_dialog.cpp:95 and extend test_studio_storage
  to read it (FR-003); until then record "waiting for owner" in the converge table

## Phase 4: Polish

- [ ] T008 Plant C:/GIT/MidiGenesis-tmp/spec-handover/planted-4609-nothing-deleted.patch (:146 back to "nothing is ever deleted from
  the history"): T002 turns red (SC-002)
- [ ] T009 Run `ctest --preset agent-ninja-release -R "workspace_cleanup_text|workspace_storage_budget|studio_storage" -j 8` through the
  test token; tick from that log only; confirm cleanup code untouched (FR-004) and nothing of MG-1171..1183

## Dependencies

T001 first; T002-T003 red before T004-T006; T007 waits for the owner.

## Parallel examples

T004-T006 are text edits beside T003.

## Implementation strategy

MVP: T002-T005. T007 when the owner answers.
