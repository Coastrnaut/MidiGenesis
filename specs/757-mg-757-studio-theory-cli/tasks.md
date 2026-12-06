# Tasks: Studio theory CLI (MG-757)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/theory-cli.md, quickstart.md
**Tests**: requested (test-first). Named tests: `cli.r6_theory_check`, `cli.r6_theory_key`, `cli.r6_theory_export_notes`.
Evidence: `.autonomy/evidence/MG-757/` (command, exit code, log sha256, revision).

## Phase 1: Setup

- [X] T001 Write the reader contract docs/lab/engineering/rounds/round6/contracts/theory-checkers.md (the three commands, result schemas `mg.studio.theory_check/1`, `mg.studio.theory_key/1`, `mg.theory.notes/1` + `not_carried`, exit classes, independence rule B5)
- [X] T002 Add the oracle program tests/r6/theory/cli/theory_cli_oracle.cpp (mg_core only; modes `check <project> <rules>`, `key <project> <mode> <profile> <bw>`, `notes <project> <passage-id>`, printing the product's canonical JSON) and register target `r6_theory_cli_oracle` in tests/core/CMakeLists.txt

## Phase 2: Foundational

- [X] T003 Declare `addTheoryCommands(Registry&)` in src/cli/studio_core.h and call it from `addBuiltinCommands` in src/cli/studio_commands.cpp
- [X] T004 Map options in src/cli/studio_core.cpp: `rules`, `mode`, `profile`, `bass-weight` -> `bass_weight`, `passage-id` -> `passage_id`; add `studio.usage.rules`, `key.unknown_option`, `key.invalid_option` to the usage (exit 2) codes

## Phase 3: User Story 1 - theory check (P1)

Independent test: `cli.r6_theory_check`.

- [X] T005 [US1] Write tests/r6/theory/cli/theory_check_cli.cmake (24 R6-004 songs compiled with seed 1; `--rules all` families equal the oracle; three songs equal committed goldens tests/r6/theory/cli/goldens/<song>.check.json; `--rules vl.parallel_fifths,cad.type` keeps only those; unknown id -> exit 2 `studio.usage.rules`; outcome rule) and register `cli.r6_theory_check` in tests/cli/CMakeLists.txt
- [X] T006 [US1] Implement `theory check` in src/cli/studio_theory.cpp (voice: `voicedPassageFromComposition` + `checkVoiceLeading` with selected `vl.*` ids, refusal as `{error:{code,message}}`; metric: `checkVoiceLeadingMetric` filtered to selected `metric.voice.*`; cadence: `checkCadences` when `cad.type` selected; families without a selected rule omitted; outcome `findings`|`clean`)

## Phase 4: User Story 2 - theory key (P1)

Independent test: `cli.r6_theory_key`.

- [X] T007 [US2] Write tests/r6/theory/cli/theory_key_cli.cmake (each mode x profile on the 24 songs equals the oracle; three goldens tests/r6/theory/cli/goldens/<song>.key.json; `--profile as` -> exit 2 `key.unknown_option`; `--bass-weight 0` and `abc` -> exit 2 `key.invalid_option`) and register `cli.r6_theory_key`
- [X] T008 [US2] Implement `theory key` in src/cli/studio_theory.cpp (`keyOptionsFromJson` on the flags, `estimateKeyWith`, `toJson`; result `{schema, options, key, outcome: defined|undefined}`)

## Phase 5: User Story 3 - theory export-notes (P1)

Independent test: `cli.r6_theory_export_notes`.

- [X] T009 [US3] Write tests/r6/theory/cli/theory_export_cli.cmake (fixture SMFs: carried fields equal the fixture note list; fixture MGL: voices equal, chords carry the MGL symbols; `--out` writes the same bytes; no absolute path in output) and register `cli.r6_theory_export_notes`
- [X] T010 [US3] Implement `theory export-notes` in src/cli/studio_theory.cpp (pitched non-percussion tracks with notes in track order, rank = order, profile `song.track`, range [0,127]; notes sorted by tick then pitch; ppq; meter of bar 1; bars = ceil(last note end / bar 1 length); chords `{tick,dur,roman,symbol,root_pc,pcs,bass_pc,seventh_pc}`; key or null; phrase_ends []; `not_carried`; canonical sorted-key compact bytes with final LF; `--out` via `writeOutput`)

## Phase 6: Polish

- [X] T011 Add catalog records (params, output schemas, side effect read, examples) and the coverage-map rows in tests/cli/studio/audit/coverage-map.json; regenerate docs/lab/reference/cli/command-catalog.md, the studio action audit and docs/mcp/tool-catalog.md if affected
- [X] T012 Add a pins rule for the new golden files if the pins check requires it (cmake/goldens_update.cmake classes)
- [X] T013 Build (agent-ninja-release), run the three named tests, write evidence to .autonomy/evidence/MG-757/ (command, exit code, log sha256, revision)
- [X] T014 Run quickstart.md scenarios and the governance/docs subset; record results

## Phase 7: Red-team fixes (2026-12-06)

- [X] T015 [B1, B2] export-notes from `voicedPassageFromComposition`: median-pitch order, instrument ranges, romans,
  key per tick, chord-map phrase ends, reference outcome and refusal reasons in not_carried (src/cli/studio_theory.cpp)
- [X] T016 [B3] `theory check --notes FILE` with studio.usage.input, studio.io.notes, studio.parse.notes
- [X] T017 [M1] notes_sha256 and realisation in check and export; `--humanize off` (MGL only, else exit 7
  studio.theory.realisation_unknown); option mapping and exit table in src/cli/studio_core.cpp
- [X] T018 [M2] family_outcomes, rule_outcomes, outcome precedence findings > refused > classified > clean >
  not_applicable
- [X] T019 [M3] mutant cases and an independent outcome reading in theory_check_cli.cmake; adapter voice oracle
  (`theory_cli_oracle voices`) and voice-order/range mutants in theory_export_cli.cmake; --notes on the dev split
- [X] T020 Regenerate the command catalog, the studio action audit and count markers; seam guard allow count for
  studio_theory.cpp `checkCadences` = 2
- [X] T021 Write redteam-dispositions.md; full Release ctest after `git merge main`

## Dependencies

T001-T002 -> T003-T004 -> US1 (T005-T006), US2 (T007-T008), US3 (T009-T010) in any order (same handler file, so done
sequentially) -> T011-T014. Tests (T005, T007, T009) are written before their implementation and fail first.

## Parallel

The three test scripts (T005, T007, T009) touch different files and can be written together; the handler tasks share
src/cli/studio_theory.cpp and run in sequence.

## Implementation strategy

MVP: US1 (theory check). Then US2 and US3; one build and one test run per story.
