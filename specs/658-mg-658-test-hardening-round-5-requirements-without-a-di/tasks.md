# Tasks: Test hardening for Round 5 requirements without a direct test (MG-658)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md
**Tests**: this feature IS tests. Test-first here means: each named test is shown to FAIL on its planted defect
(the defect it guards) and to PASS once the defect is reverted (FR-008). Evidence:
`.autonomy/evidence/MG-658/planted-defects.md`.

## Phase 1: Setup

- [ ] T001 Create directories tests/r6/hardening/ and tests/fixtures/r6/hardening/ and the evidence folder .autonomy/evidence/MG-658/

## Phase 2: Foundational

- [ ] T002 Write the shared known-answer fixture loader (schema `mg.r6.known_answers/1`, defaults 480 ppq, 120 BPM, 4/4; roles drums/bass/piano/lead/pad/strings/percussion/other; notes `[start,duration,pitch,velocity,motif]`; loader errors name the case) in tests/r6/hardening/known_answer_fixture.h
- [ ] T003 Write the independent derivation of expressive and groove expected values from the documented formulas (`--check` and `--write`) in tests/r6/hardening/derive_known_answers.py

## Phase 3: User Story 1 - Determinism requirements (P1)

Independent test: `core.lead_rule_idempotent`, `governance.round5_journey_record_hygiene`.

- [ ] T004 [P] [US1] Write the lead-rule fixture plan (leads on chord-aware engines without chord_snap, a non-lead, a lead on an engine without the parameter) in tests/fixtures/r6/hardening/lead_rule.mgl
- [ ] T005 [P] [US1] Write `r6_lead_rule_idempotent_check` (first application >= 1 addition; second 0; canonical text equal; fresh-parse second run gives same additions and text; compiled MIDI SHA-256 equal across runs, seed 1) in tests/r6/hardening/lead_rule_idempotent_check.cpp
- [ ] T006 [US1] Register `core.lead_rule_idempotent` (pass line `r6_lead_rule_idempotent_check: OK`, timeout 120) in tests/core/CMakeLists.txt
- [ ] T007 [P] [US1] Write the hygiene checker (self-test of the three patterns and a byte mismatch; scan committed oracles; two regenerations into empty temp dirs, in-process always and process journey when `--ws` given; byte equality between runs and with the committed oracles; scan regenerated files; pass line `round5 journey record hygiene: OK`) in tests/r6/hardening/check_journey_record_hygiene.py
- [ ] T008 [US1] Register `governance.round5_journey_record_hygiene` (`python -I`, `--core-tests $<TARGET_FILE:mg_core_tests>`, `--ws` when target midigenesis_ws exists, Qt bin on PATH, timeout 600; not RUN_SERIAL: it writes only to its own temporary directories and shares no file with other tests) in tests/governance/CMakeLists.txt
- [ ] T009 [US1] Planted defect (lead rule re-adds chord_snap on tracks that already carry it) in src/mgl/authored_leads.cpp: build, run core.lead_rule_idempotent, record the failure, revert, record the pass in .autonomy/evidence/MG-658/planted-defects.md
- [ ] T010 [US1] Planted defects, one at a time, for governance.round5_journey_record_hygiene: (1) FR-006: a wall-clock time stamp in a committed oracle, tests/fixtures/round5_journeys/oracles/song_claude_mock.json; (2) SC-005: the journey record generator writes a per-run clock value into each record, tests/core_standalone/round5_journeys_check.cpp (rebuild); each: run, record the failure, revert, record the pass in .autonomy/evidence/MG-658/planted-defects.md

## Phase 4: User Story 2 - Mock label everywhere (P1)

Independent test: `core.judge_mock_label_everywhere`.

- [ ] T011 [US2] Write `r6_judge_mock_label_check` (every mock kind over tests/fixtures/judge/fixed-set.json on an in-memory workspace with a fixed clock: decisions and their JSON, stored request/result events, history, flip-statistics rows and JSON, flip report rows and decisions; recorded synthetic verdicts; real-row count 0; mixed row non-mock, pure mock row stays mock) in tests/r6/hardening/judge_mock_label_check.cpp
- [ ] T012 [US2] Register `core.judge_mock_label_everywhere` (pass line `r6_judge_mock_label_check: OK`) in tests/core/CMakeLists.txt
- [ ] T013 [US2] Planted defect (provider label JSON writes mock false) in src/orchestration/pairwise_judge.cpp: build, run, record failure, revert, record pass in .autonomy/evidence/MG-658/planted-defects.md

## Phase 5: User Story 3 - Metric known answers (P2)

