# Tasks: MG-574 Professional guide

**Input**: specs/574-mg-574-professional-guide/

## Phase 1: Foundational (test first)

- [X] T001 Red phase: `python -I scripts/round3_guides_check.py --feature MG-574` before the guide exists; save .autonomy/evidence/MG-574/red-phase.log (exit 2)
- [X] T002 Add 574 to the `docs.round3_guide_mg` foreach list in tests/CMakeLists.txt

## Phase 2: User Story 1 - Piano roll (P1)

- [X] T003 [US1] Write the piano-roll workflows (active track and layers, ghosts and focus, multi-track scope, overlap selection, piano keyboard, grid/snap/zoom, selection, create/move/resize, clipboard, velocity and expression lanes, guides, drum lanes, proposal overlay) each citing `test_layered_roll_*` / `core.pianoroll_*` tests in docs/guides/professional.md

## Phase 3: User Story 2 - Arrangement (P1)

- [X] T004 [US2] Write the timeline, section editing, track manager, harmony/motif/energy workflows citing `test_timeline_view`, `test_section_edit_panel`, `test_track_manager_panel`, `test_harmony_lane_panel`, `test_motif_lane_panel`, `test_energy_curve_panel`

## Phase 4: User Story 3 - Versions (P2)

- [X] T005 [US3] Write undo, branch switch, merge, restore, history search, promotion and storage workflows citing `test_studio_branch_switch`, `test_studio_merge`, `test_studio_restore`, `test_studio_history_search`, `test_studio_promotion`, `test_studio_storage`, `test_workspace_versions`

## Phase 5: User Story 4 - Alternatives (P2)

- [X] T006 [US4] Write the alternatives section (promotion as named alternative, A/B in the workbench) and the "not in the studio menus yet" list with tests

## Phase 6: User Story 5 - Shortcuts (P3)

- [X] T007 [US5] Write the shortcuts section (keyboard reference, shortcut editor, palette, workspaces, panel areas, undocked views) citing `test_shortcut_help`, `test_command_palette`, `test_keyboard_action_map`, `test_responsive_layout`, `test_aux_windows`

## Phase 7: Polish

- [X] T008 Link the professional guide from docs/guides/quickstart.md
- [X] T009 Green run: checker, self-test, docs/governance ctest; logs in .autonomy/evidence/MG-574/
- [X] T010 `git merge main`, re-run T009, commit `docs(mg-574): ...`
