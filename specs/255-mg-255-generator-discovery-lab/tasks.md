# Tasks: MG-255 Generator discovery lab

**Input**: Design documents from `specs/255-mg-255-generator-discovery-lab/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/lab.md, quickstart.md
**Tests**: requested (test-first, constitution V).

## Phase 1: Setup

- [X] T001 Register `lab_tool` (links mg_core only) and CTest `catalog.discovery_lab` (`lab_tool check ROOT`, PASS `lab check: [0-9]+ cycles reproduced, ([5-9]|[1-9][0-9]+) successful`) and `catalog.discovery_lab_negative` (`lab_tool selftest`, PASS `lab selftest: all [0-9]+ defects detected`) in tests/CMakeLists.txt (FR-011)

## Phase 2: Foundational (test-first)

- [X] T002 Write tools/lab_tool.cpp `selftest` (negative table >= 12 briefs/reviews/promotions with expected codes, ranking/target oracle recomputed from reported values, isolation check of catalog fixture fingerprints) and `check`; record the failing build in .autonomy/evidence/MG-255/red-phase-build.log
- [X] T003 Declare the API and bounds ("budget 1..256", "space.maxStrategies 1..32", "space.seeds 1..8", "space.samples 1..8", "targets 1..6", "bars 1..16", "id [a-z0-9_]{1,32}", shortlist 5) in include/midigenesis/generators/discovery_lab.h (FR-001, FR-010)

## Phase 3: User Story 1 - Run a research cycle (P1) MVP

- [X] T004 [US1] Implement `parseLabBrief` with a closed key set, code-like key refusal (`lab.code_field`), target expansion (explicit bands "0 <= low <= high <= 1", weight > 0; calibrated style bands from the built-in calibration, insufficient -> `lab.insufficient_calibration`) and symbolic-metric validation in src/generators/discovery_lab.cpp (FR-001, FR-002, FR-009)
- [X] T005 [US1] Implement deterministic enumeration (strategies sorted by id, filters, sample 0 = defaults, seeded uniform samples rounded for integral specs, order strategy/sample/seed, budget truncation) in src/generators/discovery_lab.cpp (FR-003)
- [X] T006 [US1] Implement candidate checks (typed refusal, note validity, identical re-run, provenance complete = strategy id, version, role, resolved params, seed and fingerprint present), single-track measurement with `computeSymbolicMetrics`, MG-274 ranking with unknowns incomparable, success flag and MG-253 diverse shortlist in src/generators/discovery_lab.cpp (FR-004, FR-005, FR-006)
- [X] T007 [US1] Implement canonical `labReportJson` and `labReportMarkdown` with the disclaimer in src/generators/discovery_lab.cpp (FR-007)
- [X] T008 [US1] Implement `lab_tool run BRIEF [--out-dir DIR]` in tools/lab_tool.cpp

## Phase 4: User Story 2 - Review and promote with isolation (P1)

- [X] T009 [US2] Implement `parseLabReview`, `promoteCandidates` (refusals: lab.cycle_unsuccessful, lab.not_shortlisted, lab.not_reviewed, lab.review_mismatch), `promotedJson`/`parsePromoted` and `reproducePreset` in src/generators/discovery_lab.cpp (FR-008)
- [X] T010 [US2] Implement `lab_tool promote ROOT` writing docs/lab/promoted.json from all cycle reviews in tools/lab_tool.cpp (FR-008)

## Phase 5: User Story 3 - Five documented cycles (P1)

- [X] T011 [US3] Write five briefs docs/lab/cycles/c01..c05/brief.json (distinct questions over melody, bass, rhythm/drums, texture/pad and arpeggio strategies; explicit and calibrated targets), run them, write review.json per cycle (reviewer "implementing agent (autonomous run, not owner approval)") and promote (FR-011)
- [X] T012 [US3] Implement `lab_tool check ROOT` (rerun every brief, byte-compare report.json/report.md, re-validate reviews, recompute promotions against docs/lab/promoted.json, reproduce presets, require >= 5 successful) in tools/lab_tool.cpp (FR-011, SC-001, SC-002)

## Phase 6: User Story 4 - Refuse unsafe or unbounded input (P2)

- [X] T013 [US4] Complete the negative table (code-like key, unknown key, bad id, unknown metric, non-symbolic metric, bad band, insufficient calibration, unknown strategy, empty space, too many seeds/samples/targets, budget, bars, promotion refusals) in tools/lab_tool.cpp (FR-009, FR-010, SC-003)

## Phase 7: Polish & Cross-Cutting

- [X] T014 [P] Write docs/lab/README.md (method, isolation, review honesty, how to run and promote, no quality claims)
- [X] T015 [P] Add MG-255 feature notes to docs/research/round2-musical-intelligence.md (S043, S044, S051, S063; S111 and S032 via reuse; no new sources)
- [X] T016 Build Debug/Release (/W4 /WX), run targeted and regression CTest and the core-only preset; save .autonomy/evidence/MG-255/feature-check.log with the check wall time (FR-012, SC-004, SC-005)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011 -> T012 -> T013 -> T014/T015 -> T016.

## Parallel Opportunities

T014 with T015. The library and the tool are single files each, so implementation is sequential.

## Implementation Strategy

MVP = US1 (a reproducible cycle report). Then review/promotion (US2), the five documented cycles and the check (US3), then negative hardening (US4).

## Phase 8: Convergence

- [X] T017 Add a self-test cycle on a custom registry with a failing and a non-deterministic strategy, asserting `refused` and `unstable` statuses, no rank and no shortlist entry, in tests/tools/lab_tool.cpp per spec Edge Cases and FR-004 (partial)
- [X] T018 Make `lab_tool check` recompute the MG-253 descriptors of every shortlisted candidate and require pairwise distances >= 0.20 in tests/tools/lab_tool.cpp per FR-005 (partial)
- [X] T019 Add a `lab.too_many_strategies` negative case to the self-test in tests/tools/lab_tool.cpp per FR-010 (partial)
