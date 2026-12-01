# Tasks: MG-573 User quickstart

**Input**: specs/573-mg-573-user-quickstart/ (plan.md, spec.md, research.md, data-model.md, contracts/)

## Phase 1: Setup

- [X] T001 Check main for the MG-302 native capture batch (`.autonomy/evidence/MG-302/native-*.png`); `git merge main` when it has landed

## Phase 2: Foundational (test first)

- [X] T002 Red phase: `python -I scripts/round3_guides_check.py --feature MG-573` before the guide exists; save .autonomy/evidence/MG-573/red-phase.log (exit 2)
- [X] T003 Add 573 to the `docs.round3_guide_mg` foreach list in tests/CMakeLists.txt

## Phase 3: User Story 1 - First song (P1)

- [X] T004 [US1] Write part 1 (Compose page: describe, Create song, Listen, Open in Edit, Save song; keys Ctrl+Enter, Ctrl+S; error states) citing `test_simple_mode`, `test_first_run_accessibility`, `ux.studio2_first_song` in docs/guides/quickstart.md

## Phase 4: User Story 2 - Editing (P1)

- [X] T005 [US2] Write part 2 (View > Workspaces > Edit, active track, draw/move/delete keys, Edit > Undo) citing `test_layered_roll_create`, `test_layered_roll_move` in docs/guides/quickstart.md

## Phase 5: User Story 3 - Proposal (P2)

- [X] T006 [US3] Write part 3 (View > Composer workbench, Generate proposals, Compare, Approve or leave it) citing `test_composer_workbench`, `test_workbench_workspace` in docs/guides/quickstart.md

## Phase 6: User Story 4 - Export (P2)

- [X] T007 [US4] Write part 4 (File > Guided export..., nothing overwritten without asking) citing `test_export_assistant` in docs/guides/quickstart.md

## Phase 7: Polish

- [X] T008 Add native screenshots that exist; mark the rest "Screenshot pending" in docs/guides/quickstart.md
- [X] T009 Replace Part 2 of docs/guides/tutorial.md with a pointer to the quickstart and professional guide
- [X] T010 Green run: checker, self-test, `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 16`; logs in .autonomy/evidence/MG-573/
- [X] T011 `git merge main`, re-run T010, commit `docs(mg-573): ...`

## Dependencies

T001 → T008; T002 → T004..T007 → T008 → T009 → T010 → T011.

## Phase 8: Convergence

- [X] T012 Replace the four "Screenshot pending" placeholders in docs/guides/quickstart.md with the MG-302 native captures (`.autonomy/evidence/MG-302/native-*.png`) once that batch is merged into main per FR-004 (partial; external dependency, blocked on MG-302)
