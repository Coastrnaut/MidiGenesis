# Tasks: MG-2310 genre profile mismatch warning in lab rank

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/rank-summary.md

## Phase 1: Setup

- [x] T001 Write RESUME.md in specs/2310-mg-2310-extends-mg-086-composite-quality-scores/ (done, next, commands) while the id is in progress (finished in one sitting; WIP commits served instead)

## Phase 2: User Story 1 - mismatched profile called out (P1)

**Independent test**: backlog.r8_037.ac01 ranks GENRE jazz, GENRE techno and no-GENRE candidates with "techno".

- [x] T002 [US1] In src/evolution/lab_commands.cpp add a file-local `normaliseGenre` (lowercase; space and hyphen to underscore) and `profileGenre` (strip a leading "range-" and a trailing "-v<digits>"), and in rank() after every existing summary line (only when the weight profile is set) push one line per candidate in candidate order whose `metadata["mgl.genre"]` is non-empty and differs: `warning: <id> records GENRE <g>, but the weight profile is "<p>" (its weights may not fit this genre)`, then `<n> of <m> candidates record a GENRE other than the profile's` when n >= 1
- [x] T003 [US1] Create tests/core_standalone/mg2310_rank_genre_check.cpp (program mg2310_rank_genre_check, mode ac01): three synthetic two-bar candidates (ids jazz_song, techno_song, plain_song; metadata "jazz", "Techno", none); rank composite with profile "techno": exactly one warning line for jazz_song and the count line `1 of 3 candidates ...` last; the `ranking` and `objectives` equal a run whose candidates carry no GENRE; a pool of only techno/none gives no warning; a rank without a profile has no `summary` key and equals the same run's JSON before and after; print `mg2310_rank_genre_check ac01: OK`
- [x] T004 [US1] Register backlog.r8_037.ac01 in tests/core/CMakeLists.txt (mg_test_program, link mg_core, PASS_REGULAR_EXPRESSION "mg2310_rank_genre_check ac01: OK", TIMEOUT 300)

## Phase 3: Polish

- [x] T005 Re-run `cmake --preset windows-msvc-ninja`, build mg_core_tests and midigenesis_ws through the build token, run `^(backlog\.r8_037\.ac01|backlog\.cap_0187\.|cli\.r6_studio_lab_rank_pools|governance\.(r6_test_honesty|gate_core_step_dropped_list|interface_index))` through the test token
- [x] T006 Planted fault (SC-003): skip the warning loop; ac01 fails; revert
- [x] T007 Delete RESUME.md

## Dependencies

T002 -> T003 -> T004 -> T005 -> T006 -> T007. One story; MVP = US1.
