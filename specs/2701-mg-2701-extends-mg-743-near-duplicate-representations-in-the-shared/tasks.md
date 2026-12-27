---
description: "Task list for MG-2701 near-duplicate grouping, suppression, flag rates, section queries"
---

# Tasks: MG-2701 Near-duplicate grouping, suppression, flag rates, section queries (extends MG-743)

**Input**: `specs/2701-mg-2701-extends-mg-743-near-duplicate-representations-in-the-shared/` (plan.md, spec.md, data-model.md, contracts/near-duplicates.md)

**Tests**: requested (backlog.r8_428.ac01..ac07).

**Feature CTest regex**: `^backlog\.r8_428\.ac0[1-7](_[a-z]+)?$` (ac07 is three tests: ac07_interval, ac07_contour, ac07_onset) | **Regression regex**: `^core\.r6_simrepr_`

**Planted faults** (`MG2701_PLANT=acNN`, check program only): ac01/ac02 grouping disabled; ac03 suppression by objective distance and a rank-1 drop variant; ac04 copy transforms skipped; ac05 "copy" wording; ac06 no verse flag; ac07 contour n changed (only ac07's contour case fails).

## Phase 1: Setup

- [x] T001 (build-c.log rc 0) Add `include/midigenesis/analysis/near_duplicates.h` (types per data-model.md: FingerprintGroup "members (ids in rank order, >= 1)", SuppressionEntry "decision (kept | dropped)", FlagRateRow, SectionPair; version "mg-2701/1") and an empty `src/analysis/near_duplicates.cpp` in the mg_core source list
- [x] T002 Create `tests/r6/autonomy/similarity_repr/mg2701_near_dup_check.cpp` (dispatch ac01..ac07, plant switch) and register it after the `core.r6_simrepr_*` block in `tests/core/CMakeLists.txt` (line ~894) with tests `backlog.r8_428.ac01..ac07`, PASS_REGULAR_EXPRESSION "mg2701 acNN: OK", TIMEOUT 300; ac04 and ac07 get `${MG_FIXTURE_DIR}` and `${_simrepr_dir}` arguments (ticked 2026-12-26: registered at tests/core/CMakeLists.txt:1273-1280, cases ac01..ac07 "Passed" in gate 8, MG-1807 run 20261226T203601Z at c2fe184ad3, test-product.log (#331-#339); patches replace the plant switch; confirmed by the outside closeout read of 2026-12-26, section B)

## Phase 2: User Story 1 - identical candidates shown once (P1)

- [x] T003 (test-final3.log: backlog.r8_428.ac01 passed) [US1] Implement `groupIdenticalCandidates` in `src/analysis/near_duplicates.cpp`: note-identity key per track in order, notes sorted by (start, pitch, duration, velocity), hashed with the SHA-256 helper; groups in rank order named by the best-ranked member; missing music -> single, fingerprint_known false
- [x] T004 (test-final3.log: ac01 and ac02 passed; red under planted-mg2701-grouping-disabled) [US1] Cases ac01 and ac02: nine-candidate pool (039-044 identical, 045-047 metric ties with different notes) -> 4 outputs, one group of six named 039; ties stay separate; a missing id stays single

## Phase 3: User Story 2 - top-kept suppression (P1)

- [x] T005 (test-final3.log: ac03 passed) [US2] Implement `suppressNearDuplicates` (defaults interval, all voices, n = 0, threshold 0.8; `originality.bad_options` outside (0, 1]; walk `RankingResult::ranked`; name the first kept near duplicate by rank; unknown resemblance -> kept, marked unknown) in `src/analysis/near_duplicates.cpp`
- [x] T006 (test-final3.log: ac03 passed; red under planted-mg2701-suppression-never-drops) [US2] Case ac03: ranked {1, 2 = 1 transposed, 3 different} -> shortlist {1, 3}, entry 2 names 1 with resemblance 1.0; 20 seeded random pools keep rank 1; threshold 0 and 1.5 refused; 240 candidates under 1 s (SC-007)

## Phase 4: User Story 3 - flag rates (P2)

- [x] T007 [US3] Make the altered copies of the 24 frozen R6-004 songs read by `simrepr_invariance_check` (from `${MG_FIXTURE_DIR}`) (transposed +5; re-timed x3/2; shuffled 4-bar blocks, no fixed block, seed 2701, songs with fewer than two blocks left out and counted; altered every fourth top-line note +2): the test writes them as MGL and reads them back, and `copies.tsv` fixes them (96 rows with hashes); there is no `fixtures/copies/` folder (reworded 2026-12-26 as the closeout read asked; open for the reader's second look) (ticked 2026-12-26: met, outside reader's second look at 00ae157e28, closeout-gate8-reader.md section "Second look": copies.tsv; ac04 "Passed" in gate 8, #334)
- [x] T008 [US3] Implement the flag-rate table (rows ordered by copy type, then representation; flagged when whole-song resemblance >= 0.8; states n and threshold) in `src/analysis/near_duplicates.cpp` (ticked 2026-12-26 from the log: backlog.r8_428.ac04 "Passed", #334, gate 8, MG-1807 run 20261226T203601Z at c2fe184ad3, test-product.log; confirmed by the outside closeout read of 2026-12-26, section B)
- [x] T009 [US3] Case ac04: 12 rows; interval transposed rate 1.0; contour retimed rate 1.0; at least one rate below 1.0; rerun byte-identical (ticked 2026-12-26 from the log: backlog.r8_428.ac04 "Passed", #334, gate 8, MG-1807 run 20261226T203601Z at c2fe184ad3, test-product.log; confirmed by the outside closeout read of 2026-12-26, section B)

## Phase 5: User Story 4 - similar sections and verse repeats (P2)

- [x] T010 (test-final3.log: ac05 passed) [US4] Implement `similarSections` (pairs i < j in start order; `ReprSelection{track=-1, spanStart, spanEnd}` per section; unknown for an empty side; verse pairs flagged by interval resemblance >= threshold, default 0.8; "no declared sections" when none; text per contracts/near-duplicates.md, never "copy") in `src/analysis/near_duplicates.cpp`
- [x] T011 (test-final3.log: ac05 and ac06 passed; red under planted-mg2701-empty-section-reads-zero and -verse-repeat-never-flagged) [US4] Cases ac05 and ac06: verse 1 / chorus / verse 2 (= verse 1 transposed) -> verse pair interval 1.000 and flagged "verse repeat (threshold 0.8)"; drum-only section pairs unknown and unflagged; text has no "copy" substring (case-insensitive); song without sections -> no pairs

## Phase 6: User Story 5 - per-representation goldens (P3)

- [x] T012 [US5] Write `tests/r6/autonomy/similarity_repr/golden/simrepr-interval.json`, `simrepr-contour.json`, `simrepr-onset.json` from the same pairs as `golden/simrepr-songs.json` (written once by the check's `--write-goldens` switch, then committed) (ticked 2026-12-26: the three goldens are in golden/, and backlog.r8_428.ac07_interval, ac07_contour, ac07_onset "Passed", #337-#339, gate 8, MG-1807 run 20261226T203601Z at c2fe184ad3, test-product.log; confirmed by the outside closeout read of 2026-12-26, section B)
- [x] T013 [US5] Case ac07: three sub-cases, each comparing its own golden byte-for-byte and printing its representation; the planted contour change fails only the contour sub-case (ticked 2026-12-26 from the logs: ac07_interval, _contour, _onset "Passed", #337-#339, gate 8, MG-1807 run 20261226T203601Z at c2fe184ad3, test-product.log; one fault turns one case red, g6-converge-1 red-1.log:27 "A RED   backlog.r8_428.ac07_contour: mg2701: FAIL the contour representation changed: golden/simrepr-contour.json differs" and :59 "B RED   backlog.r8_428.ac07_interval: ... golden/simrepr-interval.json differs"; confirmed by the outside closeout read of 2026-12-26, section B)

## Phase 7: Polish

- [x] T014 Run the regression regex `^core\.r6_simrepr_` and confirm `golden/simrepr-songs.json` and `golden/diversity-mg270.json` still match (ticked 2026-12-26 from the log: core.r6_simrepr_invariance, _containment, _deterministic "Passed", #328-#330, gate 8, MG-1807 run 20261226T203601Z at c2fe184ad3, test-product.log; confirmed by the outside closeout read of 2026-12-26, section B)
- [x] T015 Build each planted fault and confirm its case fails. The reds are in two logs (there is no evidence/results.md): spec-handover/red-g15-all-plants.log for ac01, ac02, ac03, ac05, ac06 (lines 253, 241, 138, 178, 171: "backlog.r8_428.acNN ...***Failed  Required regular expression not found"), and g6-converge-1/red-1.log:22, 23, 27, 55, 59 for ac03, ac04 and ac07 ("A RED   backlog.r8_428.ac04: mg2701: FAIL cells.size() == 12 && below (line 417)") (reworded 2026-12-26 as the closeout read asked; open for the reader's second look) (ticked 2026-12-26: met, outside reader's second look at 00ae157e28, closeout-gate8-reader.md section "Second look": all ten named log lines are what the task says, each case fails at its own check)
- [x] T016 Targeted tests per cycle-time rule 2 (feature regex, regression regex, the touched tests/core and tests/r6 suites; `ctest --preset agent-ninja-product` because tests/ and CMake changed) (ticked 2026-12-26: gate 8's test-product step is the whole product guard run, 4909 passed, none failed, gate 8, MG-1807 run 20261226T203601Z at c2fe184ad3, test-product.log; confirmed by the outside closeout read of 2026-12-26, section B)

## Dependencies

T001-T002 -> US1 (T003-T004) -> US2 (T005-T006, reuses the ranked list fixture); US3 (T007-T009), US4 (T010-T011) and US5 (T012-T013) depend only on T001-T002 -> T014-T016.

## Parallel examples

T007 (fixtures) and T012 (goldens) are disjoint files; T010 can run beside T008 once near_duplicates.cpp sections are split by function.

## Implementation strategy

Ship in the proposed splits: MG-2701a (US1+US2), MG-2701b (US3+US5), MG-2701c (US4); MVP is US1.

## Convergence (outside read, gate 6, 2026-12-25)

- [x] T017 The altered songs, the flag-rate table and `backlog.r8_428.ac04` (FR-003, SC-003; T007-T009) (ticked 2026-12-26: met, outside reader's second look at 00ae157e28, closeout-gate8-reader.md section "Second look": copies.tsv; backlog.r8_428.ac04 "Passed" in gate 8, #334)
- [x] T018 One golden per representation and `backlog.r8_428.ac07_interval`, `ac07_contour`, `ac07_onset` (FR-006, SC-005; T012-T013) (ticked 2026-12-26 from the log: ac07_interval, _contour, _onset "Passed", #337-#339, gate 8, MG-1807 run 20261226T203601Z at c2fe184ad3, test-product.log, with the reds of T013; confirmed by the outside closeout read of 2026-12-26, section B)
- [x] T019 Unknown similarity is kept and listed as "unknown", and is no reason to drop another candidate (US2 scenario 3): `backlog.r8_428.ac03` (ticked 2026-12-26 from the logs: backlog.r8_428.ac03 "Passed", #333, gate 8, MG-1807 run 20261226T203601Z at c2fe184ad3, test-product.log; red in red-1.log:22 "A RED   backlog.r8_428.ac03: mg2701: FAIL u.entries[i].kept && ..."; confirmed by the outside closeout read of 2026-12-26, section B)
- [x] T020 `^core\.r6_simrepr_` green on this revision (T014: #328-#330 in gate 8, run 20261226T203601Z); the planted-fault reds recorded in the two logs T015 names (T015, SC-006) (reworded 2026-12-26 as the closeout read asked; open for the reader's second look) (ticked 2026-12-26: met, outside reader's second look at 00ae157e28, closeout-gate8-reader.md section "Second look": #328-#330 green in gate 8; the reds as T015 names)
- [x] T021 T002 closed: every case is registered in tests/core/CMakeLists.txt (ticked 2026-12-26: tests/core/CMakeLists.txt:1273-1280 registers every case; confirmed by the outside closeout read of 2026-12-26, section B)
- [x] T022 The three candidates that tie (045-047) tie on every rhythm metric (SC-001): `backlog.r8_428.ac02` (ticked 2026-12-26 from the log: backlog.r8_428.ac02 "Passed", #332, gate 8, MG-1807 run 20261226T203601Z at c2fe184ad3, test-product.log, comparing every rhythm metric of 045-047; confirmed by the outside closeout read of 2026-12-26, section B)
