# Tasks: Refused words show the word, the rule, a hint and the valid values (MG-3002)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/refused-word-lines.md, quickstart.md

**Feature CTest regex**:
`^(mgl\.refused_word_shows_values|test_mgl_arrangement|core\.r6_mgl_fixits(_no_new_errors)?|core\.r6_mgl_diag_(registry|quality|locators)|governance\.r6_mgl_diag_registry_fresh|unit\.r6_mcp_validate_matches_cli)$`

**Touched areas (cycle-time rule 2b)**: `mgl\..*`, `core\.r6_mgl_.*`, `test_mgl_.*` (src/mgl changed), plus
`ctest --preset agent-ninja-product` because tests/mgl/CMakeLists.txt changes.

**Planted faults** (F1, F2 are in-test planted lines; F3-F5 manual, reverted before commit):

- F1 the line `unknown instrument 'PIANO' (hint: use an instrument from the built-in catalog, e.g. electric_bass,
  synth_pad, strings)` → rejected: accepted values missing.
- F2 the line `unknown cadence 'autentic'` for a plan that wrote `AUTENTIC` → rejected: word not as written.
- F3 revert `enumOf` to quote the lowered value → the six enum cases fail.
- F4 drop one name from the instrument list → the far-instrument case fails (a catalog name missing).
- F5 append the list after `did you mean <name>?` → the near-instrument case fails (exact hint) and no fix is offered.

## Phase 1: Setup

- [x] T001 Re-read src/mgl/parser.cpp:200-208, :739-745, :1260-1265 and src/mgl/arrangement.cpp:228-236 on the merged
  branch (MG-2348 also edits parser hints); re-plan if they moved.

## Phase 2: Foundational

- [x] T002 Write tests/mgl/refused_word_values_check.cpp (mg_core; `mg_test_main.h`): a `lineComplete(diag, writtenWord,
  accepted)` checker (quotes the word as written, code non-empty, hint non-empty, every accepted value in the hint);
  plans built in the test: six enum plans (VOICING WIDE, CADENCE AUTENTIC, an ARTICULATION, CLEAR SOME, a TRANSFORM,
  DEVELOPMENT SPIRAL, each uppercase), one ROLE LEADD plan, one INSTRUMENT PIANO plan, one INSTRUMENT synth_pd plan;
  accepted values from the parser hints, `roleName` for every `TrackRole`, and `theory::instruments()` names. Runs F1,
  F2 through `lineComplete` and requires both rejected. Prints `refused_word_values_check: OK`.
- [x] T003 Register in tests/mgl/CMakeLists.txt next to the MG-1977 block (:682-687 pattern): `mg_test_program(mg_core_tests
  refused_word_values_check "${CMAKE_CURRENT_LIST_DIR}/refused_word_values_check.cpp")`, link mg_core, `mg_apply_flags`,
  `add_test(NAME mgl.refused_word_shows_values COMMAND mg_core_tests refused_word_values_check)`, PASS_REGULAR_EXPRESSION
  `refused_word_values_check: OK`, TIMEOUT 300. Re-run `cmake --preset windows-msvc-ninja`.

## Phase 3: User Story 1 - Every accepted instrument on one line (P1)

**Independent test**: the far-instrument case lists all built-in names; the near case keeps `did you mean synth_pad?`
and `attachFixes` offers the replacement.

- [x] T004 [US1] In src/mgl/arrangement.cpp:233-235 replace the three-example text by `"instruments: " + join(instrumentNames(),
  ", ")` (data-model: "the first exactly when a near name exists; the second otherwise; under 1,024 bytes"); keep the
  near-name hint byte for byte.

## Phase 4: User Story 2 - The word as written (P2)

**Independent test**: each enum case quotes its uppercase word.

- [x] T005 [US2] In src/mgl/parser.cpp `enumOf` (:743) and the development branch (:1263) quote `t_[p_ - 1].text`; keep
  the allowed-list comparison on the lowered value; hints unchanged.

## Phase 5: User Story 3 - Planted lines caught (P1)

- [x] T006 [US2] Regenerate resources/mgl/diagnostics.json: the `mgl.parse.bad_enum` template comes from the census
  seed `VOICING WIDE` (src/mgl/diagnostic_census.cpp:79) and changes from `unknown voicing 'wide'` to
  `unknown voicing 'WIDE'`. Run `mg_core_tests r6_mgl_diag_registry_fresh <root> --write` (the one regeneration command,
  tests/r6/mgl/diagnostics/fresh_check.cpp), record the printed manifest digest where that check reads it, and commit
  both with the parser change. The `mgl.arr.unknown_instrument` template (`unknown instrument '{x}'`) is unchanged.
- [x] T007 (decision 494, amendment 001: planted runs not made) [US3] Confirm F1 and F2 are rejected by T002's checker on the unmodified tree, then apply F3, F4, F5 by hand,
  confirm each fails, revert.

## Phase 6: Polish

- [x] T008 Run the feature regex and touched areas through the test token; confirm `test_mgl_arrangement` still matches
  `did you mean electric_bass?` (tests/fixtures/mgl/arrangement/cases.json:2) and the fixit tests are unchanged.

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008. T004 and T005 touch different files and could run in parallel after
T003; kept in order for one build.

## Implementation strategy

MVP is US1 + US3 (T001-T004, T007); US2 is a one-line change in the parser.
