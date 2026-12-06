# Tasks: Song-to-song key, tempo and seam relations (MG-759)

**Input**: spec.md, plan.md, data-model.md, contracts/album-relations.md, research.md, quickstart.md
**Tests**: required (test-first): `core.r6_album_relations`, `core.r6_album_seams`, `cli.r6_album_relations`
**Pipelined**: implement starts only after MG-756 (seam metrics) and MG-695 (album checks) are on main (or the lead reports them done) and are merged into this branch.

## Phase 1: Setup

- [x] T001 Merge main (with MG-756 and MG-695) into the group branch (feat/mg-759-751-relations-fixes; MG-760 held) and resolve in one commit; read include/midigenesis/analysis/seam_metrics.h (`seamMetricIds`, `seamReport`) and the MG-695 album check header to confirm the frozen contracts the plan names
- [x] T002 Fixture albums in tests/r6/autonomy/album_relations/albums/ built from tests/fixtures/r6/main/songs/main-NN.mgl at seed 1: `ok3`, `wrong_key` (pair 2-3 declared `dominant`, realised tritone), `tempo_jump` (pair 1-2 band [0.95, 1.05], realised 0.911 outside), `register_leap` (seam 3-4 `pitch_jump` band, planted octave shift), `declared_mismatch` (KEY field differs from the notes), `free_all` (no plan) (plan §Fixtures)

## Phase 2: Foundational

- [x] T003 `RelationPlan` record in include/midigenesis/composer/autonomous_album_plan.h and src/composer/autonomous_album_plan.cpp: `parseRelationPlan`, `validateRelationPlan`, `defaultRelationPlan`, `relationPlanToJson`; schema `mg.album.relations/1`; key in `same|relative|dominant|subdominant|step|free`; tempo relation in `band|half_double|free` with min, max; seams `{metric id: [min, max]}`; diagnostics `ws.album.relations.schema`, `.pairs` (count != tracks - 1), `.relation` (unknown name), `.band` (min > max, non-finite, ratio <= 0, unknown seam metric id); default plan all `free`, no bands
- [x] T004 Optional `relations` object in the album JSON (written only when set, validated by `validateAlbum`) in src/composer/album.cpp and include/midigenesis/composer/album.h; new sources are picked up by the src/CMakeLists.txt module glob after a reconfigure

## Phase 3: User Story 1 - Declared relations checked against the music (P1)

**Independent test**: core.r6_album_relations

- [x] T005 [US1] Write tests/r6/autonomy/album_relations/album_relations_check.cpp and register `core.r6_album_relations` in tests/core/CMakeLists.txt (fails before T006/T007): ok3 all `pass` with measured values (US1-1); wrong_key fails only pair 2-3 field `key` (US1-2); tempo_jump fails pair 1-2 field `tempo` with the ratio (US1-3); declared_mismatch follows the notes key (US1-4, SC-005); free_all gives only `measured` (US1-5, SC-002); invalid plans refused with the named diagnostic and no result (US1-6); no plan gives the default and `plan_source: default` (US1-7); half/double tolerance 3%; tempo map end/start; a track without music gives `not_measured` (`no_music`)
- [x] T006 [US1] `keyRelationHolds`, `measureKeys`, `measurePair` in include/midigenesis/analysis/album_relations.h and src/analysis/album_relations.cpp (plan §Design 2-3): keys from `estimateKeyWith(song, KeyMode::NotesOnly)` only (plan §Design 8), fifths distance 0..6, Krumhansl-Kessler profile distance 1 - r, realised tempo at the last tick of song i and tick 0 of song i+1
- [x] T007 [US1] `relationsReport` and `relationsReportToJson` (schema `mg.album.relations_report/1`, sorted keys, outcome aggregation plan §Design 5) in src/analysis/album_relations.cpp

## Phase 4: User Story 2 - Song-to-song seams measurable like section seams (P1)

**Independent test**: core.r6_album_seams

- [x] T008 [US2] Write tests/r6/autonomy/album_relations/album_seams_check.cpp and register `core.r6_album_seams` in tests/core/CMakeLists.txt (fails before T009): every seam metric listed with its value on the 4-bar windows and equal to `seamReport` of the joined windows (US2-1, SC-003); register_leap fails only seam 3-4 `pitch_jump` (US2-2); a short song flags `window_short` (US2-3); two runs byte-identical and equal to the golden tests/r6/autonomy/album_relations/golden/ok3.json (US2-4, SC-004); an empty window gives `not_measured` with the reason, never pass (US2-5)
- [x] T009 [US2] `measureSeam` in src/analysis/album_relations.cpp (plan §Design 4): windows cut on each song's bar grid, joined two-section composition passed to `seamReport`, plus `key_distance_fifths`, `key_profile_distance`, `tempo_ratio`; band outcomes per metric
- [x] T010 [US2] Registry ids `album_seam.<six seam ids>`, `album_seam.key_distance_fifths`, `album_seam.key_profile_distance`, `album_seam.tempo_ratio` recorded `unchecked` with R6-006 cards in the album-scope list `albumSeamMetricSpecs` in src/analysis/album_relations.cpp, beside the per-song registry (plan §Design 7; per-song counts unchanged)

## Phase 5: User Story 3 - One studio command (P2)

**Independent test**: cli.r6_album_relations

- [x] T011 [US3] Write tests/r6/autonomy/album_relations/cli_relations.cmake and register `cli.r6_album_relations` in tests/cli/CMakeLists.txt (fails before T012): a three-track workspace album with a stored plan exits 0 with pairs, seams and `outcome` (US3-1); an invalid `--plan` exits 5 naming `ws.album.relations.*` (US3-2); fewer than two produced tracks gives `not_applicable` (US3-3); an unreadable plan file exits 3
- [x] T012 [US3] `studio album relations [--plan FILE] --json` in src/cli/studio_album_relations.cpp (added to src/cli/studio_sources.cmake), plan source file|album|default; regenerate the command catalog, the studio action audit and the count markers

## Phase 6: Polish & evidence

- [x] T013 Pins: the new files carry no sha256 literal, so the pin manifest needs no class (goldens update reported 0 changed); `cmake -DCLASS=pins -DREASON=... -P cmake/goldens_update.cmake`; honesty entry in tests/r6/end_user_paths/honesty-reasons.json only if a PASS_REGULAR_EXPRESSION test of a new program is added (the two core tests run in mg_core_tests.exe, already covered; cli.r6_album_relations has no pass pattern, its exit code is the verdict)
- [x] T014 Reconfigure, build agent-ninja-release; count check `ctest -N -R "^(core\.r6_album_relations|core\.r6_album_seams|cli\.r6_album_relations)$"` lists 3; run them; `^(governance|docs)\.` stays green
- [x] T015 Evidence under .autonomy/evidence/MG-759/ (command, exit code, log sha256, revision); checklist count 0; final report

## Dependencies

T001 → T002 → T003 → T004 → (T005 → T006 → T007) → (T008 → T009 → T010) → (T011 → T012); T013-T015 last. US2 uses the plan record (T003); US3 uses US1 and US2.

## Parallel examples

T005, T008 and T011 are separate files and can be written together after T004.

## Implementation strategy

MVP = US1 (plan record and pair checks); then seams (US2) and the studio command (US3).
