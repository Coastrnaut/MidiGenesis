# Tasks: Storage cleanup says what it deletes (MG-4609)

**Tests**: required (FR-005, SC-002), written first and seen red. Boxes ticked by hand from the implementer's own logs.

## Phase 1: Setup

- [x] T001 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: the hits stand in the task) List here the hits for "nothing is ever deleted" and "Versions are not removed" in docs/guides and docs/cli/README.md, as a
  starting list only (read at the copy's commit: docs/guides/professional.md:146, :164, :1037, :1117); the T002 scan is the check
  that counts (FR-002)

## Phase 2: User Story 1 - The guide says what cleanup removes (P1)

- [x] T002 [US1] Add tests/core_standalone/workspace_cleanup_text_check.cpp: a scratch workspace with two assistant candidates on draft (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4609-plants-run-2026-12-24/)
  branches (different content, so `content_kept_elsewhere` does not apply), a named version and a checkpointed branch; preview and
  clean one candidate; require its version, branch and content-only blob gone; require the named version and the checkpointed branch
  refused (`named`, `checkpoint`); then scan every .md file under docs/guides and docs/cli/README.md (source folder passed by CMake)
  for either old phrase, case ignored, naming each hit by file and line (FR-002); and require both new sentences in
  docs/guides/professional.md. Every check records its failure and the run goes on; the OK line is printed last, only when no check
  failed, and the exit status is non-zero otherwise. See it red (FR-005, SC-002)
- [x] T003 [US1] Register it in tests/workspace_alternatives.cmake beside :89 as `core.workspace_cleanup_text_matches` in (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4609-plants-run-2026-12-24/)
  mg_core_tests, with the source-folder definition. Unlike its neighbour (:90, `PASS_REGULAR_EXPRESSION "...: OK"`, which passes on
  the OK line whatever the exit status), it passes on its exit status, with `FAIL_REGULAR_EXPRESSION "FAIL"` beside it, so an OK line
  printed too early can never make it pass
- [x] T004 [US1] Replace the sentences at docs/guides/professional.md:146 and :1037 with the spec Clarifications wording (FR-001, FR-002) (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4609-plants-run-2026-12-24/)
- [x] T005 [US1] Replace "Versions are not removed." at docs/guides/professional.md:164 and :1117 with the spec Clarifications wording; (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4609-plants-run-2026-12-24/)
  keep :1119-1120 (FR-001, FR-002)
- [x] T006 [US1] Fix any other hit of the T002 scan the same way (FR-002, SC-001) (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4609-plants-run-2026-12-24/)

## Phase 3: User Story 2 - The dialog says it too (P2, owner)

- [ ] T007 [US2] Only after the owner's yes: add the proposed sentence after src/gui/storage_dialog.cpp:95 and extend test_studio_storage
  to read it (FR-003); until then record "waiting for owner" in the converge table

## Phase 4: Polish

- [x] T008 Plant C:/GIT/MidiGenesis-tmp/spec-handover/planted-4609-nothing-deleted.patch (:146 back to "nothing is ever deleted from (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4609-plants-run-2026-12-24/)
  the history"): T002 turns red and no other test (SC-002). Also, each with its CTest log beside it: planted-4609-other-page.patch (the
  old phrase added to another docs/guides page; T002's scan red), planted-4609-branch-kept.patch (cleanup skips `deleteBranch`; T002
  red, so the test pins behaviour), planted-4609-ok-early.patch (the OK line printed before the last check, which then fails; the
  exit status still non-zero, T002 red); never in the repository, and the cleanup plant is never committed (FR-004)
- [x] T009 Run `ctest --preset agent-ninja-release -R "workspace_cleanup_text|workspace_storage_budget|studio_storage" -j 8` through the (ticked by hand from C:/GIT/MidiGenesis-tmp/t1-build-logs/repairs-final.log and C:/GIT/MidiGenesis-tmp/spec-handover/4609-plants-run-2026-12-24/)
  test token; tick from that log only; list the branch's changed files (`git diff --name-only` against its merge base) in the converge
  table and confirm none is under src/workspace, and none under src/gui unless the owner said yes to T007 (FR-004); nothing of
  MG-1171..1183

## Dependencies

T001 first; T002-T003 red before T004-T006; T007 waits for the owner.

## Parallel examples

T004-T006 are text edits beside T003.

## Implementation strategy

MVP: T002-T005. T007 when the owner answers.