Independent test: `core.theme_recurrence_known_answers`, `core.r6_metric_expressive_known_answers`, `core.r6_metric_groove_known_answers`.

- [ ] T014 [P] [US3] Write the theme-recurrence cases (unknown: no motifs, no sections, no tagged note; 0.25 no recurrence; 1.0 exact; 0.75 transposed; tie names the first motif; boundary onset) with derivations in tests/fixtures/r6/hardening/theme_recurrence.json
- [ ] T015 [P] [US3] Write the expressive cases (legato overlap, phrases split by a rest of at least one beat, tempo change, repeated bar positions; unknown: constant velocity, no note) in tests/fixtures/r6/hardening/expressive_known_answers.json and fill expected values with derive_known_answers.py --write
- [ ] T016 [P] [US3] Write the groove cases (kick/bass with a bass onset 45 ticks after a kick, three parts with shared positions; unknown: single part) in tests/fixtures/r6/hardening/groove_known_answers.json and fill expected values with derive_known_answers.py --write
- [ ] T017 [US3] Write `r6_theme_recurrence_ka_check` in tests/r6/hardening/theme_recurrence_ka_check.cpp
- [ ] T018 [US3] Write `r6_metric_expressive_ka_check` and `r6_metric_groove_ka_check` (every descriptor of the family checked per case, tolerance 1e-9) in tests/r6/hardening/metric_expressive_ka_check.cpp and tests/r6/hardening/metric_groove_ka_check.cpp
- [ ] T019 [US3] Register the three tests in tests/core/CMakeLists.txt
- [ ] T020 [US3] Planted defects (theme tie-break `>=` in src/analysis/analysis.cpp; articulation clamp removed in src/analysis/metric_expressive.cpp; groove tolerance ppq/16 in src/analysis/metric_groove.cpp), one at a time: build, run, record failure, revert, record pass in .autonomy/evidence/MG-658/planted-defects.md

## Phase 6: User Story 4 - MCP register planner bounds (P2)

Independent test: `unit.mcp_mgl_registers_bounds`.

- [ ] T021 [US4] Write `r6_mcp_registers_bounds_check` (refused: empty source, 262145 characters, seeds [], four seeds, [-1], [2147483648], each `mcp.tool.invalid_arguments` naming /source or /seeds; accepted: plan padded to exactly 262144 characters with seeds [0], plan with seeds [2147483647], output conforms to the schema) in tests/r6/hardening/mcp_registers_bounds_check.cpp
- [ ] T022 [US4] Register `unit.mcp_mgl_registers_bounds` (links mg_mcp, pass line `r6_mcp_registers_bounds_check: OK`) in tests/mcp/CMakeLists.txt
- [ ] T023 [US4] Planted defect (source maxLength 262145 in the `mgl.registers` input schema) in src/mcp/mgl_tools.cpp: build, run, record failure, revert, record pass in .autonomy/evidence/MG-658/planted-defects.md

## Phase 7: Polish and evidence

- [ ] T024 Re-run cmake --preset windows-msvc; check `git diff --stat main -- src include` is empty (SC-003)
- [ ] T025 Test-count check: `ctest --preset windows-msvc-release -N -R "<named regex>"` gives Total Tests: 7; log to .autonomy/evidence/MG-658/
- [ ] T026 Run the seven named tests in windows-msvc-release (belownormal, -j 8); log with sha256 to .autonomy/evidence/MG-658/
- [ ] T027 Core-release build and tests: skipped in the slot (B6, the gate covers); note it in .autonomy/evidence/MG-658/evidence.md
- [ ] T028 Merge main (commit at once), Release build, full Release ctest -j 8; rerun load timeouts alone; log counts in .autonomy/evidence/MG-658/evidence.md
- [ ] T029 Write .autonomy/evidence/MG-658/evidence.md (commands, exit codes, log sha256, revision) (FR-013: no credentials, tokens or user-profile paths beyond slot paths in any evidence file) and confirm `grep -c "\- \[ \]" specs/658-*/checklists/*.md` prints 0
- [ ] T030 Send the P9 final report

## Dependencies

Phase 1 -> Phase 2 -> Phases 3..6 (independent of each other; US3 needs T002/T003) -> Phase 7. Planted-defect tasks
(T009, T010, T013, T020, T023) run one at a time (each needs a build of the slot) after their test is registered.

## Parallel opportunities

T004/T005/T007 (different files); T014/T015/T016 (different fixtures). C++ programs of different stories can be
written in parallel; registration edits of tests/core/CMakeLists.txt are serialized.

## Implementation strategy

MVP = US1 (determinism). Then US2, US3, US4; one Release build covers all new programs before the planted-defect runs.
