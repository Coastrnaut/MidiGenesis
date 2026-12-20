# Tasks: Finding type, location format and actual-event checks (MG-1054)

**Input**: Design documents from `specs/1054-mg-1054-finding-type-location-format-actual/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/findings.md, quickstart.md

**Tests**: requested by the spec (SC-001..SC-006); each story's test cases are written before its check.

**Start rule**: implementation (T003 onwards) starts only after the lead reports MG-1032 and MG-1037 done and their
branches are merged into this branch (one merge, committed at once). Builds and tests only through the token
wrappers from the slot root (`-DMODE=try`, `-j 8`, below-normal, ctest `--timeout 900`), never a full ctest, never
the core presets, never Debug.

## Phase 1: Setup

- [X] T001 Merge the predecessor branches the lead names (MG-1032, MG-1037) into `round8/mg-1054-1058-findings`, one merge committed at once; record the merge SHA in the implement commit (no file change)
- [X] T002 Create `tests/core_standalone/findings_check.cpp` with a `main` dispatching on case names (`record`, `key`, `tempo_metre`, `register_role`, `form`, `ambiguous_chromatic`, `json`) and printing `findings_check: OK` on success

## Phase 2: Foundational (blocking)

- [X] T003 Create `tests/findings.cmake`: `mg_test_program(mg_core_tests findings_check core_standalone/findings_check.cpp)`, link `mg_core`, `mg_apply_flags`, `add_test(NAME core.findings COMMAND mg_core_tests findings_check)` with PASS_REGULAR_EXPRESSION `findings_check: OK`; include it from `tests/CMakeLists.txt`
- [X] T004 Create `include/midigenesis/analysis/findings.h` per contracts/findings.md: `kFindingsSchema`, `FindingSeverity` (hard, advisory), `FindingStatus` (met, violated, ambiguous, not_estimable, not_stated), `FindingLocation`, `Finding`, `locationText`, `locateNotes`, `FindingRequest`, `findingRequestFromBrief`, `actualEventFindings`, `findingsJson`
- [X] T005 Create `src/analysis/findings.cpp` with the record, `locationText` (`T<track>:<bar.beat.tick> [<start>,<end>)`, song-wide `song:<bar.beat.tick>` with track -1 and span [0, latest note end)), `locateNotes`, `findingsJson` (counts object, keys sorted) and the 100-per-code cap with `findings.truncated`; re-run `cmake --preset windows-msvc-ninja` so the glob picks it up
- [X] T006 Add to `include/midigenesis/analysis/brief_adherence.h`: `RoleRange {role, low, high}`, `AdherenceBrief::roleRanges`, `AdherenceBrief::chromaticism = "none"`, `SectionRequest::silent = false`, `KeyVerdict`, `keyVerdictNotesOnly`

## Phase 3: User Story 1 - Findings name the actual notes (P1)

**Goal**: one finding record with exact location. **Independent test**: `core.findings` case `record`.

- [X] T007 [US1] Write the `record` cases: location fields and text for a note at bar 3 beat 2 tick 120 (PPQ 480) and for a song-wide finding; note ids sorted; 101 findings of one code give 100 plus one `findings.truncated`
- [X] T008 [US1] Write the `json` cases: two runs byte-identical; `schema` `midigenesis.findings/1`; counts match the array; findings appear in check order key, tempo, metre, register/role, form, pitch and inside a check by track, start tick, note id (FR-004)

## Phase 4: User Story 2 - Key verdict from the notes (P1)

**Goal**: notes-only key rules (REV-12 §3.1, P06 K1/K2/K-tie/K0/K-flat, FB-029). **Independent test**: case `key`.

- [X] T009 [US2] Write the `key` cases: K1 met (C major, runner-up E minor), K2 met (C major over A minor), K-tie `ambiguous` reason `tie` with tied keys C/E/Ab major, K0 `not_estimable` reason `empty`, K-flat `not_estimable` reason `flat_distribution`, FB-029 drone `ambiguous` reason `third_poor`, metadata key declared but notes in D minor gives hard `key.mismatch`, Dorian target needs tonic and pitch-class set
- [X] T010 [US2] Implement `keyVerdictNotesOnly` in `src/analysis/brief_adherence.cpp` (uses `estimateKeyWith(c, KeyOptions{KeyMode::NotesOnly})`; third share = weight on tonic+3 and tonic+4 over total weight of the estimate's histogram, below 0.05 → `third_poor`) and the key check in `src/analysis/findings.cpp`
- [X] T011 [US2] Switch the instrument key field in `src/analysis/brief_adherence.cpp` (~lines 717-733) to `keyVerdictNotesOnly`: add `status`, `reason`, `tied_keys`; `pass` only for `met`; `rule` `tonic_and_mode` or `tonic_and_pitch_class_set`; regenerate only the goldens whose key field changes and list them in the implement commit

## Phase 5: User Story 3 - Tempo and metre from events (P1)

**Independent test**: case `tempo_metre`.

- [X] T012 [US3] Write the `tempo_metre` cases: stated 120 vs tempo map 120 then 90 at bar 9 → hard `tempo.mismatch` located at bar 9; metre 4/4 vs 3/4 change → `metre.mismatch`; no tempo event → default 120 compared, finding evidence says default; PPQ 96 song
- [X] T013 [US3] Implement the tempo and metre checks in `src/analysis/findings.cpp` from `TimeMap::tempos()`/`meters()` (tolerance 0.5 BPM, one finding per deviating event at its tick, per meter change at its bar; evidence `default` when the song declares no tempo)

## Phase 6: User Story 4 - Form from note extent (P2)

**Independent test**: case `form`.

- [X] T014 [US4] Write the `form` cases: brief 32 bars, notes end in bar 24 → `form.truncated`; notes to bar 36 → `form.extra_bars`; intro section declared `silent` with no notes gives no finding; a required role missing in a section → `form.required_role_missing`
- [X] T015 [US4] Implement the form check in `src/analysis/findings.cpp` (`structure_adherence.h` section spans; `silent` and excluded roles honoured)

## Phase 7: User Story 5 - Ambiguity and chromaticism (P2)

**Independent test**: cases `register_role` and `ambiguous_chromatic`.

- [X] T016 [US5] Write the `register_role` cases: explicit role range violated → hard `register.out_of_range`; default window only → advisory `register.outside_default`; drum track on channel 1 when brief needs percussion → `role.channel`; required role with no notes → `role.missing`
- [X] T017 [US5] Write the `ambiguous_chromatic` cases: unstated key/tempo → `not_stated` only; `chromaticism: none` out-of-key note advisory `pitch.out_of_key`; `passing` stepwise passing note → `pitch.chromatic_passing` met; `free` gives none; excluded pitch class hard `pitch.excluded_class` under every setting
- [X] T018 [US5] Implement register/role and pitch checks in `src/analysis/findings.cpp` (`arrange::roleWindow`, `arrange::isPitchedTrack`)
- [X] T019 [US5] Add brief refusal cases to the `ambiguous_chromatic` case (FR-013: `role_ranges` not an array, unknown role, pitch 128, low > high, unknown entry key; `chromaticism` not a string or other text; `silent` not boolean) then parse `role_ranges`, `chromaticism`, `sections[].silent` in `src/analysis/brief_adherence.cpp` with the existing `adherence.brief.type`/`adherence.brief.value` refusals (unknown role, outside 0..127, low > high, unknown key, other chromaticism text)

## Phase 8: Polish

- [X] T020 Build through the token; run `ctest --preset agent-ninja-release -R "^core\.findings$|brief_adherence|adherence|^(governance|docs)\." -j 8 --timeout 900` through the test token; fix failures
- [X] T021 Confirm `midigenesis.adherence/1` output differs only in `score_vs_plan.key` on the existing goldens (SC-004); record the changed golden list in the commit
- [X] T022 Tick tasks, commit `MG-1054 implement: ...`, push the branch

## Dependencies

- T001 → T002..T006 → stories. US1 first (record used by all). US2..US5 each depend only on Phase 2 and US1; US5 T019 also feeds US4's `silent` (T015 after T019 if done in that order).
- MG-1055, MG-1056, MG-1057 depend on this feature's T004/T005.

## Parallel examples

- T007/T008 together; T012 [US3] and T014 [US4] tests touch the same test file, so serialise edits; implementation in one file `findings.cpp` is serial.

## Implementation strategy

MVP = Phases 1-4 (record + key verdict, the D5/D6 fix). Then US3, US4, US5, each verified by its case.

## Phase 9: Convergence

- [ ] T023 Verify `register.range_summary` (actual low, high, notes and ticks in range, time_in_range; met when all inside, violated otherwise; track-span location without note ids) in case register_role of `tests/core_standalone/findings_check.cpp` per amendment 001 / CX013-0021 (partial)
- [ ] T024 Verify a note finding lists its location and duration (`[start, start + duration)` in the location and `locationText`) in case ambiguous_chromatic per amendment 001 / CX012-0221 (partial)
- [ ] T025 Run `core.findings` (case json with `register.range_summary` in the code list) and the inspector and key-estimate consumers through the test token per amendment 001 (partial)
