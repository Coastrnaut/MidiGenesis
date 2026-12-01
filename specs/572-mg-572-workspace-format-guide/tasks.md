# Tasks: MG-572 Workspace format guide

**Input**: Design documents from `specs/572-mg-572-workspace-format-guide/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/guide-check.md

Test-first: the checker and its negative self-test exist, and a red-phase run is logged, before the guide is written.

## Phase 1: Setup

- [X] T001 Configure and build Release once in the worktree (`cmake --preset windows-msvc`, `cmake --build --preset windows-msvc-release -j 16`); log to .autonomy/evidence/MG-572/build-release.log

## Phase 2: Foundational (checker)

- [X] T002 Add `--ws EXE` to scripts/docs_check.py so `midigenesis_ws` is an allowed product tool in `mg-verify` blocks (existing summary line unchanged)
- [X] T003 Create scripts/round3_guides_check.py per contracts/guide-check.md: sections schema (every `src/workspace/schema/NNNN_*.sql` has one guide row with the same number and file name and the exact set of created tables; ALTER TABLE ADD COLUMN listed as `table.column`), menus (`Menu > Item` paths exist in docs/round3/ux/keyboard.md or inventory.json), shortcuts (key named next to a command equals the map), tests (cited CTest names registered, from `ctest --show-only=json-v1`), links
- [X] T004 Create tests/scripts/test_round3_guides_check.py: copies the guide and its inputs into a temp root, injects one defect per class (missing migration row, wrong table, unknown menu path, wrong shortcut, unregistered test, broken link) and requires each to be reported
- [X] T005 Register in tests/CMakeLists.txt: `docs.check` gets `--ws $<TARGET_FILE:midigenesis_ws>`; `docs.round3_guide_mg572` (PASS_REGULAR_EXPRESSION `round3 guide MG-572: OK`); `docs.round3_guides_negative`
- [X] T006 Red phase: run the checker before the guide exists; save .autonomy/evidence/MG-572/red-phase.log (expected exit 2, guide missing)

## Phase 3: User Story 1 - Restore procedure (P1)

**Independent test**: the restore section's steps name existing menu entries and registered tests.

- [X] T007 [US1] Write the restore procedure (at most 8 numbered steps: health, keep the folder, choose a backup or archive, restore as new workspace, validate, open) in docs/guides/workspace-format.md citing `test_workspace_restore`, `test_workspace_archive`, `core.workspace_archive_import_standalone`

## Phase 4: User Story 2 - What is stored (P1)

**Independent test**: `round3_guides_check.py --feature MG-572` schema section passes.

- [X] T008 [US2] Write folder layout, schema-by-migration table (0001..0008) and never-stored list in docs/guides/workspace-format.md

## Phase 5: User Story 3 - Command-line examples (P2)

**Independent test**: `docs.check` runs the guide's `mg-verify` blocks with 0 defects.

- [X] T009 [US3] Write `mg-verify` blocks (create, info, validate, history, health, export, refused second export, stale or locked refusal where reproducible) in docs/guides/workspace-format.md; run docs_check.py with `--ws`

## Phase 6: User Story 4 - Transactions, recovery, migration, archive (P3)

- [X] T010 [US4] Write the commit path, recovery and checkpoints, backups, portable archive and migration safety sections, each citing registered tests, in docs/guides/workspace-format.md
- [X] T011 [US4] Link docs/guides/workspace-cli.md to the format guide (and back)

## Phase 7: Polish

- [X] T012 Green run: checker, negative self-test, `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 16`; logs in .autonomy/evidence/MG-572/
- [X] T013 `git merge main`, re-run T012, commit `docs(mg-572): ...`

## Dependencies

T001 → T005 registration check; T002–T004 → T006 → T007–T011 → T012 → T013. US1..US4 edit one file and run sequentially.

## Implementation strategy

MVP is US1 + US2 (restore procedure and schema facts, checked); US3 and US4 complete the guide.

## Phase 8: Convergence

- [X] T014 Link docs/guides/workspace-cli.md to docs/guides/workspace-format.md per FR-011 (partial)
- [X] T015 Record in .autonomy/evidence/MG-572/summary.md why docs/guides/api-mcp-setup.md changed (stale anchor that failed docs.check on main) per plan: touch-points (unrequested)
  Note: recorded in the MG-572 commit message and the agent report instead (the agent tooling refuses new summary files).
