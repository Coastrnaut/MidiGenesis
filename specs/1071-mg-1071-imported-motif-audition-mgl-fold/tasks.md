# Tasks: Imported motif, constraint conflict, audition pair, MGL fold diagnostic and melody relation (MG-1071)

**Input**: Design documents from `specs/1071-mg-1071-imported-motif-audition-mgl-fold/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/motif-import-fold-relation.md, quickstart.md; MG-1060 and MG-1070 implemented; MG-1030 paths (src/mcp/tools/melody_tools.cpp)
**Tests**: requested (spec Independent Tests); expected objects and counts written before code.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Confirm MG-1060 and MG-1070 green on the branch; record baselines of `unit.mcp_melody`, the MGL compile fixtures and the diagnostic registry/census tests

## Phase 2: Foundational

- [X] T002 Register `core.motif_import_standalone` (with the MotifImportOracle driver) and `core.mgl_fold_standalone` in tests/regen_scope.cmake; create skeletons tests/core_standalone/motif_import_check.cpp and tests/core_standalone/mgl_fold_check.cpp printing `motif_import_check: OK` / `mgl_fold_check: OK`
- [X] T003 Add `VoiceChoice` (`unset` | `highest` | `lowest` | `range`) to `SourceSelection` in include/midigenesis/generators/motif_develop.h; default `unset` for songs with `source` = `smf-import`, `highest` otherwise (MG-1070 behaviour unchanged)

## Phase 3: User Story 1 - imported multi-voice phrase (P1)

**Goal**: one phrase picked from an imported file stays exact while material is built around it. **Independent test**: oracle comparison, ambiguity refusal, study ineligibility.

- [X] T004 [P] [US1] Write tests/core_standalone/motif_import/MotifImportOracle.cmake: `mg_oracle_smf --tuples` on the imported file and the result, selected hook tuples equal the test's hand-written hook notes (FR-009, no product code in the reader)
- [X] T005 [US1] Write US1 cases in tests/core_standalone/motif_import_check.cpp: two-voice Lead + Bass SMF written by the test, imported; `unset` voice -> `motif.selection_ambiguous` listing `highest: <low>-<high> (<n> notes); lowest: ...`; `highest` bars 1-4 -> bass/drums regeneration and an answer with the hook ids as extraProtected; 0 new notes outside scope; `studyEligibility` false; reports carry ids, positions and counts only
- [X] T006 [US1] Implement the voice choice and the ambiguity refusal in `figureFromNotes` in src/generators/motif_develop.cpp
- [X] T007 [US1] Build and run `core.motif_import_standalone` through the tokens; fix until green

## Phase 4: User Story 2 - conflict refused, never truncated (P1)

**Goal**: a hard landing incompatible with a locked chord, or an unreachable register, is refused before any change. **Independent test**: head hash equal 3 of 3.

- [X] T008 [US2] Write US2 cases in tests/core_standalone/motif_import_check.cpp: locked G7 at the landing onset with landing degree 1 hard -> `motif.conflict` naming the chord and tick; unlocked chord -> no refusal, advisory finding; hard register (`allowOctave = false`, requested low/high) -> `motif.range`; cancel a pending development; head hash, note count and locks equal before and after (3 of 3)
- [X] T009 [US2] Implement `checkLandingConflict(song, track, landingTick, landingDegree, hard)` (chord lock or chords-kind region lock; pitch-class membership) and call it before any note is computed in `alternateEnding`/`answer` in src/generators/motif_develop.cpp
- [X] T010 [US2] Run the targeted tests through the test token; fix until green

## Phase 5: User Story 4 - melody tool relation (P2)

**Goal**: `melody.vary` reports how the output relates to its input. **Independent test**: 3 hand-computed relation objects; other fields byte-identical.

- [X] T011 [US4] Add 3 relation fixtures with hand-computed objects `{kept, changed, added, removed, contour_kept, inside_span}` and the empty-input case to tests/unit/test_mcp_melody.cpp; existing fixtures compare byte-equal after removing `relation`
- [X] T012 [US4] Implement the onset-matched relation (several notes at one onset matched in pitch order; contour by direction between consecutive shared onsets) and the `relation` output property via `melodyOutput` for vary only in src/mcp/tools/melody_tools.cpp; `tool_version` unchanged
- [X] T013 [US4] Update tests/fixtures/mcp/interop/tools.catalog.txt and tests/cli/studio/toolsafety/census.golden.json only if they list the vary output schema; rerun their tests and record in the evidence log which fixtures were checked and whether they changed
- [X] T014 [US4] Run `unit.mcp_melody`, `unit.mcp_role_tools` and the MCP interop tests through the test token; fix until green

## Phase 6: User Story 3 - blind audition pair (P3)

**Goal**: two equal-length files and a key outside the listening folder; no rating. **Independent test**: files, key location, four choices.

- [X] T015 [US3] Write US3 cases in tests/core_standalone/motif_import_check.cpp: pair written under the build tree; `listen/A.mid`, `listen/B.mid` equal length, program 0, source velocities; `listen/form.txt` with A, B, tie, neither; `key/key.json` with order and seed; second write into the same folder -> `export.audition.exists`, nothing overwritten
- [X] T016 [US3] Implement `makeAuditionPair` in src/generators/motif_develop.cpp and `writeAuditionPair` in include/midigenesis/export/audition_pair.h and src/export/audition_pair.cpp (existing SMF writer and durable writer); add to the export sources
- [X] T017 [US3] Run the targeted tests through the test token; fix until green

## Phase 7: User Story 5 - MGL fold diagnostic (P3)

**Goal**: authors can opt in to warnings when THEME DEVELOPMENT folds pitches by octaves. **Independent test**: off byte-equal; on one warning with count 2; no-fold none.

- [X] T018 [US5] Write US5 cases in tests/core_standalone/mgl_fold_check.cpp: THEME with sequential DEVELOPMENT near pitch 126; option off -> notes and diagnostics equal the no-option compile; on -> exactly one `mgl.compile.development_fold` with count 2, theme, statement, development and location; development `none` or no-fold theme -> none
- [X] T019 [US5] Add the `developStatement` overload with `int* folded` in include/midigenesis/mgl/directives.h and src/mgl/directives.cpp; the 4-argument form forwards with nullptr
- [X] T020 [US5] Add `CompileOptions::developmentFoldDiagnostics` (default false) in include/midigenesis/mgl/compiler.h and emit the warning at the developStatement call site in src/mgl/compiler.cpp
- [X] T021 [US5] Register `mgl.compile.development_fold` ('w', 'n': the warning carries no hint) in src/mgl/diagnostic_registry.cpp, resources/mgl/diagnostics.json and the census in src/mgl/diagnostic_census.cpp as their tests require
- [X] T022 [US5] Run `core.mgl_fold_standalone`, the MGL compile fixtures and the diagnostic registry/census tests through the test token; fix until green

## Phase 8: Polish

- [X] T023 Save evidence/motif-import-ctest.log in this feature folder with AC06 recorded `manual`
- [X] T024 Run `^(governance|docs)\.`, governance.r8_module_edges (no new edge) and the touched-area tests (core, MGL, MCP) through the test token (known integ failures excepted)

## Dependencies

MG-1060 + MG-1070 -> T001 -> T002-T003 -> US1 -> US2. US4 (MCP) and US5 (MGL) are independent of US1-US3 and of each other; US3 needs T006.

## Parallel examples

- US4 (src/mcp) and US5 (src/mgl) can proceed side by side after T002; T004 beside T005.

## Implementation strategy

MVP = US1 + US2 (imported hook and conflict safety); then US4, US3, US5; each ends with a green targeted run and a commit.

## Phase 9: Convergence

- [X] T025 In `varyRelation` of tests/unit/test_mcp_melody.cpp, replace the recomputed object of fixture 3 with hand-written values and add one more hand-written fixture that has `changed` or `removed` notes and checks `contour_kept`, so 3 fixtures have hand-computed objects per SC-004 (partial; today only the zero-amount fixture is hand-computed) - written, not run: run deferred to the final test run
- [X] T026 Settle the empty-input case: `melody.vary` has `minItems` 1 for `notes` (src/mcp/tools/melody_tools.cpp), so the call is refused, and the test skips its check behind `if (!r1.isError)`; assert the refusal, and state the refusal in the spec's edge case, per Edge Cases "empty input line" (contradicts) - written, not run: run deferred to the final test run
