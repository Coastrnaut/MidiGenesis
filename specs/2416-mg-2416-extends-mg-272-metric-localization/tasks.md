---
description: "Task list for MG-2416 change localization"
---

# Tasks: MG-2416 Change localization (extends MG-272)

**Input**: Design documents from `specs/2416-mg-2416-extends-mg-272-metric-localization/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/change-report.md, quickstart.md

**Tests**: requested by the acceptance (backlog.r8_143.ac01..ac06, each with a planted fault).

**Feature CTest regex**: `^backlog\.r8_143\.ac0[1-6]$`

**Planted faults** (compile switch `MG2416_PLANT=acNN` in the check program, never in production code):
ac01 empty changed-bar list; ac02 limit block dropped; ac03 hit bar range shifted by one; ac04 ranking replaced by bar
order; ac05 regions not merged; ac06 every finding marked "changed".

## Phase 1: Setup

- [x] T001 (build-c.log rc 0) Create the header `include/midigenesis/analysis/change_localization.h` with `BarChange`, `DifferenceRegion`, `FindingStatus`, `ChangeLocalization` and `localizeChange(before, after, metricId, LocalizationOptions)` per data-model.md (threshold > 0, else `localization.bad_options`)

## Phase 2: Foundational

- [x] T002 (test-final3.log: backlog.r8_143.ac01 passed) Implement note matching (stable id, then track id, onset, pitch, duration; modified = identity kept with pitch, onset, duration or velocity changed) and per-bar changed-note counts in `src/analysis/change_localization.cpp`; bars from each version's own time map; differing meter maps mark every bar from the first differing meter event
- [x] T003 (test-final3.log: backlog.r8_143.ac01..ac06 registered and passed) Create the check program skeleton `tests/core_standalone/mg2416_change_localization_check.cpp` (synthetic 8-bar fixtures built in code, `acNN` dispatch, prints `mg2416_change_localization_check acNN: OK`, `MG2416_PLANT` switch) and register `backlog.r8_143.ac01..ac06` in `tests/core/CMakeLists.txt` with `mg_test_program(mg_core_tests ...)`, `PASS_REGULAR_EXPRESSION` and `TIMEOUT 300`

## Phase 3: User Story 1 - single-note fix vs bar reroll (P1)

**Independent test**: backlog.r8_143.ac01

- [x] T004 (test-final3.log: ac01 passed; red under planted-mg2416-changed-bars-empty) [US1] Case ac01 in `tests/core_standalone/mg2416_change_localization_check.cpp`: fix -> changed bars {5}, 1 changed note; reroll -> {5}, all bar-5 notes; identical -> none
- [x] T005 (test-final3.log: ac01 passed) [US1] Finish changed-bar and changed-note reporting in `src/analysis/change_localization.cpp` until ac01 passes

## Phase 4: User Story 2 - metric change linked to the passage (P1)

**Independent test**: backlog.r8_143.ac04

- [x] T006 (test-final3.log: ac04 passed) [US2] Per-bar before/after/change from `localizeMetric(..., {Bar})` on both versions, unknown bars listed with reason and never ranked, ranking by |change| desc then bar asc, and the MG-272 error codes (`localization.unknown_metric`, `localization.unsupported_family`, `localization.bad_options` for threshold <= 0), in `src/analysis/change_localization.cpp`
- [x] T007 (test-final3.log: ac04 passed; red under planted-mg2416-ranking-in-bar-order) [US2] Case ac04: planted dissonant cluster in bar 5 ranks bar 5 first with all planted note ids; an unregistered id and threshold 0 are refused with their codes (FR-009)

## Phase 5: User Story 3 - curve difference regions (P2)

**Independent test**: backlog.r8_143.ac05

- [x] T008 (test-final3.log: ac05 passed) [US3] Merge bars with |change| >= threshold (default 0.15) into half-open regions in bar order with max |change| in `src/analysis/change_localization.cpp`
- [x] T009 (test-final3.log: ac05 passed; red under planted-mg2416-regions-not-merged) [US3] Case ac05: differences in bars 2-3 and 7 -> regions [2,4) and [7,8); identical -> empty

## Phase 6: User Story 4 - stable findings outside changed bars (P2)

**Independent test**: backlog.r8_143.ac06

- [x] T010 (test-final3.log: ac06 passed) [US4] Classify MG-272 flagged slices of both versions as stable/changed/new/gone (stable: outside changed bars, value and deviation within 1e-9, equal note ids) in `src/analysis/change_localization.cpp`
- [x] T011 (test-final3.log: ac06 passed) [US4] Case ac06: bar-2 outlier stable after a bar-5 fix; overlapping slices never stable

## Phase 7: User Story 5 - motif search limits and hook match location (P2)

**Independent tests**: backlog.r8_143.ac02, backlog.r8_143.ac03

- [x] T012 (test-final3.log: ac02 passed; placed in change_localization.h/.cpp so motif_search.h/.cpp stay unchanged) [P] [US5] Add `MotifSearchLimits` and the opt-in `includeLimits` overload of `motifSearchReportJson` in `include/midigenesis/analysis/motif_search.h`; compute skipped ranks per track and limit-reached in `src/analysis/motif_search.cpp`; default output byte-identical
- [x] T013 (test-final3.log: ac02 passed; red under planted-mg2416-limit-block-dropped) [US5] Case ac02: over-limit track -> limitReached true and skipped ranks > 0; limit block absent without the option, and a stored MG-687 report JSON fixture re-read and re-emitted byte-identical (FR-007)
- [x] T014 (test-final3.log: ac03 passed; red under planted-mg2416-hit-bar-shifted-by-one; the bar-9 restatement is reharmonised under IV) [US5] Case ac03: hook figure restated in an inner voice in bars 3 and 9 -> two hits with bar ranges [3,4) and [9,10), voice label and tick ranges

## Phase 8: Polish

- [x] T015 (test-final3.log: cli.localize_change_mg2416 passed) [P] Add `localize-change <before> <after> <id>` to `tests/tools/metric_tool.cpp` printing the contract JSON (contracts/change-report.md); existing `localize` unchanged
- [x] T016 Build each planted fault and confirm the matching case fails; record in `specs/2416-mg-2416-extends-mg-272-metric-localization/evidence/results.md` (ticked 2026-12-26 from the logs, recorded here instead of evidence/results.md: six cases red in spec-handover/red-g15-all-plants.log, all plants in one build (backlog.r8_143.ac01 line 78, ac02 :163, ac03 :11, ac04 :83, ac05 :143, ac06 :103, each "***Failed  Required regular expression not found. Regex=[mg2416_change_localizati..."; ac06 failed there on another plant) (corrected 2026-12-26: the lines first cited, 253, 241, 138, 178, 171, are MG-2701's, as the outside reader's second look found); findings-all-changed alone, integration check join-r2/g8b at c2fe184ad3, 2026-12-26, p32-2416-all.log: "Test #345: backlog.r8_143.ac06 ...***Failed  Required regular expression not found. Regex=[mg2416_change_localization_check ac06: OK" (its own fault: red at line 258, bar 2 no longer "stable"); green again after the plants: p32-clean "100% tests passed out of 6")
- [x] T017 Time one change report on a 200-bar synthetic fixture inside case ac01 and fail above 1 s (SC-008); run the targeted tests: the feature regex, the existing MG-272 localization and MG-687 motif search tests, `^governance\.(interface_index|r6_test_honesty)$`; add rows to `tests/governance/gate_core_step/core-step-dropped-tests.tsv` if the core filter drops the new tests (ticked 2026-12-26 from the log: backlog.r8_143.ac01 "Passed", #340 (timing in ac01, mg2416_change_localization_check.cpp:101-107), test_localization, governance.interface_index #810 and governance.r6_test_honesty #3685 "Passed", gate 8, MG-1807 run 20261226T203601Z at c2fe184ad3, test-product.log; rows in core-step-dropped-tests.tsv:758; confirmed by the outside closeout read of 2026-12-26, section B)
- [x] T018 Studio display split (FR-008): MG-4728, reserved for the studio window slot and named in the spec Notes; it shows these reports in the A/B audition panel, motif lane details, metric details, analysis screen and critique findings (ticked 2026-12-26: the split is named at spec.md:172 and MG-4728 is in the ledger, pending; confirmed by the outside closeout read of 2026-12-26, section B)

## Dependencies

T001 -> T002 -> (US1 T004-T005) -> US2 -> US3 -> US4; US5 (T012-T014) depends only on T003 and can run beside US2-US4.
T015 after T006. T016-T017 last.

## Parallel examples

- T012 (motif search files) beside T006-T011 (change_localization.cpp).
- T015 (metric_tool) beside T008-T011 once T006 is in.

## Implementation strategy

MVP = US1 + US2 (ac01, ac04). Then US3, US4, US5. Studio display is a separate split.

## Convergence (outside read, gate 6, 2026-12-25)

- [x] T019 (named in the spec Notes and T018) The studio display split has an id: MG-4728 (T018)
- [x] T020 (t1.log: backlog.r8_143.ac04 and cli.localize_change_mg2416 passed) A bar whose metric is unknown in one version, or that one version does not have, is listed with its reason, never ranked and in no region (US2 scenario 2); every audio metric is refused with `localization.unsupported_family` (FR-009): `backlog.r8_143.ac04`, `cli.localize_change_mg2416`
- [x] T021 (t1.log: backlog.r8_143.ac02 and cli.localize_change_mg2416 passed) tests/fixtures/mg2416/motif-report-mg687.json, written by a binary from before this feature, is read and written back byte for byte with no limits (FR-007, `backlog.r8_143.ac02`), and today's default report of the same song equals it (`cli.localize_change_mg2416`)
- [x] T022 (t1.log: cli.localize_change_mg2416 passed) `metric_tool motif-search ... [--limits]` is the caller of the opt-in limits (FR-005, Clarifications): `cli.localize_change_mg2416`
- [x] T023 (compare-localize.log: 126 outputs compared, 0 differences, drop c3c9a59fe9 against this tip) MG-272 `metric_tool localize` output compared byte for byte between a binary from before this feature and this tip over every reference fixture (SC-007)
- [x] T024 (independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46: evidence/results.md was never written; the six reds of 24 December are in C:/GIT/MidiGenesis-tmp/spec-handover/red-g15-all-plants.log, lines 11-304; gate 38, run 20261231T112840Z, no. 346 to 351 Passed. Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.) The planted-fault reds are recorded in evidence/results.md (SC-006)
