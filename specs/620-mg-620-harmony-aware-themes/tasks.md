# Tasks: Harmony-aware themes (MG-620)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/theme-follow.md, quickstart.md
**Tests**: required (constitution V, test-first). Red-phase log before implementation.

## Phase 1: Setup

- [X] T001 Create follow variants of the pinned pop song (unchanged copy plus `FOLLOW HARMONY` / `FOLLOW HARMONY chorus TRANSPOSE` on HOOK_LINE) in tests/fixtures/round5/mg620/ with a README.json naming the source pin; never edit tests/fixtures/round5/pre-repair/
- [X] T002 Register the new core check `mgl_theme_follow_check` (CTest `core.mgl_theme_follow`) in tests/CMakeLists.txt

## Phase 2: Foundational (tests first)

- [X] T003 Write tests/core_standalone/mgl_theme_follow_check.cpp covering FR-001..FR-008 (warning positive/negative, snap fit >= 0.9 on the pinned pop hook, snap tie rule, transpose I-IV-V-vi, chromatic root, 0..127 fold, engine-track and FOLLOW TRACK unchanged, unrealized note, byte identity against the pre-repair MIDI pin, parse/format/JSON round trip of the mode word, unknown mode word error, lint alignment)
- [X] T004 Build and run it against the unchanged sources; save the failing output to .autonomy/evidence/MG-620/red-phase.log

## Phase 3: User Story 4 + grammar (P1, prerequisite for US2/US3)

- [X] T005 [US4] Add `std::optional<FollowMode> mode` (`FollowMode { Snap, Transpose }`) to FollowSpec in include/midigenesis/mgl/ast.h
- [X] T006 [US4] Parse the optional mode word after an explicit harmony name in src/mgl/parser.cpp (case-insensitive SNAP/TRANSPOSE; other identifier -> mgl.parse.expected)
- [X] T007 [P] [US4] Write the mode in src/mgl/format.cpp; JSON `mode` ("snap"|"transpose", optional, only for kind harmony) in src/mgl/ast_json.cpp; schema in src/mgl/schema.cpp; coverage rows in src/mgl/coverage.cpp

## Phase 4: User Story 1 - loop warning (P1)

- [X] T008 [US1] Add include/midigenesis/mgl/theme_follow.h and src/mgl/theme_follow.cpp with `themeFitsLoop`, `isStrongBeat`, `followHarmony`; add the source to src/CMakeLists.txt (mg_core)
- [X] T009 [US1] Emit `mgl.compile.theme_loop` in src/mgl/compiler.cpp (once per theme|harmony, active theme cells only)
- [X] T010 [US1] Use `themeFitsLoop` in `lint.theme.loop_length` in src/mgl/lint.cpp for fractional themes too; update tests/core_standalone/mgl_lint_check.cpp corpus counts with reasons if they change

## Phase 5: User Story 2 - snap (P1)

- [X] T011 [US2] Apply `followHarmony(..., Snap)` to the tiled notes of FOLLOW HARMONY theme cells in src/mgl/compiler.cpp; drop the unrealized note for realized theme tracks only
- [X] T012 [US2] Lint strong-beat rule checks realized pitches for following theme tracks in src/mgl/lint.cpp

## Phase 6: User Story 3 - transpose (P2)

- [X] T013 [US3] Implement the transpose mode in src/mgl/theme_follow.cpp (diatonic, smallest move, ties down; chromatic roots)

## Phase 7: Polish

- [X] T014 Regenerate docs/mgl/mgl-1.schema.json, docs/mgl/coverage-matrix.md, docs/mgl/model-reference.md from the CLI; mention FOLLOW HARMONY realization in src/mgl/examples.cpp reference text
- [X] T015 Run Release build, targeted ctest (core.mgl_theme_follow, core.mgl_lint, mgl parser/format/semantic/coverage/schema drift, corpus pins), core-release build and targeted core ctest; logs in .autonomy/evidence/MG-620/
- [X] T016 Measure HOOK_LINE fit before/after with docs/lab/songs/fit.py (read-only) into .autonomy/evidence/MG-620/fit.txt
- [X] T017 Merge main, rerun targeted tests, commit scoped

## Dependencies

T001-T004 -> T005-T007 -> T008-T010 -> T011-T012 -> T013 -> T014-T017. US1 is independent of the grammar except the
hint text; US2/US3 need T005-T008.

## Requirement map

FR-001 T003/T009; FR-002 T010; FR-003 T005-T007; FR-004 T011; FR-005 T013; FR-006 T011; FR-007 T012; FR-008 T003/T015.

## MVP

US1 + US2 (warning + snap) meet the acceptance; US3 adds the second option.

## Phase 8: Convergence

- [X] T018 Add a locked-base regression to tests/core_standalone/mgl_theme_follow_check.cpp: recompiling the pinned pop song with FOLLOW HARMONY over a base whose HOOK_LINE track is locked keeps the locked notes exactly, per spec Edge Cases / Clarifications (partial)
- [X] T019 Record in the report that the MCP schema resource title and description now read kMglSchemaRevision (needed by the revision 2 bump) per plan: schema (unrequested)
