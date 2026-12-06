# Tasks: Located checkers on theory definitions version 2 (MG-877)

**Input**: specs/877-mg-877-located-checkers-on-theory-definitions-version-2/ (spec.md, plan.md, research.md,
data-model.md, contracts/voice-checker-v2-api.md, quickstart.md)

**Tests**: requested (FR-010, FR-016): new CTest `core.r6_theory_v2_checkers`.

## Phase 1: Setup

- [x] T001 Seam pre-check: confirm the files to change are outside `_code_files` of tests/r6/seams/seam_contract_frozen.cmake and record it in plan.md (done in plan; re-run `git diff main -- <code map files>` at the end). Checked: no MG-877 commit (c63a80f4c..9e9b60ae1) touches a code-map file; the branch diff on those files is MG-890 under seam deviation 3 only

## Phase 2: Foundational

- [x] T002 Add the version 2 API to include/midigenesis/theory/checkers.h: `kTheoryDefinitionsV2Sha256` (202eeebd3eed9754cdf9ac4f4ea516669e3fd41d6cd655d8864bad4d50ab4760), `voiceRuleIdsV2()`, `VoiceCheckOptions{definitionsVersion = 1, input = score|performed, preprocessing = ""}`, `Finding::definitionsVersion`, report fields `definitionsVersion`, `preprocessing`, `diagnostics`, `offGrid`, and the `definitionsVersion` parameter of `voicedPassageFromNotes` ("version 2 accepts overlapping notes in one voice (sorted by onset required)")
- [x] T003 [P] Create include/midigenesis/theory/preprocess_v2.h and src/theory/preprocess_v2.cpp: `separateSep1` (FR-006) and `applyPre1` (FR-008, using `snapOnsetPre1` of MG-885 for onsets and ends)
- [x] T004 Version gate in src/theory/checkers_voice.cpp: option validation (bad version -> theory.notes_invalid; performed under version 1 -> theory.notes_invalid; performed without pre/1 under version 2 -> theory.preprocessing_missing naming the passage id; `vl.dim_to_perfect_fifth` only under version 2), JSON writers adding fields only for version 2

## Phase 3: User Story 1 - version 2 rules (P1)

**Goal**: V5, V8, V6, V11 in the voice-leading checker. **Independent test**: the eleven non-pop acceptance fixtures.

- [x] T005 [US1] V5 + V8 tendency tones (version 2 branch of `tendencyRules`) in src/theory/checkers_voice.cpp
- [x] T006 [US1] V6 persistence and `persistence_ticks` in the crossing runs of src/theory/checkers_voice.cpp
- [x] T007 [US1] V11 `vl.dim_to_perfect_fifth` on every pair transition in src/theory/checkers_voice.cpp
- [x] T008 [US1] Test program tests/r6/theory/v2/v2_checkers_check.cpp: acceptance fixtures vs labels (keys and severity), every version 2 dev passage vs the oracle (python -I black box, path from the command line only), version 1 identity (default vs explicit version 1 bytes, no version 2 fields), micro-cases for the edge cases (tc + 480, exactly 480 persistence, two notes between, chord-tone between, rest at tc - 1); register `core.r6_theory_v2_checkers` in tests/core/CMakeLists.txt

## Phase 4: User Story 2 - pop texture (P1)

- [x] T009 [US2] `sep/1` before the rules and `separation` evidence; pop severities and scope/kind (FR-007) in src/theory/checkers_voice.cpp
- [x] T010 [US2] Test cases: `pf.crossed_pop`, an overlapping pad voice (version 1 refused, version 2 split into `<voice>.<k>` lines), pop M / M-C1 at info and C1-C2 at warning in tests/r6/theory/v2/v2_checkers_check.cpp

## Phase 5: User Story 3 - performed MIDI (P2)

- [x] T011 [US3] `pre/1` in the voice checker (applied before `sep/1`, diagnostics for notes still off the grid) in src/theory/checkers_voice.cpp
- [x] T012 [US3] Cadence entry point include/midigenesis/theory/checkers_cadence_v2.h and src/theory/checkers_cadence_v2.cpp (MG-885 guard V2, pre/1 on a copy of pitched tracks, refusal, JSON with definitions_version and preprocessing); seam files untouched
- [x] T013 [US3] Test cases: refusals for both checkers, snapped notes, diagnostics, `cd.pac_appoggiatura_nct` PAC top 72 through the cadence entry point, in tests/r6/theory/v2/v2_checkers_check.cpp

## Phase 6: User Story 4 - dispositions (P2)

- [x] T014 [US4] Update the seven MG-877 rows of docs/lab/engineering/rounds/round6/redteam/mg-725-dispositions.md to fixed (file, test)

## Phase 7: Polish

- [x] T015 Reconfigure, build Release, run the ledger acceptance tests plus `core.r6_theory_v2_checkers` and `governance.r6_seam_contract_frozen`
- [x] T016 Final `git merge main`, one full Release ctest through the build token, governance|docs run; seam diff empty

## Dependencies

T002 -> T003, T004 -> US1 (T005-T008) -> US2 (T009-T010) -> US3 (T011-T013) -> T014 -> T015 -> T016. T003 and T012
touch separate files ([P] where marked). MVP: US1.
