# Tasks: Project save backup refusal names the file (MG-1092b)

**Input**: `specs/1115-mg-1092b-backup-message-path/` (spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md)

**Tests**: requested by the spec (FR-004): the reliability test assertion is written first.

## Phase 1: Setup

- [X] T001 Confirm the slot builds on the branch head (Release, agent-ninja-release, through the build token) so the test-first run in T003 measures only this change

## Phase 2: Foundational

(none: no shared prerequisite beyond T001)

## Phase 3: User Story 1 - The backup refusal tells the person which file failed (P1)

**Goal**: the `io.backup` refusal of a project save names the target path; the test asserts it; F40-19 covered.

**Independent test**: `core.r8_reliability_write_real` passes with no `FINDING` line; `governance.r8_fault_map` passes.

- [X] T002 [US1] Replace the `FINDING write_message` special case in `writeReal` with `expect(namesPath(st, target), what + ": message names the path")` for every case, and update the comment, in `tests/reliability/rel_write.cpp`
- [X] T003 [US1] Build and run `core.r8_reliability_write_real` through the tokens before the product change; record that "project save, target is a folder: message names the path" fails on the old message (test-first) in `specs/1115-mg-1092b-backup-message-path/evidence/targeted-tests.md`
- [X] T004 [US1] Map `io.backup` to `"cannot create backup of '" + path + "'; original preserved"` in `writeTextAtomic` in `src/core/project.cpp` (code stays `io.backup`; `io.open`, `io.write`, `io.rename` lines unchanged; contract `contracts/save-refusal-messages.md`)
- [X] T005 [US1] Set row F40-19 in `tests/reliability/fault-map.tsv` to: fault "Project save over a folder: the io.backup refusal names the path", tests `core.r8_reliability_write_real`, status `covered`, reason empty, review `pending` (data-model.md)
- [X] T006 [US1] Write `specs/1115-mg-1092b-backup-message-path/evidence/findings-closure.md`: MG-1092 finding 1 (F08), old and new message, the asserting test, the fault map row (FR-006)

## Phase 4: Polish

- [X] T007 Build through the build token; run through the test token `r8_reliability_|r8_fault_map|util_save_atomic|project_large_import|workspace_legacy_import` and `^(governance|docs)\.`; record results in `specs/1115-mg-1092b-backup-message-path/evidence/targeted-tests.md` (FR-007, SC-001..SC-003)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005/T006 -> T007. T005 and T006 touch different files and can run in parallel.

## Implementation strategy

Single story (MVP = whole feature): test first (T002-T003), fix (T004), map and record (T005-T006), verify (T007).
