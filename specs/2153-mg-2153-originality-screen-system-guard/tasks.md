# Tasks: Reference guard for runs (MG-2153)

**Input**: specs/2153-mg-2153-originality-screen-system-guard/ (plan.md, spec.md, data-model.md, contracts/reference-guard.md)

**Tests**: requested by the ACs (planted synthetic references).

## Phase 1: Setup

- [X] T001 Declare the API in include/midigenesis/analysis/reference_guard.h (GuardReference: "label (1..128 bytes, unique)", BriefShape, GuardContent kinds "system_text | user_turn | tool_description | song_facts | snapshot | tool_result", GuardRun, schema midigenesis.reference_guard/1, statement)

## Phase 2: Foundational

- [X] T002 Reference preparation in src/analysis/reference_guard.cpp: validate labels (guard.references), file sha256, per-track note-block sha256 (non-drum, notes sorted by start then pitch, "pitch start duration" lines), 16-note window keys, 64-byte windows at stride 32, base64 text

## Phase 3: User Story 1 - 9a and 9b (P1)

**Independent Test**: `ctest -R "^backlog\.cap_0521\.ac01_"`.

- [X] T003 [US1] initialStateCheck in src/analysis/reference_guard.cpp: leftover_note, hidden_snapshot (chords or motifs), structure_mismatch per field (tempo to 0.01 BPM at tick 0, meter at bar 0, bars = sum of section bars, section labels, role names in order), structure_from_reference when the mismatching shape equals a reference's
- [X] T004 [US1] injectionScan in src/analysis/reference_guard.cpp: reference_bytes (whole, base64, 64-byte window), reference_hash (64-hex whole or 16+ hex prefix), reference_run (JSON note arrays with integer pitch and start|tick|onset at any depth, and snapshot tracks), reference_title (4+ characters, case ignored), reference_fact; replay-confirmed tool results go to coincidences
- [X] T005 [US1] Planted test mode ac01 in tests/analysis/reference_guard_check.cpp covering every reason, 15 vs 16 notes, a replay coincidence and the wording ban

## Phase 4: User Story 2 - run verdict (P2)

**Independent Test**: `ctest -R "^backlog\.cap_0521\.ac02_"`.

- [X] T006 [US2] runGuard in src/analysis/reference_guard.cpp: 9a + 9b + overlap alarm from originalityScreenJson (sources = references, provenance "approved:synthetic reference", threshold default 0.35 named in the report); pass only when all three pass
- [X] T007 [US2] Planted test mode ac02 in tests/analysis/reference_guard_check.cpp: clean run passes; title in a user turn fails; final song carrying a reference line fires the alarm; no references refused

## Phase 5: Polish

- [X] T008 Register reference_guard_check and the tests backlog.cap_0521.ac01_q9_rule_initial_state_and_injection and backlog.cap_0521.ac02_run_guard_empty_state_no_reference in tests/analysis/CMakeLists.txt; add both dropped-list rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [X] T009 Reconfigure, build mg_core_tests and run the two tests

## Dependencies

T001 -> T002 -> T003/T004 -> T005; T006 after T003-T004 -> T007; T008-T009 last.

## Phase 6: Convergence

- [X] T010 Give the overlap alarm findings with check, song track and reference label in src/analysis/reference_guard.cpp, checked in tests/analysis/reference_guard_check.cpp per FR-008 (partial)
- [X] T011 Trace structure_from_reference per field in src/analysis/reference_guard.cpp, checked in tests/analysis/reference_guard_check.cpp per FR-001 (partial)
