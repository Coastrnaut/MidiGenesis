# Tasks: One error per duplicate definition in `mgl validate --lint` (MG-3001)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/validate-lint-text.md, quickstart.md

**Feature CTest regex**:
`^(cli\.mgl_validate_duplicates_(once|planted)|backlog\.cap_0264\.ac01_lint_summary_counts_match|core\.r6_mgl_diag_(registry|quality)|core\.r6_mgl_fixits(_no_new_errors)?|unit\.r6_mcp_validate_matches_cli)$`

**Touched areas (cycle-time rule 2b)**: `cli\..*mgl.*` and `mgl\..*` (src/cli changed; CLI suite), `core\.r6_mgl_.*`
(src/mgl changed), plus `ctest --preset agent-ninja-product` because tests/mgl/CMakeLists.txt changes.

**Planted faults** (F1, F2 are the planted test's inputs; F3-F5 are manual, reverted before commit):

- F1 tests/fixtures/mgl/mg3001/planted_double.txt: an output where line 6 has both `error mgl.sem.duplicate_name` and
  `error lint.names.duplicate` → the checker must reject it ("2 error lines for the duplicate on line 6").
- F2 tests/fixtures/mgl/mg3001/planted_skipped.txt: five `skipped <rule>: the plan has validation errors (fix them
  first)` lines → rejected ("5 skipped lines share one reason").
- F3: remove the `mgl.sem.duplicate_name` pair from `kPairs` → `cli.mgl_validate_duplicates_once` fails (10 error
  lines).
- F4: restore the one-line-per-rule skipped loop → `cli.mgl_validate_duplicates_once` fails.
- F5: restore the `substr(0, size - 1)` kind word → the run mode fails on `duplicate harmonie name`.

## Phase 1: Setup

- [x] T001 Re-read src/cli/mgl_cli.cpp:347-414 and src/mgl/semantic.cpp:240-257 on the merged branch; stop and re-plan if
  the MG-1723 printer or `table()` moved.
- [x] T002 [P] Write tests/fixtures/mgl/mg3001/five_duplicates.mgl: one duplicate each of SECTION, HARMONY, THEME, PHRASE,
  TRACK, no other error (plain `mgl validate` must list exactly the five `mgl.sem.duplicate_name` errors; adjust
  engines, instruments and lengths until it does).
- [x] T003 [P] Write tests/fixtures/mgl/mg3001/theme_phrase.mgl: a PHRASE named like a THEME, no other error.
- [x] T004 [P] Write the planted outputs tests/fixtures/mgl/mg3001/planted_double.txt and planted_skipped.txt (F1, F2).

## Phase 2: Foundational

- [x] T005 Write tests/cli/mgl_validate_duplicates_mg3001.cmake with one checker function over a text (both streams):
  every duplicate line has exactly one `: error ` line; `errors=` equals the error lines; no two `skipped` lines share a
  reason; a group line has the form `skipped N rules: <r>, ...: <reason>`. MODE=run runs `midigenesis mgl validate
  <plan> --lint` on T002 and T003 (expect 5 and 1 duplicate lines, one skipped line) and plain `mgl validate` on T002
  (expect `duplicate harmony name 'H'`, no `harmonie`); MODE=planted runs the checker on F1 and F2 and passes only if
  both are rejected. Prints `mgl_validate_duplicates_mg3001: OK`.

## Phase 3: User Story 1 - One error per duplicate (P1)

**Independent test**: `cli.mgl_validate_duplicates_once` on five_duplicates.mgl shows 5 duplicate error lines and
`errors=5`.

- [x] T006 [US1] In src/cli/mgl_cli.cpp `kPairs` (:382-384) add `{"mgl.sem.duplicate_name", "lint.names.duplicate"}` and
  `{"mgl.motif.duplicate_name", "lint.names.duplicate"}` (data-model: "printed once when the lint finding is on the same
  known line").
- [x] T007 [US1] Register in tests/mgl/CMakeLists.txt after the MG-1723 block (:668-680): `cli.mgl_validate_duplicates_once`
  (MODE=run) and `cli.mgl_validate_duplicates_planted` (MODE=planted), `-DEXE=$<TARGET_FILE:midigenesis>
  -DFX=${MG_MGL_FX}/mg3001 -DDIR=${MG_MGL_OUT}/mg3001_<mode>`, PASS_REGULAR_EXPRESSION `mgl_validate_duplicates_mg3001: OK`,
  TIMEOUT 300. Re-run `cmake --preset windows-msvc-ninja`.

## Phase 4: User Story 2 - Skipped rules grouped (P2)

**Independent test**: the same run shows one skipped line for the shared reason.

- [x] T008 [US2] Replace the loop at src/cli/mgl_cli.cpp:409 by grouping `lint.rulesSkipped` by reason, first-appearance
  order; one rule → `<file>: skipped <rule>: <reason>`; N ≥ 2 → `<file>: skipped N rules: <r1>, <r2>, ...: <reason>`
  (data-model: "one line per reason; `skipped N rules: ...` when N ≥ 2"). Leave src/orchestration/llm_song_plan.cpp:278
  alone.

## Phase 5: User Story 3 - The harmony kind word (P3)

**Independent test**: plain `mgl validate` on five_duplicates.mgl prints `duplicate harmony name 'H'`.

- [x] T009 [US3] In src/mgl/semantic.cpp `table()` (:240-250) take the singular kind as a parameter and pass "section",
  "harmony", "theme", "track", "phrase" from `symbols()` (:253-257); keep the plural for `idx(kind, i)` paths.

## Phase 6: Polish

- [x] T010 (decision 494, amendment 001: planted runs not made) Apply F3, F4, F5 by hand, confirm each fails the run mode, revert.
- [x] T011 Run the feature regex and the touched areas through the test token; confirm `git diff` touches no JSON
  printer (:350-378), no MCP or studio file and no llm_song_plan.cpp. (gate 44, run 20270102T080124Z at 32a6bad528: green; the
  lead read the changes of every commit that names MG-3001: in src only two places of cmdValidate and semantic.cpp's table)

## Dependencies

T001 → T002-T004 [P] → T005 → T006 → T007 → T008 → T009 → T010 → T011. US2 and US3 need US1's test script only.

## Implementation strategy

MVP is US1 (T001-T007). US2 and US3 are small additions in the same printer and message.
