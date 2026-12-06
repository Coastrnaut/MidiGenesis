# Tasks: Edit-op and lock commands (MG-689, R6-067)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/studio-edit.md, quickstart.md
**Tests**: required (preamble S5, test-first): `core.r6_studio_edit_ops`, `core.r6_studio_locks`, `cli.r6_studio_edit`.

## Phase 1: Setup

- [X] T001 Register the three named tests: `core.r6_studio_edit_ops` and `core.r6_studio_locks` in tests/core/CMakeLists.txt (one program `r6_studio_edit_check` in mg_core_tests, modes `ops` and `locks`, links mg_studio_cli and mg_core, PASS_REGULAR_EXPRESSION `r6_studio_edit_check: OK`, TIMEOUT 300; the program also reads docs/cli/schema/edit-ops.schema.json) and `cli.r6_studio_edit` in tests/cli/CMakeLists.txt (Qt test `r6_studio_edit` in mg_qt_tests, MG_WS_EXE and MG_R6_SONGS_DIR defines, RUN_SERIAL, TIMEOUT 600, offscreen, transcript env `MG_R6_STUDIO_EDIT_TRANSCRIPT`); re-run `cmake --preset windows-msvc-ninja`

## Phase 2: Foundational

- [X] T002 Studio core in src/cli/studio_core.h and src/cli/studio_core.cpp: option forwarding for `ops`, `track`, `tracks`, `notes`, `chord`, `lock` (values) and `start-bar` -> `start_bar`, `end-bar` -> `end_bar`; `addEditCommands(Registry&)` declaration; call it from src/cli/studio_commands.cpp
- [X] T003 Op schema docs/cli/schema/edit-ops.schema.json (array 1..512 of closed op objects; fields and bounds per data-model.md) and the same schema embedded in src/cli/studio_edit.cpp

## Phase 3: User Story 1 - Edit apply (P1)

Goal: `edit apply` commits the op file atomically with the piano roll's rules. Independent test: per-op diff on fixtures; equality with the studio edit path.

- [X] T004 [P] [US1] core tests (mode `ops`) in tests/cli/studio/edit/studio_edit_core_check.cpp: each op type alone changes exactly its targets (diff by note id) and `changed` lists them; a mixed file is one version; track, note, section and region locks -> 7 `ws.service.locked` with the lock named, store unchanged; stale base -> 7, no base -> 2; the CLI version equals the document bridge `edit` of the same edits on an identical copy (content and score hash); 513 ops -> 5 naming 512, `[]` -> 5, not JSON -> 4, missing -> 3, > 1 MiB -> 2, unknown note -> 5, unknown field -> 5, no-op -> 5; dry run exits 0 with the would-be hash and writes nothing; docs schema file equals the embedded schema
- [X] T005 [P] [US1] cli test in tests/cli/studio/edit/test_r6_studio_edit.cpp: an R6-004 song (main-01, seed 20261203) imported with `midigenesis_ws import` into two project directories; the same op file through `studio edit apply` on one and the bridge path on the other gives the same content hash; a locked-track op through the real executable exits 7 and leaves the database bytes unchanged; transcript written
- [X] T006 [US1] Implement `edit apply` with its catalog record in src/cli/studio_edit.cpp (read, parse, bound, schema, per-op NoteEdit on the working copy, piano-roll refusals mapped, commit as `Actor::cli(override)` with `envelopeWithScore` + `gestureKind`, changed ids)

## Phase 4: User Story 2 - Locks (P2)

- [X] T007 [P] [US2] core tests (mode `locks`): add and list each kind (track, section, region, note, chord), each version is `lock_change`; remove without `--allow-lock-override` -> 7 `ws.service.lock_override_required` and the lock stays; with it -> 0 and the lock is gone; unknown unit, lock already set, nothing to remove -> 5 `studio.validation.lock`, unknown kind -> 2 `studio.usage.params`, store unchanged; missing base -> 2; malformed revision on list -> 2
- [X] T008 [US2] Implement `lock add`, `lock remove`, `lock list` with catalog records in src/cli/studio_edit.cpp

## Phase 5: Polish

- [X] T009 Regenerate docs/lab/reference/cli/command-catalog.md and list the edit and lock commands in docs/cli/README.md
- [X] T010 Test-count check: `ctest --preset agent-ninja-release -N -R "^(core\.r6_studio_edit_ops|core\.r6_studio_locks|cli\.r6_studio_edit)"` reports Total Tests: 3
- [X] T011 Run the named tests plus `^(core|cli|governance)\.r6_studio` in Release
- [X] T012 Merge main, rebuild, full Release ctest (`--timeout 900`) once for the group (lead's group rule)
- [X] T013 Write evidence under .autonomy/evidence/MG-689/ (commands, exit codes, log sha256, revision, the cli.r6_studio_edit transcript); core-release build/tests are run by the lead's gate (B6)
- [X] T014 Checklist count 0 (`grep -c "\- \[ \]" specs/689-*/checklists/*.md`) and report (P9)

## Dependencies

T001 -> T002 -> T003 -> US1 (T004, T005 before T006) -> US2 (T007 before T008) -> Polish.
T004/T005/T007 touch test files only ([P]); handlers share src/cli/studio_edit.cpp (sequential).

## Implementation strategy

MVP = US1 (edit apply). US2 reuses its commit helper.
